#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool connected;
    uint16_t link_mbps;
    bool full_duplex;
    char ip[16];
    char gateway[16];
    char netmask[16];
    char dns[16];
} nettools_eth_status_t;

/* Populate from the actual Ethernet backend, never from Wi-Fi or guessed data. */
bool nettools_eth_read(nettools_eth_status_t *out);

/* Formats an honest human-readable link summary; does not claim throughput. */
void nettools_eth_summary(const nettools_eth_status_t *status, char *out, size_t cap);
