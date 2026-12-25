#include "webchat_bridge.h"
#include "mesh_msgs.h"
#include "esp_http_server.h"
#include "webchat_remote.h"
#include <stdio.h>
#include <string.h>

/* Only the HTTP component knows the active server handle. */
extern httpd_handle_t webchat_http_handle(void);
static uint32_t last_revision;
static int last_count;

void webchat_bridge_tick(void)
{
    httpd_handle_t server = webchat_http_handle();
    uint32_t revision = mesh_msgs_revision();
    if (revision == last_revision) return;
    int count = mesh_msgs_count();
    if (count < 0) return;
    if (last_revision == 0) { last_count = count; last_revision = revision; return; }
    int start = count >= last_count ? last_count : 0;
    last_revision = revision;
    last_count = count;
    if (start >= count) return;
    /* Bounded fanout. Do not block the LVGL task on slow clients. */
    int fds[8]; size_t clients = sizeof(fds)/sizeof(fds[0]);
    if (httpd_get_client_list(server, &clients, fds) != ESP_OK) return;
    for (int i = start; i < count; ++i) {
        mesh_hist_t *msg = mesh_msgs_at(i);
        if (!msg || !msg->text[0] || msg->reaction) continue;
        char text[MESH_TEXT_MAX];
        snprintf(text, sizeof(text), "%s", msg->text);
        size_t length = strnlen(text, sizeof(text));
        webchat_remote_send_message(text, msg->from == 0);
        if (!server) continue;
        httpd_ws_frame_t frame = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)text, .len = length };
        for (size_t j = 0; j < clients; ++j) {
            if (httpd_ws_get_fd_info(server, fds[j]) == HTTPD_WS_CLIENT_WEBSOCKET)
                httpd_ws_send_frame_async(server, fds[j], &frame);
        }
    }
}
