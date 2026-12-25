idf_component_register(
    SRCS "app_webchat.c"
    INCLUDE_DIRS "include"
    REQUIRES assets lvgl__lvgl os_core os_i18n os_codeview svc_net meshtastic webchat
)

include("${CMAKE_SOURCE_DIR}/cmake/aether_i18n.cmake")
aether_i18n_generate(${COMPONENT_LIB})
