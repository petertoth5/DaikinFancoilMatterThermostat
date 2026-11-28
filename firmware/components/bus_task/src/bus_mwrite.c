/* bus_mwrite.c - owns the write_guard_matter of the Matter image and is the only caller of mb_link_write there
 * (spec 021b). Runs in the bus_task task only. */

#include "bus_mwrite.h"
#include "log_out.h"
#include "mb_link_write.h"

static struct {
    write_guard_matter_t guard;
    wgm_events_t events;    /* static: bus_task's stack is small */
    poll_sched_t *sched;
    reg_model_t *model;
    bus_mwrite_emit_fn emit;
    bool tx_allowed;        /* write_guard_matter_may_transmit at the start of the current step */
} s_mw;

/* The only FC06 call site. do_write has already recorded this frame's start in the guard when it calls us, so
 * the guard's spacing term can no longer be asked here: bus_mwrite_step asked it at the start of the same step
 * (tx_allowed). The live health check is repeated: no path leads to the bus while the bus is not ONLINE. */
static ps_res_t link_write(void *ctx, uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    (void)ctx;
    if (!s_mw.tx_allowed || poll_sched_health(s_mw.sched) != PS_ONLINE) {
        return PS_RES_ERROR;
    }
    return bus_task_map_result(mb_link_write(addr, reg, value, exc));
}

esp_err_t bus_mwrite_init(poll_sched_t *sched, reg_model_t *model, const mb_link_config_t *link,
                          bus_mwrite_emit_fn emit)
{
    s_mw.sched = sched;
    s_mw.model = model;
    s_mw.emit = emit;
    write_guard_matter_init(&s_mw.guard);
    return mb_link_write_configure(link);
}

bool bus_mwrite_emit_events(void)
{
    char line[LOG_OUT_MAX_LINE];
    for (size_t i = 0; i < s_mw.events.n; i++) {
        if (write_guard_matter_format_event(line, sizeof(line), &s_mw.events.e[i]) > 0) {
            s_mw.emit(line);
        }
    }
    bool any = s_mw.events.n > 0;
    s_mw.events.n = 0;
    return any;
}

bool bus_mwrite_step(const ps_env_t *env, ps_txn_t *txn, int64_t *wait_until_ms)
{
    const wg_env_t wg_env = { .ps = *env, .write = link_write, .write_ctx = NULL };
    s_mw.tx_allowed = write_guard_matter_may_transmit(&s_mw.guard, s_mw.sched, env->clock(env->clock_ctx));
    return write_guard_matter_step(&s_mw.guard, s_mw.sched, s_mw.model, &wg_env, txn, &s_mw.events, wait_until_ms);
}

void bus_mwrite_intent(uint32_t target, uint32_t value, int64_t now_ms)
{
    if (target >= WGM_T_COUNT || value > UINT16_MAX) {
        return;
    }
    const wgm_intent_t in = { .target = (wgm_target_t)target, .value = (uint16_t)value };
    write_guard_matter_intent(&s_mw.guard, s_mw.sched, s_mw.model, &in, now_ms, &s_mw.events);
    bus_mwrite_emit_events();
}

static wgm_bus_event_t bus_event_of(wg_reason_t reason)
{
    switch (reason) {
    case WG_DISARM_POLL_OFF: return WGM_BUS_POLL_OFF;
    case WG_DISARM_SILENCE:  return WGM_BUS_SILENCE;
    case WG_DISARM_ADDR:     return WGM_BUS_ADDR;
    case WG_DISARM_LATCHED:  return WGM_BUS_LATCHED;
    default:                 return WGM_BUS_LINK;   /* LINK, and the most conservative reading of any other reason */
    }
}

void bus_mwrite_bus_event(wg_reason_t reason, int64_t now_ms)
{
    write_guard_matter_bus_event(&s_mw.guard, bus_event_of(reason), now_ms, &s_mw.events);
    bus_mwrite_emit_events();
}

void bus_mwrite_get_status(int64_t now_ms, wgm_status_t *out)
{
    write_guard_matter_get_status(&s_mw.guard, now_ms, out);
}
