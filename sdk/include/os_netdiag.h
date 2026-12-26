#pragma once
#include <stdbool.h>
#include <stdint.h>
#define OS_NETDIAG_RTT_MAX 32
typedef struct {
    uint32_t size;
    bool busy;
    bool resolving;
    int32_t error;
    char resolved[16];
    uint32_t sent;
    uint32_t received;
    uint32_t ping_count;
    int16_t ping_ms[OS_NETDIAG_RTT_MAX];
} os_netdiag_t;
bool os_netdiag_start(const char *host);
bool os_netdiag_result(os_netdiag_t *out);
void os_netdiag_stop(void);
