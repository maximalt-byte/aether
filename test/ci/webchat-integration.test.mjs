import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const read = path => readFileSync(path, 'utf8');

test('P4 firmware build includes webchat component', () => {
  assert.match(read('main/CMakeLists.txt'), /\bwebchat\b/);
  assert.match(read('components/webchat/CMakeLists.txt'), /webchat\.c/);
});

test('HTTP pairing endpoints are protected', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /authorized\(req\)/);
  assert.match(source, /\/chat\/ws/);
  assert.match(source, /HTTPD_WS_TYPE_TEXT/);
});

test('WebSocket TX uses svc_mesh and audit history', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /svc_mesh_send_text\(/);
  assert.match(source, /webchat_history_append\(/);
  assert.match(source, /webchat_mesh_ready\(/);
});

test('QR pairing uses the shared Aether QR renderer', () => {
  const source = read('components/webchat/webchat_pair_ui.c');
  assert.match(source, /os_codeview_show\(/);
});

test('Webchat server is started from the actual firmware lifecycle', () => {
  const source = read('main/app_main.c');
  assert.match(source, /webchat_pair_begin\(|webchat_start\(|webchat_auto_start\(/,
    'webchat currently has no boot lifecycle integration');
});

test('Webchat has an inbound mesh-to-WebSocket delivery path', () => {
  const source = read('components/webchat/webchat.c');
  assert.match(source, /webchat_mesh_rx\(|mesh_msgs_revision\(/,
    'webchat currently does not deliver mesh RX to phone');
});
