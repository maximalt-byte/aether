#include "os_netdiag.h"
#include "appload_private.h"
#include "svc_netscan.h"
#include <stdlib.h>
#include <string.h>

static bool owned;

bool os_netdiag_start(const char *host)
{
    if (!appload_running_uses("internet") || !host || !host[0] ||
        strnlen(host, 96) >= 96 || owned ||
        (svc_netscan_busy_mask() & (1u << NETSCAN_PING))) return false;
    if (!svc_netscan_start(NETSCAN_PING, host)) return false;
    owned = true;
    return true;
}

bool os_netdiag_result(os_netdiag_t *out)
{
    if (!owned || !out || out->size != sizeof(*out)) return false;
    netscan_snapshot_t *snap = malloc(sizeof(*snap));
    if (!snap) return false;
    svc_netscan_snapshot(NETSCAN_PING, snap);
    os_netdiag_t result = {.size = sizeof(result), .busy = snap->busy,
        .resolving = snap->resolving, .error = snap->error,
        .sent = snap->sent, .received = snap->received};
    memcpy(result.resolved, snap->resolved, sizeof(result.resolved));
    result.ping_count = snap->ping_count < OS_NETDIAG_RTT_MAX ? snap->ping_count : OS_NETDIAG_RTT_MAX;
    memcpy(result.ping_ms, snap->ping_ms, result.ping_count * sizeof(result.ping_ms[0]));
    free(snap);
    *out = result;
    return true;
}

void os_netdiag_stop(void)
{
    if (owned) {
        svc_netscan_cancel(NETSCAN_PING);
        owned = false;
    }
}
