import test from "node:test";
import assert from "node:assert/strict";
import { WebSocket } from "ws";
import { createAetherChatServer, randomHex, createPairingForDevice } from "../server.js";

test("pairing token and expiry are enforced", () => {
  const pairing = createPairingForDevice(
    "0123456789abcdef",
    "123456",
    randomHex(32),
    Date.now() + 300000
  );
  assert.equal(pairing.code, "123456");
  assert.equal(pairing.token.length, 64);
  assert.throws(() => createPairingForDevice(
    "0123456789abcdef",
    "bad",
    randomHex(32),
    Date.now() + 300000
  ));
});

test("health endpoint and remote device/phone relay", async () => {
  const server = createAetherChatServer();
  await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
  const address = server.address();
  const base = `http://127.0.0.1:${address.port}`;

  const health = await fetch(`${base}/health`);
  assert.equal(health.status, 200);

  const deviceId = "0123456789abcdef";
  const deviceKey = randomHex(32);
  const device = new WebSocket(
    `ws://127.0.0.1:${address.port}/v1/ws?role=device&deviceId=${deviceId}&deviceKey=${deviceKey}`
  );
  await new Promise((resolve, reject) => {
    device.once("open", resolve);
    device.once("error", reject);
  });

  const paired = new Promise(resolve => {
    device.on("message", data => {
      const msg = JSON.parse(data.toString());
      if (msg.type === "connected") return;
      if (msg.type === "pair_created") resolve(msg);
    });
  });
  const code = "123456";
  const token = randomHex(32);
  device.send(JSON.stringify({
    type: "pair",
    code,
    token,
    expiresAt: Date.now() + 300000,
  }));
  const pairing = await paired;

  const claim = await fetch(`${base}/v1/pairings/${pairing.code}/claim`, {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify({ token: pairing.token }),
  });
  assert.equal(claim.status, 200);
  const claimed = await claim.json();

  const phone = new WebSocket(
    `ws://127.0.0.1:${address.port}/v1/ws?role=phone&room=${claimed.roomId}&token=${claimed.token}`
  );
  await new Promise((resolve, reject) => {
    phone.once("open", resolve);
    phone.once("error", reject);
  });

  const remoteMessage = new Promise(resolve => {
    phone.once("message", data => {
      const msg = JSON.parse(data.toString());
      if (msg.type === "message") resolve(msg);
    });
  });
  device.send(JSON.stringify({ type: "message", text: "LoRa hello" }));
  assert.equal((await remoteMessage).text, "LoRa hello");

  const deviceMessage = new Promise(resolve => {
    device.once("message", data => {
      const msg = JSON.parse(data.toString());
      if (msg.type === "message") resolve(msg);
    });
  });
  phone.send(JSON.stringify({ type: "message", text: "Phone hello" }));
  assert.equal((await deviceMessage).text, "Phone hello");

  phone.close();
  device.close();
  await new Promise(resolve => server.close(resolve));
});
