/* bus_mwrite.c - owns the write_guard_matter of the Matter image and is the only caller of mb_link_write there
 * (spec 021b). Runs in the bus_task task only. */

#include "bus_mwrite.h"
#include "bus_mwrite_gate.h"
#include "log_out.h"
#include "mb_link_write.h"

static struct {
    write_guard_matter_t guard;
    wgm_events_t events;    /* static: bus_task's stack is small */
    poll_sched_t *sched;
    reg_model_t *model;
    bus_mwrite_emit_fn emit;
    mwrite_gate_t gate;
} s_mw;

static ps_res_t tx_fc06(uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    return bus_task_map_result(mb_link_write(addr, reg, value, exc));
}

/* The only FC06 call site. The decisions (step permission, health, own 15 s spacing) are in the gate; ctx is the
 * step's ps_txn_t: its t_start_ms is the instant the write guard books as the write, so both spacings share it. */
static ps_res_t link_write(void *ctx, uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    const ps_txn_t *txn = ctx;
    return mwrite_gate_write(&s_mw.gate, poll_sched_health(s_mw.sched) == PS_ONLINE, txn->t_start_ms,
                             tx_fc06, addr, reg, value, exc);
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
    const wg_env_t wg_env = { .ps = *env, .write = link_write, .write_ctx = txn };
    s_mw.gate.tx_allowed = write_guard_matter_may_transmit(&s_mw.guard, s_mw.sched, env->clock(env->clock_ctx));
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

void bus_mwrite_bus_event(wg_reason_t reason, int64_t now_ms)
{
    write_guard_matter_bus_event(&s_mw.guard, mwrite_bus_event_of(reason), now_ms, &s_mw.events);
    bus_mwrite_emit_events();
}

void bus_mwrite_get_status(int64_t now_ms, wgm_status_t *out)
{
    write_guard_matter_get_status(&s_mw.guard, now_ms, out);
    mwrite_mark_run_pending(&s_mw.guard.run, out);
}
