#pragma once

/* bus_mwrite_gate.h - the pure decisions of bus_mwrite.c (spec 021b; pure C99, no IDF, host-tested).
 * The FC06 adapter keeps its own record of the last transmit, independent of the write_guard_matter bookkeeping,
 * so that a bug there cannot bring two frames closer than WGM_FC06_SPACING_MS (fail-closed). */

#include <stdbool.h>
#include <stdint.h>
#include "poll_sched.h"
#include "write_guard.h"
#include "write_guard_matter.h"

typedef struct {
    bool tx_allowed;      /* write_guard_matter_may_transmit at the start of the current step */
    bool have_tx;
    int64_t last_tx_ms;   /* set only when the transmit function was actually called */
} mwrite_gate_t;

typedef ps_res_t (*mwrite_tx_fn)(uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc);

/* Calls tx (the only way to the bus) or refuses with PS_RES_ERROR, without calling it, if the step did not allow
 * a transmit, the bus is not ONLINE, or the last call of tx is less than WGM_FC06_SPACING_MS ago. A call
 * consumes the step's permission. */
ps_res_t mwrite_gate_write(mwrite_gate_t *gate, bool online, int64_t now_ms, mwrite_tx_fn tx,
                           uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc);

/* wg_reason_t of the shared bus_task hooks to the policy's bus event; any reason that is not listed reads as LINK
 * (the most conservative). */
wgm_bus_event_t mwrite_bus_event_of(wg_reason_t reason);

/* A target is pending from its intent until its run ends: the slot of write_guard_matter_get_status is empty while
 * the run is past it, but the write is still going to produce an outcome. */
void mwrite_mark_run_pending(const wgm_run_t *run, wgm_status_t *status);
