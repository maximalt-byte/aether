#pragma once
#include <stdbool.h>

/* Protocol ownership for the shared C6 SDIO bus. No protocol may start until
 * its predecessor has completely deinitialized the host slot and power rail. */
typedef enum {
    COPROC_BUS_FREE = 0,
    COPROC_BUS_RID_LINK,
    COPROC_BUS_ESP_HOSTED
} coproc_bus_owner_t;

typedef enum {
    COPROC_DETECT_UNKNOWN = 0,
    COPROC_DETECT_RID_LINK,
    COPROC_DETECT_FOREIGN_CANDIDATE,
    COPROC_DETECT_HOSTED_CONFIRMED
} coproc_detect_t;

typedef struct {
    coproc_bus_owner_t owner;
    coproc_detect_t detected;
} coproc_protocol_gate_t;

static inline void coproc_protocol_gate_init(coproc_protocol_gate_t *g)
{
    if (g) { g->owner = COPROC_BUS_FREE; g->detected = COPROC_DETECT_UNKNOWN; }
}

static inline bool coproc_protocol_gate_acquire(coproc_protocol_gate_t *g, coproc_bus_owner_t owner)
{
    if (!g || owner == COPROC_BUS_FREE || g->owner != COPROC_BUS_FREE) return false;
    g->owner = owner;
    return true;
}

static inline bool coproc_protocol_gate_release(coproc_protocol_gate_t *g, coproc_bus_owner_t owner)
{
    if (!g || owner == COPROC_BUS_FREE || g->owner != owner) return false;
    g->owner = COPROC_BUS_FREE;
    return true;
}

static inline bool coproc_protocol_gate_can_probe_hosted(const coproc_protocol_gate_t *g)
{
    return g && g->owner == COPROC_BUS_FREE &&
           g->detected == COPROC_DETECT_FOREIGN_CANDIDATE;
}

static inline bool coproc_protocol_gate_confirm_hosted(coproc_protocol_gate_t *g, bool rpc_ok)
{
    if (!g || g->owner != COPROC_BUS_ESP_HOSTED ||
        g->detected != COPROC_DETECT_FOREIGN_CANDIDATE || !rpc_ok) return false;
    g->detected = COPROC_DETECT_HOSTED_CONFIRMED;
    return true;
}
