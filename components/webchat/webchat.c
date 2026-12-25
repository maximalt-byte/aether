#include "webchat.h"
#include "webchat_history.h"
#include "webchat_runtime.h"
#include "svc_mesh.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "esp_http_server.h"
#include "esp_random.h"
#include "esp_timer.h"

static httpd_handle_t server;
httpd_handle_t webchat_http_handle(void) { return server; }
static char secret[33];
static int64_t expires;
static const char page[] = "<!doctype html><html><meta name='viewport' content='width=device-width,initial-scale=1'><title>Aether</title><body><h1>Aether mesh chat</h1><p>Channel 0. Local network only.</p><input id='text' maxlength='200'><button id='send'>Send</button><pre id='messages'></pre><script>const token=new URLSearchParams(location.search).get('token');const ws=new WebSocket('ws://'+location.host+'/chat/ws?token='+encodeURIComponent(token||''));ws.onmessage=e=>document.getElementById('messages').textContent+=e.data+'\n';document.getElementById('send').onclick=()=>{if(ws.readyState===1)ws.send(document.getElementById('text').value)}</script></body></html>";
static bool authorized(httpd_req_t *req)
{
    char query[128], token[48];
    if (expires == 0 || esp_timer_get_time() >= expires) return false;
    size_t len = httpd_req_get_url_query_len(req);
    if (!len || len >= sizeof(query)) return false;
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK) return false;
    if (httpd_query_key_value(query, "token", token, sizeof(token)) != ESP_OK) return false;
    size_t n = strlen(token);
    unsigned difference = (unsigned)(n ^ 32u);
    for (unsigned i = 0; i < 32; i++) difference |= (unsigned)(secret[i] ^ token[i < n ? i : n]);
    return difference == 0;
}
static esp_err_t page_handler(httpd_req_t *req)
{
    if (!authorized(req)) { httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Pairing required"); return ESP_OK; }
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, page, HTTPD_RESP_USE_STRLEN);
}
static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) {
        if (!authorized(req)) { httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Pairing required"); return ESP_FAIL; }
        return ESP_OK;
    }
    if (esp_timer_get_time() >= expires) return ESP_FAIL;
    httpd_ws_frame_t frame = { .type = HTTPD_WS_TYPE_TEXT };
    esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);
    if (err != ESP_OK || frame.type != HTTPD_WS_TYPE_TEXT || frame.len == 0 || frame.len > 200) return ESP_FAIL;
    uint8_t text[201]; frame.payload = text;
    err = httpd_ws_recv_frame(req, &frame, sizeof(text));
    if (err != ESP_OK || frame.len == 0 || frame.len > 200) return ESP_FAIL;
    text[frame.len] = 0;
    for (size_t i = 0; i < frame.len; i++) if (text[i] < 32 || text[i] == 127) return ESP_FAIL;
    if (!webchat_mesh_ready()) {
        const char *message = "Radio unavailable or not configured";
        httpd_ws_frame_t reply = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)message, .len = strlen(message) };
        return httpd_ws_send_frame(req, &reply);
    }
    mesh_conv_t channel = { .dm = false, .channel = 0, .profile = 0 };
    if (svc_mesh_text_limit(&channel, 0, false, false) < frame.len) return ESP_FAIL;
    svc_mesh_tx_t tx = svc_mesh_send_text(&channel, (const char *)text);
    const char *message = tx == SVC_MESH_TX_OK ? "Queued for LoRa" : "LoRa queue refused message";
    if (tx == SVC_MESH_TX_OK) webchat_history_append("queued", (const char *)text);
    httpd_ws_frame_t reply = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)message, .len = strlen(message) };
    return httpd_ws_send_frame(req, &reply);
}
esp_err_t webchat_start(char *url, unsigned capacity, const char *ipv4)
{
    if (!url || !ipv4 || capacity < 100 || server) return ESP_ERR_INVALID_ARG;
    unsigned a, b, c, d; char extra;
    if (sscanf(ipv4, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return ESP_ERR_INVALID_ARG;
    uint8_t bytes[16]; esp_fill_random(bytes, sizeof(bytes));
    for (unsigned i = 0; i < 16; i++) snprintf(secret + i * 2, 3, "%02x", bytes[i]);
    expires = esp_timer_get_time() + 300000000LL;
    int n = snprintf(url, capacity, "http://%u.%u.%u.%u/chat?token=%s", a, b, c, d, secret);
    if (n < 0 || (unsigned)n >= capacity) { memset(secret, 0, sizeof(secret)); expires = 0; return ESP_ERR_INVALID_SIZE; }
    httpd_config_t config = HTTPD_DEFAULT_CONFIG(); config.server_port = 80;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) return err;
    httpd_uri_t chat = { .uri = "/chat", .method = HTTP_GET, .handler = page_handler };
    httpd_uri_t ws = { .uri = "/chat/ws", .method = HTTP_GET, .handler = ws_handler, .is_websocket = true };
    err = httpd_register_uri_handler(server, &chat);
    if (err == ESP_OK) err = httpd_register_uri_handler(server, &ws);
    if (err != ESP_OK) { httpd_stop(server); server = NULL; }
    return err;
}
void webchat_stop(void)
{
    if (server) { httpd_stop(server); server = NULL; }
    memset(secret, 0, sizeof(secret)); expires = 0;
}

esp_err_t webchat_client_count(size_t *count)
{
    if (!count) {
        return ESP_ERR_INVALID_ARG;
    }
    *count = 0;
    if (!server) {
        return ESP_OK;
    }
    if (webchat_pair_expired()) {
        return ESP_OK;
    }

    int fds[8];
    size_t clients = sizeof(fds) / sizeof(fds[0]);
    esp_err_t err = httpd_get_client_list(server, &clients, fds);
    if (err != ESP_OK) {
        return err;
    }
    for (size_t i = 0; i < clients; i++) {
        if (httpd_ws_get_fd_info(server, fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET) {
            (*count)++;
        }
    }
    return ESP_OK;
}

bool webchat_pair_expired(void)
{
    return server && (expires == 0 || esp_timer_get_time() >= expires);
}
