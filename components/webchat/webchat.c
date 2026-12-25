#include "webchat.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "esp_http_server.h"
#include "esp_random.h"
#include "esp_timer.h"

static httpd_handle_t server;
static char secret[33];
static int64_t expires;
static const char page[] = "<!doctype html><html><meta name=viewport content='width=device-width,initial-scale=1'><title>Aether pairing</title><body><h1>Aether paired</h1><p>WebSocket echo test only. LoRa is not connected.</p><input id=t maxlength=200><button id=b>Send</button><pre id=log></pre><script>const token=new URLSearchParams(location.search).get('token');const ws=new WebSocket('ws://'+location.host+'/chat/ws?token='+encodeURIComponent(token||''));ws.onmessage=e=>{document.getElementById('log').textContent+=e.data+'\\n'};document.getElementById('b').onclick=()=>{if(ws.readyState===1)ws.send(document.getElementById('t').value)}</script></body></html>";
static bool authorized(httpd_req_t *r){char query[128], token[48];if(esp_timer_get_time()>expires)return false;if(httpd_req_get_url_query_len(r)>=sizeof(query))return false;if(httpd_req_get_url_query_str(r,query,sizeof(query))!=ESP_OK)return false;if(httpd_query_key_value(query,"token",token,sizeof(token))!=ESP_OK)return false;return strlen(token)==32 && strcmp(token,secret)==0;}
static esp_err_t root(httpd_req_t *r){if(!authorized(r)){httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Pairing required");return ESP_OK;}httpd_resp_set_type(r,"text/html; charset=utf-8");httpd_resp_set_hdr(r,"Cache-Control","no-store");return httpd_resp_send(r,page,HTTPD_RESP_USE_STRLEN);}
static esp_err_t ws_handler(httpd_req_t *r){if(r->method==HTTP_GET){if(!authorized(r)){httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Pairing required");return ESP_FAIL;}return ESP_OK;}if(esp_timer_get_time()>expires)return ESP_FAIL;httpd_ws_frame_t f={.type=HTTPD_WS_TYPE_TEXT};esp_err_t e=httpd_ws_recv_frame(r,&f,0);if(e!=ESP_OK||f.len>200)return ESP_FAIL;char buf[201];f.payload=(uint8_t*)buf;e=httpd_ws_recv_frame(r,&f,201);if(e!=ESP_OK)return e;buf[f.len]=0;return httpd_ws_send_frame(r,&f);}
esp_err_t webchat_start(char *url,unsigned cap,const char *ip){if(!url||!ip||cap<100||server)return ESP_ERR_INVALID_ARG;unsigned char bytes[16];esp_fill_random(bytes,sizeof(bytes));for(unsigned i=0;i<16;i++)snprintf(secret+2*i,3,"%02x",bytes[i]);expires=esp_timer_get_time()+300000000LL;int n=snprintf(url,cap,"<scrubbed-url-domain>",ip,secret);if(n<0||(unsigned)n>=cap)return ESP_ERR_INVALID_SIZE;httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();cfg.server_port=80;esp_err_t e=httpd_start(&server,&cfg);if(e!=ESP_OK)return e;httpd_uri_t a={.uri="/chat",.method=HTTP_GET,.handler=root};httpd_uri_t b={.uri="/chat/ws",.method=HTTP_GET,.handler=ws_handler,.is_websocket=true};e=httpd_register_uri_handler(server,&a);if(e==ESP_OK)e=httpd_register_uri_handler(server,&b);if(e!=ESP_OK){httpd_stop(server);server=NULL;}return e;}
void webchat_stop(void){if(server){httpd_stop(server);server=NULL;}memset(secret,0,sizeof(secret));expires=0;}
