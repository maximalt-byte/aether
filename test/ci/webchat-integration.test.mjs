import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const read = path => readFileSync(path, 'utf8');

test('P4 firmware registers the native chat app and starts its lifecycle', () => {
  const cmake = read('main/CMakeLists.txt');
  const main = read('main/app_main.c');
  const lifecycle = read('components/webchat/webchat_lifecycle.c');
  assert.match(cmake, /\bapp_webchat\b/);
  assert.match(cmake, /\bwebchat\b/);
  assert.match(main, /app_webchat_register\(/);
  assert.match(main, /webchat_lifecycle_start\(/);
  assert.match(lifecycle, /webchat_bridge_tick\(/);
  assert.doesNotMatch(lifecycle, /webchat_pair_begin\(/);
});
test('WebSocket uses token authorization and mesh TX', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /authorized\(req\)/);
  assert.match(source, /HTTPD_WS_TYPE_TEXT/);
  assert.match(source, /svc_mesh_send_text\(/);
  assert.match(source, /webchat_history_append\(/);
});
test('The native app shows the shared pairing QR and live network/client status', () => {
  const app = read('components/app_webchat/app_webchat.c');
  assert.match(app, /webchat_show_pair_qr\(T\(T_NAME\), T\(T_QR_CAPTION\)\)/);
  assert.match(app, /svc_net_get\(&net\)/);
  assert.match(app, /webchat_client_count\(&clients\)/);
  assert.match(app, /mesh_msgs_at\(/);
  assert.match(read('components/webchat/webchat_pair_ui.c'), /os_codeview_show\(url/);
  assert.match(read('components/webchat/webchat_runtime.c'), /svc_net_get\(&net\)/);
});
test('Connected phone count excludes expired pairings', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /webchat_client_count\(/);
  assert.match(source, /HTTPD_WS_CLIENT_WEBSOCKET/);
  assert.match(source, /webchat_pair_expired\(\)/);
  assert.match(read('components/webchat/webchat_runtime.c'), /webchat_pair_expired\(\)/);
});
test('Mesh history revision drives websocket RX broadcast', () => {
  assert.match(read('components/webchat/webchat_bridge.c'), /mesh_msgs_revision\(/);
  assert.match(read('components/webchat/webchat_bridge.c'), /httpd_ws_send_frame_async\(/);
  assert.match(read('components/webchat/webchat_lifecycle.c'), /webchat_bridge_tick\(/);
});

test('Native app preserves local pairing and exposes remote relay status', () => {
  const app = read('components/app_webchat/app_webchat.c');
  assert.match(app, /webchat_show_pair_qr/);
  assert.match(app, /webchat_show_remote_pair_qr/);
  assert.match(app, /webchat_remote_status\(/);
  assert.match(app, /webchat_remote_phone_count\(/);
});
test('P4 remote relay uses TLS WebSockets, Ethernet, NVS credentials and reconnect', () => {
  const source = read('components/webchat/webchat_remote.c');
  assert.match(source, /WEBSOCKET_TRANSPORT_OVER_SSL/);
  assert.match(source, /esp_crt_bundle_attach/);
  assert.match(source, /svc_net_eth_status/);
  assert.match(source, /nvs_open/);
  assert.match(source, /reconnect_timeout_ms/);
  assert.match(source, /remote_send_json/);
});
test('Cloud relay provides secure pair claim and phone/device WebSocket relay', () => {
  const source = read('cloud/aether-chat-backend/server.js');
  assert.match(source, /\/v1\/pairings/);
  assert.match(source, /timingSafeEqual/);
  assert.match(source, /role=phone/);
  assert.match(source, /role === "device"/);
  assert.match(source, /PAIR_TTL_MS/);
});
