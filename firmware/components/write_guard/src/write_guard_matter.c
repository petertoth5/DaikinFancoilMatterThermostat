/* write_guard_matter.c - Matter write policy: intents -> guarded PRE -> WRITE -> VERIFY [-> SETTLE]
 * sequences (spec 021a; pure C99). See write_guard_matter.h for the contract. One intent runs at a
 * time; the others wait in one pending slot per target (newest wins). */

#include "write_guard_matter.h"
#include <string.h>
#include "daikin_regs.h"

/* Registers named by the rules (wiki register-map). */
#define REG_PRG      DR_PRG_REG   /* 201: fan bits 0-2, standby bit 7 */
#define REG_STAT     104u         /* D15: season while 233 = 0 */
#define REG_SP       231u
#define REG_SEASON   233u         /* 0 auto, 3 winter (heat), 5 summer (cool) */
#define REG_SPL      202u
#define REG_SPH      203u
#define REG_SPL_W    245u
#define REG_SPH_W    246u
#define REG_WEB      247u

#define SEASON_AUTO    0u
#define SEASON_HEAT    3u
#define SEASON_COOL    5u
#define STAT_BIT_COOL  0x0001u    /* 104 bit 0 (flag-registers, D15) */
#define STAT_BIT_HEAT  0x0002u    /* 104 bit 1 */
#define FULL_WORD      0xFFFFu
#define SP_STEP_RAW    5u         /* 0.5 C in raw tenths */
#define SP_CENTI_PER_RAW 10       /* raw tenths of a degree to 0.01 C */
#define MS_PER_HOUR    3600000
#define MS_PER_DAY     86400000

/* Fan codes written, raw bits 0-2 of 201 (flag-registers "Fan mode observed"): Auto, Low, High. */
static const uint16_t k_fan_code[] = { WG_FAN_AUTO, WG_FAN_SILENT, WG_FAN_MAX };

/* Register 247 flags: flag n = bit n (inferred, wiki web-restriction-flags); same reading as write_guard.c. */
#define WEB_FLAG(n)               (1u << (n))
#define WEB_FLAGS_BLOCKING        (WEB_FLAG(1) | WEB_FLAG(2) | WEB_FLAG(3) | WEB_FLAG(6) | WEB_FLAG(7) | WEB_FLAG(8))
#define WEB_FLAG_INHIBIT_EXTREMES 4u
#define WEB_FLAG_SETPOINT_LIMIT   5u
#define WEB_FLAG_LAST             8u

/* ------------------------------------------------------------ model access */

static bool model_value(const reg_model_t *m, uint16_t reg, uint16_t *raw)
{
    rm_entry_t e;
    if (!reg_model_get(m, reg, &e) || !e.has_value) {
        return false;
    }
    *raw = e.raw;
    return true;
}

/* "Fresh OK": an OK read, fresh, inside the register's fixed range. */
static bool fresh_ok(const reg_model_t *m, uint16_t reg, int64_t now_ms, uint16_t *raw)
{
    rm_entry_t e;
    if (!reg_model_get(m, reg, &e) || e.avail != RM_OK || e.out_of_range || !reg_model_fresh(m, reg, now_ms)) {
        return false;
    }
    if (raw != NULL) {
        *raw = e.raw;
    }
    return true;
}

static uint16_t model_raw_or_zero(const reg_model_t *m, uint16_t reg)
{
    uint16_t raw = 0;
    (void)model_value(m, reg, &raw);
    return raw;
}

/* Lowest blocking flag number set in flags, 0 if none. */
static unsigned blocking_flag(uint16_t flags)
{
    for (unsigned n = 1; n <= WEB_FLAG_LAST; n++) {
        if ((WEB_FLAGS_BLOCKING & WEB_FLAG(n)) != 0u && (flags & WEB_FLAG(n)) != 0u) {
            return n;
        }
    }
    return 0;
}

/* ------------------------------------------------------------ check (MW2) */

static bool reject_with(wgm_reject_info_t *why, wgm_reject_t reason, uint16_t detail)
{
    why->reason = reason;
    why->detail = detail;
    return false;
}

static bool all_fresh(const reg_model_t *m, const uint16_t *regs, size_t count, int64_t now_ms,
                      wgm_reject_info_t *why)
{
    for (size_t i = 0; i < count; i++) {
        if (!fresh_ok(m, regs[i], now_ms, NULL)) {
            return reject_with(why, WGM_REJ_STALE, regs[i]);
        }
    }
    return true;
}

static bool intent_valid(const wgm_intent_t *in)
{
    switch (in->target) {
    case WGM_T_SP:    return in->value % SP_STEP_RAW == 0u;
    case WGM_T_MODE:  return in->value <= WGM_MODE_COOL;
    case WGM_T_FAN:   return in->value <= WGM_FAN_HIGH;
    case WGM_T_COUNT: break;
    }
    return false;
}

static int32_t max_i32(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t min_i32(int32_t a, int32_t b) { return a < b ? a : b; }

/* [202,203] and, with flag 5, [245,246], inside the fixed 231 bounds; with flag 4 the ends are out (PR5). */
static void setpoint_range(const reg_model_t *m, uint16_t flags, uint16_t *lo, uint16_t *hi)
{
    const dr_reg_t *sp = daikin_regs_find(REG_SP);
    int32_t low = max_i32(model_raw_or_zero(m, REG_SPL), sp->min_raw);
    int32_t high = min_i32(model_raw_or_zero(m, REG_SPH), sp->max_raw);
    if ((flags & WEB_FLAG(WEB_FLAG_SETPOINT_LIMIT)) != 0u) {
        low = max_i32(low, model_raw_or_zero(m, REG_SPL_W));
        high = min_i32(high, model_raw_or_zero(m, REG_SPH_W));
    }
    if ((flags & WEB_FLAG(WEB_FLAG_INHIBIT_EXTREMES)) != 0u) {
        low = max_i32(low, sp->min_raw + 1);
        high = min_i32(high, sp->max_raw - 1);
    }
    *lo = (uint16_t)low;
    *hi = (uint16_t)high;
}

static bool check_setpoint(const reg_model_t *m, const wgm_intent_t *in, int64_t now_ms, uint16_t flags,
                           wgm_reject_info_t *why)
{
    static const uint16_t base[] = { REG_SP, REG_SPL, REG_SPH, REG_WEB };
    static const uint16_t web_limits[] = { REG_SPL_W, REG_SPH_W };
    if (!all_fresh(m, base, sizeof(base) / sizeof(base[0]), now_ms, why)) {
        return false;
    }
    if ((flags & WEB_FLAG(WEB_FLAG_SETPOINT_LIMIT)) != 0u &&
        !all_fresh(m, web_limits, sizeof(web_limits) / sizeof(web_limits[0]), now_ms, why)) {
        return false;
    }
    uint16_t lo, hi;
    setpoint_range(m, flags, &lo, &hi);
    if (in->value < lo || in->value > hi) {
        why->lo = lo;
        why->hi = hi;
        return reject_with(why, WGM_REJ_LIMIT, 0);
    }
    return true;
}

bool write_guard_matter_setpoint_centi_in_limits(const reg_model_t *m, int16_t centi)
{
    uint16_t lo, hi;
    setpoint_range(m, model_raw_or_zero(m, REG_WEB), &lo, &hi);
    return centi >= (int32_t)lo * SP_CENTI_PER_RAW && centi <= (int32_t)hi * SP_CENTI_PER_RAW;
}

static bool mode_undefined(uint16_t prg)
{
    return (prg & DR_PRG_MODE_MASK) > WG_FAN_MAX;   /* bits 100-111 are not defined (A6) */
}

static bool check_mode(const reg_model_t *m, const wgm_intent_t *in, int64_t now_ms, wgm_reject_info_t *why)
{
    uint16_t prg, season;
    if (!fresh_ok(m, REG_WEB, now_ms, NULL)) {   /* the web flags are the lock of every target (W9) */
        return reject_with(why, WGM_REJ_STALE, REG_WEB);
    }
    if (!fresh_ok(m, REG_PRG, now_ms, &prg)) {
        return reject_with(why, WGM_REJ_STALE, REG_PRG);
    }
    if (!fresh_ok(m, REG_SEASON, now_ms, &season)) {
        return reject_with(why, WGM_REJ_STALE, REG_SEASON);
    }
    if (season == SEASON_AUTO && !fresh_ok(m, REG_STAT, now_ms, NULL)) {
        return reject_with(why, WGM_REJ_STALE, REG_STAT);
    }
    bool writes_201 = in->value == WGM_MODE_OFF || (prg & DR_PRG_STBY_BIT) != 0u;
    if (writes_201 && mode_undefined(prg)) {
        return reject_with(why, WGM_REJ_UNDEFINED_MODE, 0);
    }
    return true;
}

static bool check_fan(const reg_model_t *m, int64_t now_ms, wgm_reject_info_t *why)
{
    uint16_t prg;
    if (!fresh_ok(m, REG_WEB, now_ms, NULL)) {
        return reject_with(why, WGM_REJ_STALE, REG_WEB);
    }
    if (!fresh_ok(m, REG_PRG, now_ms, &prg)) {
        return reject_with(why, WGM_REJ_STALE, REG_PRG);
    }
    if (mode_undefined(prg)) {
        return reject_with(why, WGM_REJ_UNDEFINED_MODE, 0);
    }
    if ((prg & DR_PRG_STBY_BIT) != 0u) {
        return reject_with(why, WGM_REJ_STANDBY, 0);
    }
    return true;
}

static bool check_caps(const wgm_status_t *st, wgm_reject_info_t *why)
{
    if (st->hour_count >= WGM_CAP_HOUR) {
        return reject_with(why, WGM_REJ_CAP_HOUR, 0);
    }
    if (st->day_count >= WGM_CAP_DAY) {
        return reject_with(why, WGM_REJ_CAP_DAY, 0);
    }
    return true;
}

bool write_guard_matter_check(const wgm_status_t *st, ps_health_t h, const reg_model_t *m,
                              const wgm_intent_t *in, int64_t now_ms, wgm_reject_info_t *why)
{
    memset(why, 0, sizeof(*why));
    if (!intent_valid(in)) {
        return reject_with(why, WGM_REJ_INVALID, 0);
    }
    if (h != PS_ONLINE) {
        return reject_with(why, WGM_REJ_HEALTH, 0);
    }
    if (st->latched) {
        return reject_with(why, WGM_REJ_LATCHED, 0);
    }
    uint16_t flags = model_raw_or_zero(m, REG_WEB);   /* last known, whatever its age: a stale set flag still blocks */
    unsigned flag = blocking_flag(flags);
    if (flag != 0u) {
        return reject_with(why, WGM_REJ_WEB_FLAG, (uint16_t)flag);
    }
    bool ok = true;
    switch (in->target) {
    case WGM_T_SP:    ok = check_setpoint(m, in, now_ms, flags, why); break;
    case WGM_T_MODE:  ok = check_mode(m, in, now_ms, why); break;
    case WGM_T_FAN:   ok = check_fan(m, now_ms, why); break;
    case WGM_T_COUNT: break;
    }
    return ok && check_caps(st, why);
}

/* ------------------------------------------------------------ events and outcomes */

static wgm_event_t *push_event(wgm_events_t *ev, wgm_ev_kind_t kind, int64_t now_ms)
{
    /* A full container reuses its last slot; WGM_EVENTS_MAX covers the longest sequence of one call. */
    size_t slot = ev->n < WGM_EVENTS_MAX ? ev->n++ : WGM_EVENTS_MAX - 1u;
    memset(&ev->e[slot], 0, sizeof(ev->e[slot]));
    ev->e[slot].kind = kind;
    ev->e[slot].t_ms = now_ms;
    return &ev->e[slot];
}

static void set_outcome(write_guard_matter_t *g, wgm_target_t target, wgm_outcome_t outcome)
{
    g->outcome_seq[target]++;
    g->last_outcome[target] = outcome;
}

static void end_run(write_guard_matter_t *g, wgm_outcome_t outcome)
{
    set_outcome(g, g->run.target, outcome);
    g->run.phase = WGM_PH_IDLE;
}

static void reject_slot(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms, wgm_target_t t,
                        const wgm_reject_info_t *why)
{
    wgm_event_t *e = push_event(ev, WGM_EV_REJECT, now_ms);
    e->intent.target = t;
    e->intent.value = g->slot[t].value;
    e->reject = *why;
    g->slot[t].used = false;
    set_outcome(g, t, WGM_OUT_REJECTED);
}

static void reject_all_slots(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms, wgm_reject_t reason)
{
    wgm_reject_info_t why;
    memset(&why, 0, sizeof(why));
    why.reason = reason;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        if (g->slot[t].used) {
            reject_slot(g, ev, now_ms, (wgm_target_t)t, &why);
        }
    }
}

/* ------------------------------------------------------------ status and caps */

void write_guard_matter_init(write_guard_matter_t *g)
{
    memset(g, 0, sizeof(*g));
}

void write_guard_matter_get_status(const write_guard_matter_t *g, int64_t now_ms, wgm_status_t *out)
{
    memset(out, 0, sizeof(*out));
    out->latched = g->latched;
    out->failures = g->failures;
    out->hour_count = now_ms / MS_PER_HOUR == g->hour_bucket ? g->hour_count : 0;
    out->day_count = now_ms / MS_PER_DAY == g->day_bucket ? g->day_count : 0;
    out->settling = g->run.phase == WGM_PH_VERIFY || g->run.phase == WGM_PH_SETTLE;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        out->target[t].pending = g->slot[t].used;
        out->target[t].outcome_seq = g->outcome_seq[t];
        out->target[t].last_outcome = g->last_outcome[t];
    }
}

/* V7: fixed buckets of the uptime clock; a bucket change resets its counter. */
static void count_frame(write_guard_matter_t *g, int64_t now_ms)
{
    if (now_ms / MS_PER_HOUR != g->hour_bucket) {
        g->hour_bucket = now_ms / MS_PER_HOUR;
        g->hour_count = 0;
    }
    if (now_ms / MS_PER_DAY != g->day_bucket) {
        g->day_bucket = now_ms / MS_PER_DAY;
        g->day_count = 0;
    }
    g->hour_count++;
    g->day_count++;
}

/* ------------------------------------------------------------ intents (MW3) */

/* What the panel shows now for the fields an intent would change; the local-change reference. */
static void capture_baseline(const reg_model_t *m, wgm_target_t t, uint16_t *a, uint16_t *b)
{
    *a = 0;
    *b = 0;
    switch (t) {
    case WGM_T_SP:    *a = model_raw_or_zero(m, REG_SP); break;
    case WGM_T_MODE:  *a = model_raw_or_zero(m, REG_PRG) & DR_PRG_STBY_BIT; *b = model_raw_or_zero(m, REG_SEASON); break;
    case WGM_T_FAN:   *a = model_raw_or_zero(m, REG_PRG) & DR_PRG_MODE_MASK; break;
    case WGM_T_COUNT: break;
    }
}

/* true if the panel changed a baseline field; *reg and *value name the first one. */
static bool local_change(const reg_model_t *m, wgm_target_t t, uint16_t base_a, uint16_t base_b, uint16_t *reg,
                         uint16_t *value)
{
    uint16_t now_a, now_b;
    capture_baseline(m, t, &now_a, &now_b);
    if (now_a != base_a) {
        *reg = t == WGM_T_SP ? REG_SP : REG_PRG;
        *value = now_a;
        return true;
    }
    if (t == WGM_T_MODE && now_b != base_b) {
        *reg = REG_SEASON;
        *value = now_b;
        return true;
    }
    return false;
}

static wgm_status_t status_now(const write_guard_matter_t *g, int64_t now_ms)
{
    wgm_status_t st;
    write_guard_matter_get_status(g, now_ms, &st);
    return st;
}

bool write_guard_matter_intent(write_guard_matter_t *g, const poll_sched_t *s, const reg_model_t *m,
                               const wgm_intent_t *in, int64_t now_ms, wgm_events_t *ev)
{
    ev->n = 0;
    wgm_status_t st = status_now(g, now_ms);
    wgm_reject_info_t why;
    if (!write_guard_matter_check(&st, poll_sched_health(s), m, in, now_ms, &why)) {
        if (why.reason != WGM_REJ_INVALID) {
            wgm_event_t *e = push_event(ev, WGM_EV_REJECT, now_ms);
            e->intent = *in;
            e->reject = why;
        }
        return false;
    }
    push_event(ev, WGM_EV_INTENT, now_ms)->intent = *in;
    wgm_slot_t *slot = &g->slot[in->target];
    if (!slot->used) {
        memset(slot, 0, sizeof(*slot));
        slot->used = true;
        slot->first_ms = now_ms;
        slot->fill_order = g->fill_counter++;
        slot->addr = poll_sched_addr(s);
        slot->rebase = g->run.phase != WGM_PH_IDLE && g->run.target == in->target;
        capture_baseline(m, in->target, &slot->base_a, &slot->base_b);
    }
    slot->value = in->value;
    slot->debounce_end_ms = now_ms + WGM_DEBOUNCE_MS;
    return true;
}

static void expire_slots(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms)
{
    wgm_reject_info_t why;
    memset(&why, 0, sizeof(why));
    why.reason = WGM_REJ_EXPIRED;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        if (g->slot[t].used && now_ms >= g->slot[t].first_ms + WGM_INTENT_EXPIRY_MS) {
            reject_slot(g, ev, now_ms, (wgm_target_t)t, &why);
        }
    }
}

/* PR7: a panel change seen by a poll while the intent waits cancels it. */
static void drop_local_pending(write_guard_matter_t *g, const reg_model_t *m, wgm_events_t *ev, int64_t now_ms)
{
    for (int i = 0; i < WGM_T_COUNT; i++) {
        wgm_target_t t = (wgm_target_t)i;
        wgm_slot_t *slot = &g->slot[i];
        if (!slot->used) {
            continue;
        }
        if (slot->rebase) {   /* our own write of this target moves the register: new reference once it ended */
            if (g->run.phase == WGM_PH_IDLE || g->run.target != t) {
                capture_baseline(m, t, &slot->base_a, &slot->base_b);
                slot->rebase = false;
            }
            continue;
        }
        uint16_t reg, value;
        if (local_change(m, t, slot->base_a, slot->base_b, &reg, &value)) {
            wgm_event_t *e = push_event(ev, WGM_EV_DROP, now_ms);
            e->reg = reg;
            e->new_raw = value;
            slot->used = false;
            set_outcome(g, t, WGM_OUT_DROPPED);
        }
    }
}

/* ------------------------------------------------------------ ops of one intent (MW4) */

static uint16_t season_for(uint16_t mode)
{
    return mode == WGM_MODE_HEAT ? SEASON_HEAT : SEASON_COOL;
}

/* Register, changeable bits, wanted bits and local-change reference of the current op of the run. */
static void set_op(wgm_run_t *r)
{
    r->mask = FULL_WORD;
    switch (r->target) {
    case WGM_T_SP:
        r->reg = REG_SP; r->want = r->value; r->base_field = r->base_a;
        break;
    case WGM_T_MODE:
        if (r->value != WGM_MODE_OFF && r->op == 0) {   /* PR2: 233 first, then clear the standby bit */
            r->reg = REG_SEASON; r->want = season_for(r->value); r->base_field = r->base_b;
            break;
        }
        r->reg = REG_PRG; r->mask = DR_PRG_STBY_BIT; r->base_field = r->base_a;
        r->want = r->value == WGM_MODE_OFF ? DR_PRG_STBY_BIT : 0u;
        break;
    case WGM_T_FAN:
        r->reg = REG_PRG; r->mask = DR_PRG_MODE_MASK; r->want = k_fan_code[r->value]; r->base_field = r->base_a;
        break;
    case WGM_T_COUNT:
        break;
    }
    r->mask &= daikin_regs_write_mask(r->reg);
}

static void begin_run(write_guard_matter_t *g, const wgm_slot_t *slot, wgm_target_t t)
{
    wgm_run_t *r = &g->run;
    memset(r, 0, sizeof(*r));
    r->phase = WGM_PH_PRE;
    r->target = t;
    r->value = slot->value;
    r->base_a = slot->base_a;
    r->base_b = slot->base_b;
    r->addr = slot->addr;
    r->n_ops = (t == WGM_T_MODE && r->value != WGM_MODE_OFF) ? 2u : 1u;
    set_op(r);
}

/* DONE, SKIP and LANDED let the next op start; anything else ends the intent with that outcome. */
static void op_finished(write_guard_matter_t *g, wgm_outcome_t outcome)
{
    wgm_run_t *r = &g->run;
    bool success = outcome == WGM_OUT_DONE || outcome == WGM_OUT_SKIP || outcome == WGM_OUT_LANDED;
    if (success && (uint8_t)(r->op + 1u) < r->n_ops) {
        r->op++;
        r->phase = WGM_PH_PRE;
        set_op(r);
        return;
    }
    end_run(g, outcome);
}

/* ------------------------------------------------------------ latch (MW9) */

static void latch(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms)
{
    g->latched = true;
    push_event(ev, WGM_EV_LATCHED, now_ms)->failures = g->failures;
    reject_all_slots(g, ev, now_ms, WGM_REJ_LATCHED);
}

static void fail_run(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms, wgm_fail_t fail, uint16_t value)
{
    if (g->failures < UINT8_MAX) {
        g->failures++;
    }
    wgm_event_t *e = push_event(ev, WGM_EV_FAIL, now_ms);
    e->reg = g->run.reg;
    e->fail = fail;
    e->new_raw = value;
    e->exc = g->run.exc;
    e->failures = g->failures;
    end_run(g, WGM_OUT_FAILED);
    if (g->failures >= WGM_MAX_FAILURES && !g->latched) {
        latch(g, ev, now_ms);
    }
}

static void succeed_run(write_guard_matter_t *g)
{
    g->failures = 0;
}

/* ------------------------------------------------------------ transactions */

static void begin_txn(const wgm_run_t *r, const wg_env_t *env, ps_kind_t kind, ps_txn_t *txn)
{
    memset(txn, 0, sizeof(*txn));
    txn->req.addr = r->addr;
    txn->req.reg = r->reg;
    txn->req.qty = 1;
    txn->req.kind = kind;
    txn->t_start_ms = env->ps.clock(env->ps.clock_ctx);
}

static void read_register(const wgm_run_t *r, poll_sched_t *s, reg_model_t *m, const wg_env_t *env, ps_kind_t kind,
                          ps_txn_t *txn)
{
    begin_txn(r, env, kind, txn);
    txn->res = env->ps.link(env->ps.link_ctx, txn->req.addr, txn->req.reg, 1, txn->val, &txn->exc_code);
    txn->t_end_ms = env->ps.clock(env->ps.clock_ctx);
    poll_sched_complete(s, txn);
    if (txn->res == PS_RES_OK) {   /* bus is truth; failures leave the model alone */
        reg_model_set_ok(m, txn->req.reg, txn->val[0], txn->t_end_ms);
    }
}

/* D15: the season shown by STAT while 233 = 0; true only when STAT says exactly the requested mode. */
static bool stat_shows_mode(const reg_model_t *m, int64_t now_ms, uint16_t mode)
{
    uint16_t stat;
    if (!fresh_ok(m, REG_STAT, now_ms, &stat)) {
        return false;
    }
    uint16_t wanted_bit = mode == WGM_MODE_HEAT ? STAT_BIT_HEAT : STAT_BIT_COOL;
    return (stat & (STAT_BIT_HEAT | STAT_BIT_COOL)) == wanted_bit;
}

/* V6: under 233 = 0 a request equal to the derived mode needs no write; 233 = 0 is never written.
 * PR3: Low while the fan is in night is skipped. */
static uint16_t planned_value(const wgm_run_t *r, const reg_model_t *m, uint16_t pre, int64_t now_ms)
{
    if (r->target == WGM_T_FAN && r->value == WGM_FAN_LOW && (pre & DR_PRG_MODE_MASK) == WG_FAN_NIGHT) {
        return pre;
    }
    if (r->reg == REG_SEASON && pre == SEASON_AUTO && stat_shows_mode(m, now_ms, r->value)) {
        return pre;
    }
    return (uint16_t)((pre & ~r->mask) | (r->want & r->mask));
}

static void do_pre(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env, ps_txn_t *txn,
                   wgm_events_t *ev)
{
    wgm_run_t *r = &g->run;
    read_register(r, s, m, env, PS_KIND_PRE, txn);
    int64_t t = txn->t_end_ms;
    if (txn->res != PS_RES_OK) {   /* nothing was sent: not a counted failure (V4) */
        wgm_event_t *e = push_event(ev, WGM_EV_ABORTED, t);
        e->reg = r->reg;
        e->abort = WGM_ABORT_PRE;
        e->res = txn->res;
        end_run(g, WGM_OUT_ABORTED);
        return;
    }
    uint16_t pre = txn->val[0];
    if (r->reg == REG_PRG && mode_undefined(pre)) {
        wgm_reject_info_t why = { .reason = WGM_REJ_UNDEFINED_MODE };
        wgm_event_t *e = push_event(ev, WGM_EV_REJECT, t);
        e->intent.target = r->target;
        e->intent.value = r->value;
        e->reject = why;
        end_run(g, WGM_OUT_REJECTED);
        return;
    }
    if (((pre ^ r->base_field) & r->mask) != 0u) {   /* PR7: local change wins */
        wgm_event_t *e = push_event(ev, WGM_EV_DROP, t);
        e->reg = r->reg;
        e->new_raw = pre & r->mask;
        end_run(g, WGM_OUT_DROPPED);
        return;
    }
    r->pre = pre;
    r->new_raw = planned_value(r, m, pre, t);
    if (r->new_raw == pre) {
        wgm_event_t *e = push_event(ev, WGM_EV_SKIP, t);
        e->reg = r->reg;
        e->old_raw = pre;
        op_finished(g, WGM_OUT_SKIP);
        return;
    }
    r->phase = WGM_PH_WRITE;
}

static void do_write(write_guard_matter_t *g, poll_sched_t *s, const wg_env_t *env, ps_txn_t *txn)
{
    wgm_run_t *r = &g->run;
    begin_txn(r, env, PS_KIND_WRITE, txn);
    count_frame(g, txn->t_start_ms);   /* a frame counts when it is sent, whatever the result */
    g->have_write = true;
    g->last_write_ms = txn->t_start_ms;
    r->write_ms = txn->t_start_ms;
    txn->val[0] = r->new_raw;
    txn->res = env->write(env->write_ctx, txn->req.addr, txn->req.reg, r->new_raw, &txn->exc_code);
    txn->t_end_ms = env->ps.clock(env->ps.clock_ctx);
    poll_sched_complete(s, txn);
    r->write_failed = txn->res != PS_RES_OK;
    r->write_exc = txn->res == PS_RES_EXCEPTION;
    r->write_res = txn->res;
    r->exc = txn->exc_code;
    r->phase = WGM_PH_VERIFY;
}

static bool at_target(const wgm_run_t *r, uint16_t raw)
{
    return ((raw ^ r->new_raw) & r->mask) == 0u;
}

static void enter_settle(wgm_run_t *r, wgm_events_t *ev, const ps_txn_t *verify)
{
    wgm_event_t *e = push_event(ev, WGM_EV_SETTLE, verify->t_end_ms);
    e->reg = r->reg;
    if (r->write_failed) {
        e->settle = WGM_SETTLE_WRITE;
        e->res = r->write_res;
    } else if (verify->res != PS_RES_OK) {
        e->settle = WGM_SETTLE_VERIFY;
        e->res = verify->res;
    } else {
        e->settle = WGM_SETTLE_MISMATCH;
        e->new_raw = verify->val[0];
    }
    r->phase = WGM_PH_SETTLE;
    r->settle_reads = 0;
}

/* V1: the immediate VERIFY, one FC03, no retry; a doubtful result goes to the settle reads. */
static void do_verify(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env, ps_txn_t *txn,
                      wgm_events_t *ev)
{
    wgm_run_t *r = &g->run;
    read_register(r, s, m, env, PS_KIND_VERIFY, txn);
    int64_t t = txn->t_end_ms;
    if (r->write_exc) {   /* V5: a valid exception frame means the slave refused */
        fail_run(g, ev, t, WGM_FAIL_WRITE_EXC, 0);
        return;
    }
    if (!r->write_failed && txn->res == PS_RES_OK && at_target(r, txn->val[0])) {
        wgm_event_t *e = push_event(ev, WGM_EV_DONE, t);
        e->reg = r->reg;
        e->old_raw = r->pre;
        e->new_raw = txn->val[0];
        e->hour = g->hour_count;
        e->day = g->day_count;
        succeed_run(g);
        op_finished(g, WGM_OUT_DONE);
        return;
    }
    enter_settle(r, ev, txn);
}

static int64_t settle_read_ms(const wgm_run_t *r)
{
    return r->write_ms + WGM_SETTLE_MS + (int64_t)r->settle_reads * WGM_SETTLE_STEP_MS;
}

/* The first OK settle read decides; no OK read in WGM_SETTLE_READS tries is "unverified". FC06 is never resent. */
static void do_settle_read(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env,
                           ps_txn_t *txn, wgm_events_t *ev)
{
    wgm_run_t *r = &g->run;
    read_register(r, s, m, env, PS_KIND_VERIFY, txn);
    int64_t t = txn->t_end_ms;
    uint16_t raw = txn->val[0];
    if (txn->res != PS_RES_OK) {
        if (++r->settle_reads >= WGM_SETTLE_READS) {
            fail_run(g, ev, t, WGM_FAIL_UNVERIFIED, 0);
        }
        return;
    }
    if (at_target(r, raw)) {
        wgm_event_t *e = push_event(ev, WGM_EV_LANDED, t);
        e->reg = r->reg;
        e->new_raw = raw;
        e->after_ms = t - r->write_ms;
        succeed_run(g);
        op_finished(g, WGM_OUT_LANDED);
    } else if (((raw ^ r->pre) & r->mask) == 0u) {
        fail_run(g, ev, t, WGM_FAIL_NOT_LANDED, raw);
    } else {   /* D5: a local change won */
        wgm_event_t *e = push_event(ev, WGM_EV_SUPERSEDED, t);
        e->reg = r->reg;
        e->new_raw = raw;
        end_run(g, WGM_OUT_SUPERSEDED);
    }
}

/* ------------------------------------------------------------ TX permission (MW7, MW8) */

static bool before_write_sent(const wgm_run_t *r)
{
    return r->phase == WGM_PH_PRE || r->phase == WGM_PH_WRITE;
}

/* The bus or the slave address of the run is gone: an op before its WRITE aborts, one after it can
 * no longer be verified. */
static void end_run_on_bus_loss(write_guard_matter_t *g, wgm_events_t *ev, int64_t now_ms, wgm_abort_t why)
{
    wgm_run_t *r = &g->run;
    if (r->phase == WGM_PH_IDLE) {
        return;
    }
    if (!before_write_sent(r)) {
        fail_run(g, ev, now_ms, WGM_FAIL_UNVERIFIED, 0);
        return;
    }
    wgm_event_t *e = push_event(ev, WGM_EV_ABORTED, now_ms);
    e->reg = r->reg;
    e->abort = why;
    end_run(g, WGM_OUT_ABORTED);
}

void write_guard_matter_bus_event(write_guard_matter_t *g, wgm_bus_event_t e, int64_t now_ms, wgm_events_t *ev)
{
    ev->n = 0;
    reject_all_slots(g, ev, now_ms, WGM_REJ_HEALTH);
    end_run_on_bus_loss(g, ev, now_ms, e == WGM_BUS_ADDR ? WGM_ABORT_ADDR : WGM_ABORT_HEALTH);
}

/* MW7 must hold even when the hook was not called: derive the same facts from the scheduler. */
static void enforce_bus_rules(write_guard_matter_t *g, const poll_sched_t *s, wgm_events_t *ev, int64_t now_ms)
{
    ps_health_t health = poll_sched_health(s);
    bool bus_gone = health == PS_STOPPED || health == PS_LATCHED;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        wgm_slot_t *slot = &g->slot[t];
        if (slot->used && (bus_gone || slot->addr != poll_sched_addr(s))) {
            wgm_reject_info_t why = { .reason = WGM_REJ_HEALTH };
            reject_slot(g, ev, now_ms, (wgm_target_t)t, &why);
        }
    }
    wgm_run_t *r = &g->run;
    if (r->phase == WGM_PH_IDLE) {
        return;
    }
    if (r->addr != poll_sched_addr(s)) {
        end_run_on_bus_loss(g, ev, now_ms, WGM_ABORT_ADDR);
    } else if (bus_gone || (before_write_sent(r) && health != PS_ONLINE)) {
        end_run_on_bus_loss(g, ev, now_ms, WGM_ABORT_HEALTH);
    }
}

bool write_guard_matter_may_transmit(const write_guard_matter_t *g, const poll_sched_t *s, int64_t now_ms)
{
    if (g->latched || poll_sched_health(s) != PS_ONLINE || g->run.phase == WGM_PH_VERIFY ||
        g->run.phase == WGM_PH_SETTLE) {
        return false;
    }
    return !g->have_write || now_ms >= g->last_write_ms + WGM_FC06_SPACING_MS;
}

/* ------------------------------------------------------------ scheduling */

static int64_t earlier(int64_t a, int64_t b)
{
    return a < b ? a : b;
}

static int64_t spacing_end_ms(const write_guard_matter_t *g)
{
    return g->have_write ? g->last_write_ms + WGM_FC06_SPACING_MS : INT64_MIN;
}

/* Oldest filled slot not in `skip` whose debounce has passed, -1 if none. */
static int oldest_due_slot(const write_guard_matter_t *g, int64_t now_ms, unsigned skip)
{
    int best = -1;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        const wgm_slot_t *slot = &g->slot[t];
        if (!slot->used || (skip & (1u << t)) != 0u || now_ms < slot->debounce_end_ms) {
            continue;
        }
        if (best < 0 || slot->fill_order < g->slot[best].fill_order) {
            best = t;
        }
    }
    return best;
}

/* Start the oldest due slot once MW5/MW7 allow it. A slot whose registers are stale waits (it expires). */
static void start_next(write_guard_matter_t *g, const poll_sched_t *s, const reg_model_t *m, wgm_events_t *ev,
                       int64_t now_ms)
{
    if (!write_guard_matter_may_transmit(g, s, now_ms)) {
        return;
    }
    unsigned waiting = 0;
    for (int t = oldest_due_slot(g, now_ms, waiting); t >= 0; t = oldest_due_slot(g, now_ms, waiting)) {
        wgm_slot_t *slot = &g->slot[t];
        wgm_intent_t in = { .target = (wgm_target_t)t, .value = slot->value };
        wgm_status_t st = status_now(g, now_ms);
        wgm_reject_info_t why;
        if (write_guard_matter_check(&st, poll_sched_health(s), m, &in, now_ms, &why)) {
            begin_run(g, slot, (wgm_target_t)t);
            slot->used = false;
            return;
        }
        if (why.reason == WGM_REJ_STALE) {
            waiting |= 1u << t;
            continue;
        }
        reject_slot(g, ev, now_ms, (wgm_target_t)t, &why);
    }
}

/* Earliest start of the next op of the running intent. */
static int64_t run_due_ms(const write_guard_matter_t *g)
{
    switch (g->run.phase) {
    case WGM_PH_PRE:    return spacing_end_ms(g);
    case WGM_PH_SETTLE: return settle_read_ms(&g->run);
    default:            return INT64_MIN;
    }
}

/* Next moment the idle policy needs a step: a debounce end, the spacing end, or an intent expiry. */
static int64_t slot_wake_ms(const write_guard_matter_t *g, int64_t now_ms)
{
    int64_t wake = INT64_MAX;
    for (int t = 0; t < WGM_T_COUNT; t++) {
        const wgm_slot_t *slot = &g->slot[t];
        if (!slot->used) {
            continue;
        }
        wake = earlier(wake, slot->first_ms + WGM_INTENT_EXPIRY_MS);
        if (slot->debounce_end_ms > now_ms) {
            wake = earlier(wake, slot->debounce_end_ms);
        } else if (g->run.phase == WGM_PH_IDLE && spacing_end_ms(g) > now_ms) {
            wake = earlier(wake, spacing_end_ms(g));
        }
    }
    return wake;
}

static void run_op(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env, ps_txn_t *txn,
                   wgm_events_t *ev)
{
    switch (g->run.phase) {
    case WGM_PH_PRE:    do_pre(g, s, m, env, txn, ev); break;
    case WGM_PH_WRITE:  do_write(g, s, env, txn); break;
    case WGM_PH_VERIFY: do_verify(g, s, m, env, txn, ev); break;
    case WGM_PH_SETTLE: do_settle_read(g, s, m, env, txn, ev); break;
    case WGM_PH_IDLE:   break;
    }
}

bool write_guard_matter_step(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env,
                             ps_txn_t *txn, wgm_events_t *ev, int64_t *wait_until_ms)
{
    ev->n = 0;
    int64_t now_ms = env->ps.clock(env->ps.clock_ctx);
    expire_slots(g, ev, now_ms);
    enforce_bus_rules(g, s, ev, now_ms);
    drop_local_pending(g, m, ev, now_ms);
    if (g->run.phase == WGM_PH_IDLE) {
        start_next(g, s, m, ev, now_ms);
    }
    int64_t own_wake = slot_wake_ms(g, now_ms);
    if (g->run.phase != WGM_PH_IDLE) {
        int64_t due_ms = run_due_ms(g);
        int64_t ready_ms = poll_sched_ready_ms(s);   /* the 100 ms gap applies to our transactions too */
        if (now_ms >= due_ms && now_ms >= ready_ms) {
            run_op(g, s, m, env, txn, ev);
            return true;
        }
        if (now_ms >= due_ms) {   /* due, only the bus gap is missing: no poll may take the slot */
            *wait_until_ms = earlier(ready_ms, own_wake);
            return false;
        }
        own_wake = earlier(own_wake, due_ms);
    }
    if (poll_step(s, m, &env->ps, txn, wait_until_ms)) {
        return true;
    }
    *wait_until_ms = earlier(*wait_until_ms, own_wake);
    return false;
}
