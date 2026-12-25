import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const source = path => readFileSync(path, 'utf8');
test('V1 enables the ESP-IDF 5.5 HTTP WebSocket feature', () => {
  assert.match(source('sdkconfig.defaults.t_display_p4'), /^CONFIG_HTTPD_WS_SUPPORT=y$/m);
});
test('WebSocket source includes correct HTTP server API and URL formatting', () => {
  const c = source('components/webchat/webchat.c');
  assert.match(c, /#include "esp_http_server.h"/);
  assert.match(c, /httpd_ws_recv_frame\(/);
  assert.match(c, /httpd_ws_send_frame\(/);
  assert.match(c, /\.is_websocket = true/);
  assert.match(c, /"http:\/\/%u\.%u\.%u\.%u\/chat\?token=%s"/);
});
test('Firmware dependency graph includes webchat and HTTP server', () => {
  assert.match(source('main/CMakeLists.txt'), /\bwebchat\b/);
  assert.match(source('components/webchat/CMakeLists.txt'), /esp_http_server/);
});
test('P4 remote relay is configured as an optional outbound WSS client', () => {
  assert.match(source('components/webchat/Kconfig'), /AETHER_WEBCHAT_CLOUD_ENABLED/);
  assert.match(source('components/webchat/Kconfig'), /AETHER_WEBCHAT_CLOUD_URL/);
  assert.match(source('components/webchat/CMakeLists.txt'), /esp_websocket_client/);
  assert.match(source('components/webchat/CMakeLists.txt'), /esp-tls/);
});
