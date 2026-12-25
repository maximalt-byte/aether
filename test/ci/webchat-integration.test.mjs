import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const read = path => readFileSync(path, 'utf8');

test('P4 firmware links and starts the webchat lifecycle', () => {
  assert.match(read('main/CMakeLists.txt'), /\bwebchat\b/);
  assert.match(read('main/app_main.c'), /webchat_lifecycle_start\(/);
  assert.match(read('components/webchat/webchat_lifecycle.c'), /webchat_pair_begin\(/);
});
test('WebSocket uses token authorization and mesh TX', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /authorized\(req\)/);
  assert.match(source, /HTTPD_WS_TYPE_TEXT/);
  assert.match(source, /svc_mesh_send_text\(/);
  assert.match(source, /webchat_history_append\(/);
});
test('QR uses the shared renderer with the current network address', () => {
  assert.match(read('components/webchat/webchat_lifecycle.c'), /os_codeview_show\(url/);
  assert.match(read('components/webchat/webchat_runtime.c'), /svc_net_get\(&net\)/);
});
test('Mesh history revision drives websocket RX broadcast', () => {
  assert.match(read('components/webchat/webchat_bridge.c'), /mesh_msgs_revision\(/);
  assert.match(read('components/webchat/webchat_bridge.c'), /httpd_ws_send_frame_async\(/);
  assert.match(read('components/webchat/webchat_lifecycle.c'), /webchat_bridge_tick\(/);
});
