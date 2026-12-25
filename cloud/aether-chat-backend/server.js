import http from "node:http";
import crypto from "node:crypto";
import { WebSocketServer, WebSocket } from "ws";

const PORT = Number(process.env.PORT || 8080);
const PAIR_TTL_MS = 5 * 60 * 1000;
const room = new Map();
const devices = new Map();
const pairings = new Map();

export function randomHex(bytes) {
  return crypto.randomBytes(bytes).toString("hex");
}

export function pairingCode() {
  return String(crypto.randomInt(0, 1000000)).padStart(6, "0");
}

export function createPairing(deviceId, expiresAt = Date.now() + PAIR_TTL_MS) {
  if (!deviceId || !/^[0-9a-f]{16,64}$/i.test(deviceId)) {
    throw new Error("invalid device id");
  }
  let code;
  do code = pairingCode();
  while (pairings.has(code));
  const token = randomHex(32);
  const expires = Date.now() + PAIR_TTL_MS;
  pairings.set(code, { code, token, deviceId, expiresAt: expires });
  return { code, token, expiresAt: expires };
}

export function createPairingForDevice(deviceId, code, token, expiresAt) {
  if (!deviceId || !/^[0-9a-f]{16,64}$/i.test(deviceId)) throw new Error("invalid device id");
  if (!/^[0-9]{6}$/.test(code || "")) throw new Error("invalid pairing code");
  if (!/^[0-9a-f]{64}$/i.test(token || "")) throw new Error("invalid pairing token");
  if (!Number.isFinite(expiresAt)) throw new Error("invalid expiry");
  for (const [oldCode, old] of pairings) {
    if (old.deviceId === deviceId) pairings.delete(oldCode);
  }
  const expires = Date.now() + PAIR_TTL_MS;
  pairings.set(code, { code, token, deviceId, expiresAt: expires });
  return { code, token, expiresAt: expires };
}

function prunePairings() {
  const now = Date.now();
  for (const [code, pairing] of pairings) {
    if (pairing.expiresAt <= now) pairings.delete(code);
  }
}

function json(res, status, value) {
  res.writeHead(status, {
    "content-type": "application/json",
    "cache-control": "no-store",
  });
  res.end(JSON.stringify(value));
}

function body(req) {
  return new Promise((resolve, reject) => {
    let data = "";
    req.on("data", chunk => {
      data += chunk;
      if (data.length > 4096) req.destroy();
    });
    req.on("end", () => {
      try { resolve(data ? JSON.parse(data) : {}); }
      catch { reject(new Error("invalid JSON")); }
    });
  });
}

const phonePage = `<!doctype html>
<html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Aether Chat</title><style>
body{margin:0;background:#10151d;color:#e6edf3;font:16px system-ui}main{max-width:680px;margin:auto;padding:16px}
h1{margin:8px 0 16px}#status{color:#8bd5ca}#messages{height:55vh;overflow:auto;background:#161d27;border-radius:8px;padding:12px}
.out{text-align:right;color:#8bd5ca}.row{display:flex;gap:8px;margin-top:10px}input{flex:1;font-size:16px;padding:12px}
button{font-size:16px;padding:12px 18px;background:#287f87;color:white;border:0;border-radius:6px}
</style></head><body><main><h1>Aether Chat</h1><div id="status">Connecting...</div>
<div id="messages"></div><div class="row"><input id="text" maxlength="200" autocomplete="off">
<button id="send">Send</button></div></main><script>
const code=location.pathname.split('/').pop();const token=new URLSearchParams(location.search).get('token');
let ws;const messages=document.getElementById('messages');const status=document.getElementById('status');
function add(text,out=false){const p=document.createElement('div');p.textContent=text;p.className=out?'out':'';messages.append(p);messages.scrollTop=messages.scrollHeight}
async function connect(){status.textContent='Authenticating...';const response=await fetch('/v1/pairings/'+encodeURIComponent(code)+'/claim',{method:'POST',headers:{'content-type':'application/json'},body:JSON.stringify({token})});
if(!response.ok){status.textContent='Pairing expired or invalid';return}const pairing=await response.json();
ws=new WebSocket((location.protocol==='https:'?'wss://':'ws://')+location.host+'/v1/ws?role=phone&room='+encodeURIComponent(pairing.roomId)+'&token='+encodeURIComponent(pairing.token));
ws.onopen=()=>status.textContent='Remote connected';ws.onclose=()=>{status.textContent='Disconnected';setTimeout(connect,2000)};ws.onmessage=e=>{const m=JSON.parse(e.data);if(m.type==='message'){add(m.text,m.direction==='outgoing')}};
}
document.getElementById('send').onclick=()=>{const input=document.getElementById('text');const text=input.value.trim();if(text&&ws?.readyState===1){ws.send(JSON.stringify({type:'message',text}));input.value=''}};
document.getElementById('text').onkeydown=e=>{if(e.key==='Enter')document.getElementById('send').click()};
connect();
</script></body></html>`;

export function createAetherChatServer() {
  const httpServer = http.createServer(async (req, res) => {
    const url = new URL(req.url, "http://localhost");
    prunePairings();
    if (req.method === "GET" && url.pathname === "/health") {
      return json(res, 200, { ok: true });
    }
    const claim = url.pathname.match(/^\/v1\/pairings\/([0-9]+)\/claim$/);
    if (req.method === "POST" && claim) {
      try {
        const input = await body(req);
        const pairing = pairings.get(claim[1]);
        if (!pairing || pairing.expiresAt <= Date.now()) {
          return json(res, 403, { error: "pairing expired" });
        }
        const supplied = Buffer.from(input.token || "");
        const expected = Buffer.from(pairing.token);
        if (supplied.length !== expected.length ||
            !crypto.timingSafeEqual(supplied, expected)) {
          return json(res, 403, { error: "invalid pairing token" });
        }
        return json(res, 200, { roomId: pairing.deviceId, token: pairing.token });
      } catch {
        return json(res, 400, { error: "invalid request" });
      }
    }
    const pairingPage = url.pathname.match(/^\/pair\/([0-9]+)$/);
    if (req.method === "GET" && pairingPage) {
      res.writeHead(200, { "content-type": "text/html; charset=utf-8", "cache-control": "no-store" });
      return res.end(phonePage);
    }
    json(res, 404, { error: "not found" });
  });

  const wss = new WebSocketServer({ noServer: true });
  httpServer.on("upgrade", (req, socket, head) => {
    const url = new URL(req.url, "http://localhost");
    if (url.pathname !== "/v1/ws") {
      socket.destroy();
      return;
    }
    wss.handleUpgrade(req, socket, head, ws => wss.emit("connection", ws, req, url));
  });

  wss.on("connection", (socket, req, url) => {
    const role = url.searchParams.get("role");
    if (role === "device") {
      const deviceId = url.searchParams.get("deviceId");
      const deviceKey = url.searchParams.get("deviceKey");
      if (!/^[0-9a-f]{16,64}$/i.test(deviceId || "") ||
          !/^[0-9a-f]{64}$/i.test(deviceKey || "")) {
        socket.close(1008, "invalid device credentials");
        return;
      }
      devices.set(deviceId, socket);
      room.set(deviceId, { ...(room.get(deviceId) || {}), deviceSocket: socket });
      socket.on("message", data => {
        let msg;
        try { msg = JSON.parse(data.toString()); } catch { return; }
        if (msg.type === "pair") {
          try {
            const pairing = createPairingForDevice(
              deviceId,
              String(msg.code || ""),
              String(msg.token || ""),
              Number(msg.expiresAt)
            );
            socket.send(JSON.stringify({ type: "pair_created", ...pairing }));
          } catch {
            socket.send(JSON.stringify({ type: "pair_failed", error: "pairing unavailable" }));
          }
        }
        if (msg.type === "message") {
          const text = typeof msg.text === "string" ? msg.text.slice(0, 200) : "";
          if (!text) return;
          const state = room.get(deviceId);
          for (const phone of state?.phones || []) {
            if (phone.readyState === WebSocket.OPEN) {
              phone.send(JSON.stringify({ type: "message", direction: "incoming", text }));
            }
          }
        }
      });
      socket.on("close", () => {
        if (devices.get(deviceId) === socket) devices.delete(deviceId);
        const state = room.get(deviceId);
        if (state?.deviceSocket === socket) state.deviceSocket = null;
      });
      socket.send(JSON.stringify({ type: "connected", roomId: deviceId }));
      return;
    }
    if (role === "phone") {
      const roomId = url.searchParams.get("room");
      const token = url.searchParams.get("token");
      const pairing = [...pairings.values()].find(p => p.deviceId === roomId);
      if (!pairing || pairing.expiresAt <= Date.now() ||
          !token || !crypto.timingSafeEqual(Buffer.from(token), Buffer.from(pairing.token))) {
        socket.close(1008, "invalid pairing");
        return;
      }
      const state = room.get(roomId) || {};
      state.phones = state.phones || new Set();
      state.phones.add(socket);
      room.set(roomId, state);
      if (state.deviceSocket?.readyState === WebSocket.OPEN) {
        state.deviceSocket.send(JSON.stringify({ type: "phone_count", count: state.phones.size }));
      }
      socket.on("message", data => {
        let msg;
        try { msg = JSON.parse(data.toString()); } catch { return; }
        if (msg.type !== "message") return;
        const text = typeof msg.text === "string" ? msg.text.slice(0, 200) : "";
        if (!text) return;
        const device = state.deviceSocket;
        if (device?.readyState === WebSocket.OPEN) {
          device.send(JSON.stringify({ type: "message", direction: "outgoing", text }));
        }
      });
      socket.on("close", () => {
        state.phones?.delete(socket);
        if (state.deviceSocket?.readyState === WebSocket.OPEN) {
          state.deviceSocket.send(JSON.stringify({ type: "phone_count", count: state.phones?.size || 0 }));
        }
      });
      socket.send(JSON.stringify({ type: "paired", roomId }));
      return;
    }
    socket.close(1008, "invalid role");
  });

  httpServer.wss = wss;
  httpServer.rooms = room;
  httpServer.pairings = pairings;
  return httpServer;
}

if (process.argv[1] === new URL(import.meta.url).pathname) {
  const server = createAetherChatServer();
  server.listen(PORT, "0.0.0.0", () => console.log(`Aether Chat backend listening on ${PORT}`));
}
