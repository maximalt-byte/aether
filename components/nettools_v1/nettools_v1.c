#include "nettools_v1.h"
#include "svc_net.h"
#include <stdio.h>
#include <string.h>

bool nettools_eth_read(nettools_eth_status_t *out)
{
    if (!out) return false;
    memset(out, 0, sizeof *out);
    net_status_t net = {0};
    if (!svc_net_eth_status(&net)) return false;
    out->connected = net.connected && net.backend == NET_BACKEND_ETH;
    out->link_mbps = net.speed_mbps;
    out->full_duplex = net.full_duplex;
    snprintf(out->ip, sizeof out->ip, "%s", net.ip);
    snprintf(out->gateway, sizeof out->gateway, "%s", net.gw);
    snprintf(out->netmask, sizeof out->netmask, "%s", net.netmask);
    snprintf(out->dns, sizeof out->dns, "%s", net.dns);
    return true;
}

void nettools_eth_summary(const nettools_eth_status_t *status, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    if (!status || !status->connected) {
        snprintf(out, cap, "Ethernet: disconnected");
    } else if (status->link_mbps) {
        snprintf(out, cap, "Ethernet link: %u Mbps, %s duplex (not internet speed)",
                 (unsigned)status->link_mbps, status->full_duplex ? "full" : "half");
    } else {
        snprintf(out, cap, "Ethernet: connected; link speed unavailable");
    }
}
