/* External Aether app ABI. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#ifdef __cplusplus
extern "C" {
#endif
#define AETHER_API_MAJOR 1
#define AETHER_API_MINOR 8
#if defined(AETHER_APP_API_MAJOR) && defined(AETHER_APP_API_MINOR)
#define AETHER_API ((AETHER_APP_API_MAJOR << 16) | AETHER_APP_API_MINOR)
#else
#define AETHER_API ((AETHER_API_MAJOR << 16) | AETHER_API_MINOR)
#endif
typedef struct {
    uint32_t api;
    void (*on_create)(lv_obj_t *root);
    void (*on_destroy)(void);
    void (*on_resume)(void);
    bool (*on_back)(void);
    void (*on_home)(void);
} aether_app_t;
#define AETHER_APP(desc)                                                        \
    __attribute__((visibility("default"))) int aether_app_entry(int argc, char **argv) \
    {                                                                           \
        if (argc == 1 && argv && argv[0]) {                                     \
            *(const aether_app_t **)(void *)argv[0] = &(desc);                 \
        }                                                                       \
        return 0;                                                               \
    }
#ifdef __cplusplus
}
#endif
