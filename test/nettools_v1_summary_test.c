#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../components/nettools_v1/include/nettools_v1.h"

/* Unit-test the presentation model independently of hardware. */
void nettools_eth_summary(const nettools_eth_status_t *status, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    if (!status || !status->connected) snprintf(out, cap, "Ethernet: disconnected");
    else if (status->link_mbps) snprintf(out, cap, "Ethernet link: %u Mbps, %s duplex (not internet speed)",
        (unsigned)status->link_mbps, status->full_duplex ? "full" : "half");
    else snprintf(out, cap, "Ethernet: connected; link speed unavailable");
}
int main(void)
{
    char buf[128];
    nettools_eth_status_t s = {0};
    nettools_eth_summary(&s, buf, sizeof buf);
    assert(strstr(buf, "disconnected"));
    s.connected = true; s.link_mbps = 100; s.full_duplex = true;
    nettools_eth_summary(&s, buf, sizeof buf);
    assert(strstr(buf, "100 Mbps") && strstr(buf, "not internet speed"));
    nettools_eth_summary(&s, buf, 1);
    assert(buf[0] == '\0');
    return 0;
}
