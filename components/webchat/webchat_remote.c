#include "webchat_remote.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "sdkconfig.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_crt_bundle.h"
#include "esp_websocket_client.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include "svc_net.h"
#include "svc_mesh.h"
#include "webchat_history.h"
#include "webchat_runtime.h"

#ifndef CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED
#define CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED 0
#endif
#ifndef CONFIG_AETHER_WEBCHAT_CLOUD_URL
#define CONFIG_AETHER_WEBCHAT_CLOUD_URL ""
#endif

#define TAG "webchat_remote"
#define NVS_NAMESPACE "webchat_remote"
#define DEVICE_ID_LEN 16
#define DEVICE_KEY_LEN 32

static esp_websocket_client_handle_t s_client;
static webchat_remote_status_t s_status = WEBCHAT_REMOTE_DISABLED;
static size_t s_phone_count;
static char s_device_id[DEVICE_ID_LEN * 2 + 1];
static char s_device_key[DEVICE_KEY_LEN * 2 + 1];
static char s_pair_code[7];
static char s_pair_token[DEVICE_KEY_LEN * 2 + 1];
static int64_t s_pair_expires;
static char s_uri[512];

static void hex_bytes(char *out, size_t bytes)
{
    uint8_t random[32];
    size_t count = bytes > sizeof(random) ? sizeof(random) : bytes;
    esp_fill_random(random, count);
    for (size_t i = 0; i < count; i++) {
        snprintf(out + i * 2, 3, "%02x", random[i]);
    }
    out[count * 2] = 0;
}

static esp_err_t credentials_load(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    size_t id_size = sizeof(s_device_id);
    err = nvs_get_str(handle, "device_id", s_device_id, &id_size);
    if (err != ESP_OK || id_size != sizeof(s_device_id)) {
        hex_bytes(s_device_id, DEVICE_ID_LEN);
        err = nvs_set_str(handle, "device_id", s_device_id);
    }
    size_t key_size = sizeof(s_device_key);
    if (err == ESP_OK) err = nvs_get_str(handle, "device_key", s_device_key, &key_size);
    if (err != ESP_OK || key_size != sizeof(s_device_key)) {
        hex_bytes(s_device_key, DEVICE_KEY_LEN);
        err = nvs_set_str(handle, "device_key", s_device_key);
    }
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    return err;
}

static bool ethernet_available(void)
{
    net_status_t net;
    return svc_net_eth_status(&net) && net.connected;
}

static esp_err_t remote_send_json(cJSON *message)
{
    if (!message) return ESP_ERR_NO_MEM;
    if (!s_client || !esp_websocket_client_is_connected(s_client)) {
        cJSON_Delete(message);
        return ESP_ERR_INVALID_STATE;
    }
    char *json = cJSON_PrintUnformatted(message);
    cJSON_Delete(message);
    if (!json) return ESP_ERR_NO_MEM;
    esp_err_t err = esp_websocket_client_send_text(s_client, json, strlen(json), pdMS_TO_TICKS(1000));
    cJSON_free(json);
    return err;
}

static void on_phone_message(cJSON *message)
{
    cJSON *text = cJSON_GetObjectItem(message, "text");
    cJSON *direction = cJSON_GetObjectItem(message, "direction");
    if (!cJSON_IsString(text) || text->valuestring[0] == 0) return;
    if (!cJSON_IsString(direction) || strcmp(direction->valuestring, "outgoing") != 0) return;
    if (!webchat_mesh_ready()) return;
    size_t length = strnlen(text->valuestring, 200);
    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)text->valuestring[i];
        if (c < 32 || c == 127) return;
    }
    mesh_conv_t channel = { .dm = false, .channel = 0, .profile = 0 };
    if (svc_mesh_text_limit(&channel, 0, false, false) < (int)length) return;
    svc_mesh_tx_t tx = svc_mesh_send_text(&channel, text->valuestring);
    if (tx == SVC_MESH_TX_OK) webchat_history_append("remote-outgoing", text->valuestring);
}

static void websocket_event(void *handler_args, esp_event_base_t base,
                           int32_t event_id, void *event_data)
{
    (void)handler_args;
    (void)base;
    esp_websocket_event_data_t *data = event_data;
    if (event_id == WEBSOCKET_EVENT_CONNECTED) {
        s_status = WEBCHAT_REMOTE_CONNECTED;
        cJSON *auth = cJSON_CreateObject();
        cJSON_AddStringToObject(auth, "type", "auth");
        cJSON_AddStringToObject(auth, "deviceId", s_device_id);
        cJSON_AddStringToObject(auth, "deviceKey", s_device_key);
        remote_send_json(auth);
        if (s_pair_expires > esp_timer_get_time()) {
            cJSON *pair = cJSON_CreateObject();
            cJSON_AddStringToObject(pair, "type", "pair");
            cJSON_AddStringToObject(pair, "code", s_pair_code);
            cJSON_AddStringToObject(pair, "token", s_pair_token);
            cJSON_AddNumberToObject(pair, "expiresAt",
                                    s_pair_expires / 1000LL);
            remote_send_json(pair);
        }
        return;
    }
    if (event_id == WEBSOCKET_EVENT_DISCONNECTED || event_id == WEBSOCKET_EVENT_ERROR) {
        s_status = WEBCHAT_REMOTE_ERROR;
        s_phone_count = 0;
        return;
    }
    if (event_id != WEBSOCKET_EVENT_DATA || !data || data->data_len <= 0) return;
    size_t length = (size_t)data->data_len;
    if (length > 2048) return;
    char *json = calloc(length + 1, 1);
    if (!json) return;
    memcpy(json, data->data_ptr, length);
    cJSON *message = cJSON_Parse(json);
    free(json);
    if (!message) return;
    cJSON *type = cJSON_GetObjectItem(message, "type");
    cJSON *count = cJSON_GetObjectItem(message, "count");
    if (cJSON_IsString(type) && strcmp(type->valuestring, "message") == 0) {
        on_phone_message(message);
    } else if (cJSON_IsString(type) && strcmp(type->valuestring, "phone_count") == 0 &&
               cJSON_IsNumber(count)) {
        s_phone_count = count->valueint > 0 ? (size_t)count->valueint : 0;
    }
    cJSON_Delete(message);
}

void webchat_remote_start(void)
{
    if (!CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED ||
        s_client || !CONFIG_AETHER_WEBCHAT_CLOUD_URL[0]) {
        if (!CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED ||
            !CONFIG_AETHER_WEBCHAT_CLOUD_URL[0]) s_status = WEBCHAT_REMOTE_DISABLED;
        return;
    }
    if (credentials_load() != ESP_OK) {
        s_status = WEBCHAT_REMOTE_ERROR;
        return;
    }
    int uri_length = snprintf(s_uri, sizeof(s_uri), "%s%srole=device&deviceId=%s&deviceKey=%s",
                               CONFIG_AETHER_WEBCHAT_CLOUD_URL,
                               strchr(CONFIG_AETHER_WEBCHAT_CLOUD_URL, '?') ? "&" : "?",
                               s_device_id,
                               s_device_key);
    if (uri_length < 0 || (size_t)uri_length >= sizeof(s_uri)) {
        s_status = WEBCHAT_REMOTE_ERROR;
        return;
    }
    esp_websocket_client_config_t config = {
        .uri = s_uri,
        .transport = WEBSOCKET_TRANSPORT_OVER_SSL,
        .reconnect_timeout_ms = 5000,
        .network_timeout_ms = 10000,
        .pingpong_timeout_sec = 30,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_reconnect = false,
    };
    s_client = esp_websocket_client_init(&config);
    if (!s_client) {
        s_status = WEBCHAT_REMOTE_ERROR;
        return;
    }
    esp_websocket_register_events(s_client, WEBSOCKET_EVENT_ANY,
                                  websocket_event, NULL);
    s_status = WEBCHAT_REMOTE_CONNECTING;
    esp_err_t err = esp_websocket_client_start(s_client);
    if (err != ESP_OK) {
        esp_websocket_client_destroy(s_client);
        s_client = NULL;
        s_status = WEBCHAT_REMOTE_ERROR;
    }
}

void webchat_remote_stop(void)
{
    if (s_client) {
        esp_websocket_client_stop(s_client);
        esp_websocket_client_destroy(s_client);
        s_client = NULL;
    }
    s_status = WEBCHAT_REMOTE_DISABLED;
    s_phone_count = 0;
}

void webchat_remote_poll(void)
{
    if (!CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED ||
        !CONFIG_AETHER_WEBCHAT_CLOUD_URL[0]) {
        s_status = WEBCHAT_REMOTE_DISABLED;
        return;
    }
    if (!ethernet_available()) {
        if (s_client) webchat_remote_stop();
        return;
    }
    if (!s_client) webchat_remote_start();
}

webchat_remote_status_t webchat_remote_status(void)
{
    return s_status;
}

size_t webchat_remote_phone_count(void)
{
    return s_phone_count;
}

esp_err_t webchat_remote_pair_begin(char *url, size_t capacity)
{
    if (!CONFIG_AETHER_WEBCHAT_CLOUD_ENABLED) return ESP_ERR_NOT_SUPPORTED;
    if (!url || capacity < 64 || !CONFIG_AETHER_WEBCHAT_CLOUD_URL[0]) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!ethernet_available()) return ESP_ERR_INVALID_STATE;
    if (!s_client) webchat_remote_start();
    uint32_t code = esp_random() % 1000000U;
    snprintf(s_pair_code, sizeof(s_pair_code), "%06u", (unsigned)(code % 1000000));
    hex_bytes(s_pair_token, DEVICE_KEY_LEN);
    s_pair_expires = esp_timer_get_time() + 300000000LL;

    cJSON *pair = cJSON_CreateObject();
    cJSON_AddStringToObject(pair, "type", "pair");
    cJSON_AddStringToObject(pair, "code", s_pair_code);
    cJSON_AddStringToObject(pair, "token", s_pair_token);
    cJSON_AddNumberToObject(pair, "expiresAt", s_pair_expires / 1000LL);
    esp_err_t send_result = remote_send_json(pair);
    if (send_result != ESP_OK && send_result != ESP_ERR_INVALID_STATE) {
        return send_result;
    }

    char https_url[160];
    const char *p = CONFIG_AETHER_WEBCHAT_CLOUD_URL;
    if (strncmp(p, "wss://", 6) == 0) {
        snprintf(https_url, sizeof(https_url), "https://%s", p + 6);
    } else if (strncmp(p, "ws://", 5) == 0) {
        snprintf(https_url, sizeof(https_url), "http://%s", p + 5);
    } else {
        strlcpy(https_url, p, sizeof(https_url));
    }
    char *slash = strstr(https_url, "/v1/");
    if (slash) *slash = 0;
    int n = snprintf(url, capacity, "%s/pair/%s?token=%s",
                     https_url, s_pair_code, s_pair_token);
    return n >= 0 && (size_t)n < capacity ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

esp_err_t webchat_remote_send_message(const char *text, bool outgoing)
{
    if (!text || !text[0]) return ESP_ERR_INVALID_ARG;
    cJSON *message = cJSON_CreateObject();
    cJSON_AddStringToObject(message, "type", "message");
    cJSON_AddStringToObject(message, "direction", outgoing ? "outgoing" : "incoming");
    cJSON_AddStringToObject(message, "text", text);
    return remote_send_json(message);
}
