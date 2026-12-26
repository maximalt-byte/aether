#include <assert.h>
#include "../components/coproc/include/coproc_protocol_gate.h"
int main(void)
{
    coproc_protocol_gate_t g;
    coproc_protocol_gate_init(&g);
    assert(coproc_protocol_gate_acquire(&g, COPROC_BUS_RID_LINK));
    assert(!coproc_protocol_gate_acquire(&g, COPROC_BUS_ESP_HOSTED));
    assert(!coproc_protocol_gate_release(&g, COPROC_BUS_ESP_HOSTED));
    assert(coproc_protocol_gate_release(&g, COPROC_BUS_RID_LINK));
    g.detected = COPROC_DETECT_FOREIGN_CANDIDATE;
    assert(coproc_protocol_gate_can_probe_hosted(&g));
    assert(coproc_protocol_gate_acquire(&g, COPROC_BUS_ESP_HOSTED));
    assert(!coproc_protocol_gate_confirm_hosted(&g, false));
    assert(coproc_protocol_gate_confirm_hosted(&g, true));
    assert(!coproc_protocol_gate_can_probe_hosted(&g));
    assert(coproc_protocol_gate_release(&g, COPROC_BUS_ESP_HOSTED));
    return 0;
}
