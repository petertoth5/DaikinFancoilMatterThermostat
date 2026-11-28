/* bus_mwrite_gate.c - see bus_mwrite_gate.h. */

#include "bus_mwrite_gate.h"

ps_res_t mwrite_gate_write(mwrite_gate_t *gate, bool online, int64_t now_ms, mwrite_tx_fn tx,
                           uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    const bool spaced = !gate->have_tx || now_ms - gate->last_tx_ms >= WGM_FC06_SPACING_MS;
    if (!gate->tx_allowed || !online || !spaced) {
        return PS_RES_ERROR;
    }
    gate->tx_allowed = false;
    gate->have_tx = true;
    gate->last_tx_ms = now_ms;
    return tx(addr, reg, value, exc);
}

wgm_bus_event_t mwrite_bus_event_of(wg_reason_t reason)
{
    switch (reason) {
    case WG_DISARM_POLL_OFF: return WGM_BUS_POLL_OFF;
    case WG_DISARM_SILENCE:  return WGM_BUS_SILENCE;
    case WG_DISARM_ADDR:     return WGM_BUS_ADDR;
    case WG_DISARM_LATCHED:  return WGM_BUS_LATCHED;
    default:                 return WGM_BUS_LINK;
    }
}

void mwrite_mark_run_pending(const wgm_run_t *run, wgm_status_t *status)
{
    if (run->phase != WGM_PH_IDLE) {
        status->target[run->target].pending = true;
    }
}
