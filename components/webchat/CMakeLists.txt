idf_component_register(SRCS "webchat.c" "webchat_runtime.c" INCLUDE_DIRS "include" REQUIRES esp_http_server esp_timer esp_system svc_net svc_mesh)
