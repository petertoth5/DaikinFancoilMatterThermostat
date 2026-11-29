/* test_e2e_matter_write.c - end-to-end host tests of the Matter write policy (task 021a).
 * write_guard_matter_step -> poll_sched -> reg_model against the scripted fake slave (FC03 and FC06).
 * Simulated time only. The fake enforces the 100 ms bus gap and the FC06 register/address whitelist.
 * At the end of every scenario (rig_finish) two further rules are checked here: FC06 frames start at
 * least 15000 ms apart, and every FC06 follows its own PRE, so there is at most one FC06 per op.
 * The bursts are those of the site logs (D.8, E.5, D.9x; wiki firmware-architecture s7).
 */

#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "daikin_regs.h"
#include "bus_mwrite_gate.h"
#include "fake_slave.h"
#include "poll_sched.h"
#include "reg_model.h"
#include "write_guard_matter.h"

/* The check table leaves trailing fields at their zero default on purpose. */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

/* ------------------------------------------------------------ constants */

/* 001 Kconfig defaults, as in test_e2e_poll.c. */
#define SLAVE_ADDR        1
#define OTHER_ADDR        2
#define GAP_MS            100
#define FAST_MS           5000
#define SLOW_MS           60000
#define RETRIES           1
#define OFFLINE_AFTER     5
#define PROBE_MS          30000
#define RESP_TIMEOUT_MS   500
#define STALE_FAST_MS     (3 * FAST_MS)
#define STALE_SLOW_MS     (3 * SLOW_MS)

#define SECOND_MS         1000
#define HOUR_MS           3600000
#define DAY_MS            86400000
#define READY_MS          (10 * SECOND_MS)
#define STEP_LIMIT        200000
/* The rule under test, written out here so that a changed policy constant cannot hide a violation. */
#define MIN_FC06_SPACING_MS 15000
#define MIN_SETTLE_AFTER_MS 15000

/* Registers (register-map). */
#define REG_PRG    201
#define REG_SP     231
#define REG_SEASON 233
#define REG_STAT   104
#define REG_SPL    202
#define REG_SPH    203
#define REG_SPL_W  245
#define REG_SPH_W  246
#define REG_WEB    247

/* Initial panel state. 201 carries bits the node must never touch: 0x0010 LOCK, 0x0040 (bit 6), 0x0100 (bit 8). */
#define INIT_PRG      0x0150
#define INIT_SP       210
#define INIT_SEASON   3
#define INIT_SPL      160
#define INIT_SPH      280
#define INIT_SPL_W    200
#define INIT_SPH_W    240
#define PRG_STANDBY   0x0080
#define PRG_FAN_MASK  0x0007
#define PRG_FAN_LOW   0x0001
#define PRG_FAN_NIGHT 0x0002
#define PRG_FAN_HIGH  0x0003
#define PRG_UNDEFINED 0x0004
#define STAT_COOL     0x0001
#define STAT_HEAT     0x0002
#define WEB_FLAG(n)   (1u << (n))

#define LINES_MAX 400
#define LINE_LEN  96

static const ps_config_t k_cfg = {
    .addr = SLAVE_ADDR, .gap_ms = GAP_MS, .fast_ms = FAST_MS, .slow_ms = SLOW_MS,
    .offline_probe_ms = PROBE_MS, .retries = RETRIES, .offline_after = OFFLINE_AFTER,
};

/* ------------------------------------------------------------ rig */

typedef struct {
    fake_slave_t fake;
    int64_t clock_ms;
    poll_sched_t sched;
    reg_model_t model;
    wg_env_t env;
    write_guard_matter_t g;
    wgm_events_t ev;
    char lines[LINES_MAX][LINE_LEN];   /* every W/A line printed since rig_init */
    size_t n_lines;
    bool saw_not_online;               /* health left ONLINE at some step */
} mrig_t;

static mrig_t g_rig;   /* static: the fake carries large journal and replay tables */

static void capture(mrig_t *r)
{
    for (size_t i = 0; i < r->ev.n; i++) {
        TEST_ASSERT_LESS_THAN_size_t(LINES_MAX, r->n_lines);
        char *line = r->lines[r->n_lines++];
        TEST_ASSERT_GREATER_THAN_size_t_MESSAGE(0, write_guard_matter_format_event(line, LINE_LEN, &r->ev.e[i]),
                                                "event does not format");
    }
    r->ev.n = 0;
}

static void print_lines(const mrig_t *r)
{
    for (size_t i = 0; i < r->n_lines; i++) {
        printf("    %s\n", r->lines[i]);
    }
}

/* Lines are "<A|W> <t> <rest>"; compare kind and rest, ignoring the time. */
static const char *line_rest(const char *line, char kind)
{
    if (line[0] != kind || line[1] != ' ') {
        return NULL;
    }
    const char *p = strchr(line + 2, ' ');
    return p == NULL ? NULL : p + 1;
}

static size_t count_lines(const mrig_t *r, char kind, const char *rest)
{
    size_t c = 0;
    for (size_t i = 0; i < r->n_lines; i++) {
        const char *p = line_rest(r->lines[i], kind);
        c += p != NULL && strcmp(p, rest) == 0;
    }
    return c;
}

/* Lines whose rest starts with prefix. */
static size_t count_prefix(const mrig_t *r, char kind, const char *prefix)
{
    size_t c = 0;
    for (size_t i = 0; i < r->n_lines; i++) {
        const char *p = line_rest(r->lines[i], kind);
        c += p != NULL && strncmp(p, prefix, strlen(prefix)) == 0;
    }
    return c;
}

static void expect_line(const mrig_t *r, char kind, const char *rest)
{
    if (count_lines(r, kind, rest) == 0) {
        printf("missing line: %c <t> %s\n", kind, rest);
        print_lines(r);
        TEST_FAIL_MESSAGE("expected W/A line not printed");
    }
}

static void expect_prefix(const mrig_t *r, char kind, const char *prefix)
{
    if (count_prefix(r, kind, prefix) == 0) {
        printf("missing line prefix: %c <t> %s\n", kind, prefix);
        print_lines(r);
        TEST_FAIL_MESSAGE("expected W/A line not printed");
    }
}

static void expect_no_prefix(const mrig_t *r, char kind, const char *prefix)
{
    if (count_prefix(r, kind, prefix) != 0) {
        printf("unexpected line prefix: %c <t> %s\n", kind, prefix);
        print_lines(r);
        TEST_FAIL_MESSAGE("unexpected W/A line printed");
    }
}

/* The number after "<prefix>" of the first matching line, e.g. "LANDED 201 0153 after ". */
static long long number_after(const mrig_t *r, const char *prefix)
{
    for (size_t i = 0; i < r->n_lines; i++) {
        const char *p = line_rest(r->lines[i], 'W');
        if (p != NULL && strncmp(p, prefix, strlen(prefix)) == 0) {
            return atoll(p + strlen(prefix));
        }
    }
    print_lines(r);
    TEST_FAIL_MESSAGE("line with a number not printed");
    return -1;
}

static void set_reg(mrig_t *r, uint16_t reg, uint16_t raw)
{
    fake_set_reg(&r->fake, reg, raw, FAKE_DEFAULT_LATENCY_MS);
    reg_model_set_ok(&r->model, reg, raw, r->clock_ms);
}

static void populate(mrig_t *r)
{
    static const uint16_t zero_regs[] = { 0, 1, 8, 9, 105 };
    for (size_t i = 0; i < sizeof(zero_regs) / sizeof(zero_regs[0]); i++) {
        fake_set_reg(&r->fake, zero_regs[i], 0, FAKE_DEFAULT_LATENCY_MS);
    }
    fake_set_reg(&r->fake, REG_STAT, 0, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_PRG, INIT_PRG, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SP, INIT_SP, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SEASON, INIT_SEASON, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SPL, INIT_SPL, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SPH, INIT_SPH, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SPL_W, INIT_SPL_W, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_SPH_W, INIT_SPH_W, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, REG_WEB, 0, FAKE_DEFAULT_LATENCY_MS);
}

static void rig_init(mrig_t *r)
{
    memset(&r->ev, 0, sizeof(r->ev));
    r->n_lines = 0;
    r->clock_ms = 0;
    r->saw_not_online = false;
    fake_init(&r->fake, SLAVE_ADDR, &r->clock_ms, RESP_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_INT(0, poll_sched_init(&r->sched, &k_cfg));
    reg_model_init(&r->model, STALE_FAST_MS, STALE_SLOW_MS);
    write_guard_matter_init(&r->g);
    r->env = (wg_env_t){
        .ps = { .link = fake_link, .link_ctx = &r->fake, .clock = fake_clock, .clock_ctx = &r->fake },
        .write = fake_write, .write_ctx = &r->fake,
    };
    populate(r);
}

/* One write_guard_matter_step; the fake journal learns the kind of the read it just served. */
static bool mstep(mrig_t *r, ps_txn_t *txn, int64_t *wait_ms)
{
    bool did = write_guard_matter_step(&r->g, &r->sched, &r->model, &r->env, txn, &r->ev, wait_ms);
    capture(r);
    if (did) {
        fake_tag_last(&r->fake, txn->req.kind);
    }
    r->saw_not_online |= poll_sched_health(&r->sched) == PS_DEGRADED || poll_sched_health(&r->sched) == PS_OFFLINE;
    return did;
}

/* Idle time passes: jump to the wake-up time (capped), never backwards. */
static void advance(mrig_t *r, int64_t wake_ms, int64_t cap_ms)
{
    int64_t target = wake_ms < cap_ms ? wake_ms : cap_ms;
    TEST_ASSERT_GREATER_THAN_INT64_MESSAGE(r->clock_ms, target, "scheduler made no progress");
    r->clock_ms = target;
}

static void run_until(mrig_t *r, int64_t end_ms)
{
    for (int i = 0; r->clock_ms < end_ms; i++) {
        TEST_ASSERT_LESS_THAN_INT(STEP_LIMIT, i);
        ps_txn_t txn;
        int64_t wait_ms;
        if (!mstep(r, &txn, &wait_ms)) {
            advance(r, wait_ms, end_ms);
        }
    }
}

static void run_for(mrig_t *r, int64_t ms)
{
    run_until(r, r->clock_ms + ms);
}

static bool policy_busy(const mrig_t *r)
{
    wgm_status_t st;
    write_guard_matter_get_status(&r->g, r->clock_ms, &st);
    return r->g.run.phase != WGM_PH_IDLE || st.target[WGM_T_SP].pending || st.target[WGM_T_MODE].pending ||
           st.target[WGM_T_FAN].pending;
}

/* Until every intent has ended (run idle, no pending slot). */
static void run_until_quiet(mrig_t *r)
{
    for (int i = 0; policy_busy(r); i++) {
        TEST_ASSERT_LESS_THAN_INT(STEP_LIMIT, i);
        ps_txn_t txn;
        int64_t wait_ms;
        if (!mstep(r, &txn, &wait_ms)) {
            advance(r, wait_ms, INT64_MAX);
        }
    }
}

/* Step until a transaction of the given kind has just completed. */
static void run_until_txn(mrig_t *r, ps_kind_t kind)
{
    for (int i = 0; i < STEP_LIMIT; i++) {
        ps_txn_t txn;
        int64_t wait_ms;
        if (mstep(r, &txn, &wait_ms)) {
            if (txn.req.kind == kind) {
                return;
            }
        } else {
            advance(r, wait_ms, INT64_MAX);
        }
    }
    TEST_FAIL_MESSAGE("transaction kind never happened");
}

static void rig_ready(mrig_t *r)
{
    rig_init(r);
    poll_sched_start(&r->sched, r->clock_ms);
    run_for(r, READY_MS);
}

static bool intent(mrig_t *r, wgm_target_t target, uint16_t value)
{
    wgm_intent_t in = { .target = target, .value = value };
    bool ok = write_guard_matter_intent(&r->g, &r->sched, &r->model, &in, r->clock_ms, &r->ev);
    capture(r);
    return ok;
}

static void intent_ok(mrig_t *r, wgm_target_t target, uint16_t value)
{
    if (!intent(r, target, value)) {
        print_lines(r);
        TEST_FAIL_MESSAGE("intent rejected");
    }
}

static wgm_status_t status(const mrig_t *r)
{
    wgm_status_t st;
    write_guard_matter_get_status(&r->g, r->clock_ms, &st);
    return st;
}

/* ------------------------------------------------------------ journal views */

/* "P201 W201 V201 ..." of the write-sequence transactions in the fake journal, polls left out. */
static void sequence_of(const mrig_t *r, char *out, size_t n)
{
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    size_t len = 0;
    out[0] = '\0';
    for (size_t i = 0; i < count; i++) {
        char tag = 0;
        switch (j[i].req.kind) {
        case PS_KIND_PRE:    tag = 'P'; break;
        case PS_KIND_WRITE:  tag = 'W'; break;
        case PS_KIND_VERIFY: tag = 'V'; break;
        default: break;
        }
        if (tag == 0) {
            continue;
        }
        TEST_ASSERT_LESS_THAN_size_t(n, len + 6);
        len += (size_t)snprintf(out + len, n - len, "%s%c%u", len ? " " : "", tag, (unsigned)j[i].req.reg);
    }
}

static void expect_sequence(const mrig_t *r, const char *expected)
{
    char seq[512];
    sequence_of(r, seq, sizeof(seq));
    TEST_ASSERT_EQUAL_STRING(expected, seq);
}

/* t_start of the n-th (0-based) FC06 in the journal. */
static int64_t write_start(const mrig_t *r, size_t n)
{
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    for (size_t i = 0; i < count; i++) {
        if (j[i].req.kind == PS_KIND_WRITE && n-- == 0) {
            return j[i].t_start_ms;
        }
    }
    TEST_FAIL_MESSAGE("no such FC06");
    return -1;
}

static uint16_t write_value(const mrig_t *r, size_t n)
{
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    for (size_t i = 0; i < count; i++) {
        if (j[i].req.kind == PS_KIND_WRITE && n-- == 0) {
            return j[i].val[0];
        }
    }
    TEST_FAIL_MESSAGE("no such FC06");
    return 0;
}

static size_t count_txns_since(const mrig_t *r, int64_t since_ms)
{
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    size_t c = 0;
    for (size_t i = 0; i < count; i++) {
        bool seq_kind = j[i].req.kind == PS_KIND_PRE || j[i].req.kind == PS_KIND_WRITE || j[i].req.kind == PS_KIND_VERIFY;
        c += seq_kind && j[i].t_start_ms > since_ms;
    }
    return c;
}

static uint16_t fake_raw(const mrig_t *r, uint16_t reg)
{
    return r->fake.regs[reg].raw;
}

static uint16_t model_raw(const mrig_t *r, uint16_t reg)
{
    rm_entry_t e;
    TEST_ASSERT_TRUE(reg_model_get(&r->model, reg, &e));
    return e.raw;
}

/* End-of-scenario rules: FC06 >= 15000 ms apart, and each FC06 right after the PRE of its own op
 * (a resend would follow a VERIFY, not a PRE). */
static void rig_finish(const mrig_t *r)
{
    fake_check_write_spacing_at_least(&r->fake, MIN_FC06_SPACING_MS);
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    const ps_txn_t *previous = NULL;
    for (size_t i = 0; i < count; i++) {
        bool seq_kind = j[i].req.kind == PS_KIND_PRE || j[i].req.kind == PS_KIND_WRITE || j[i].req.kind == PS_KIND_VERIFY;
        if (!seq_kind) {
            continue;
        }
        if (j[i].req.kind == PS_KIND_WRITE) {
            TEST_ASSERT_NOT_NULL_MESSAGE(previous, "FC06 without a PRE");
            TEST_ASSERT_EQUAL_INT_MESSAGE(PS_KIND_PRE, previous->req.kind, "FC06 resend: not preceded by its PRE");
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(previous->req.reg, j[i].req.reg, "FC06 after a PRE of another register");
        }
        previous = &j[i];
    }
}

/* ------------------------------------------------------------ (a) inertness */

TEST_CASE("e2e matter a: without intents 10 min of polling give no FC06 and no PRE/WRITE/VERIFY", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    run_for(r, 10 * 60 * SECOND_MS);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    expect_sequence(r, "");
    ps_stats_t st;
    poll_sched_get_stats(&r->sched, &st);
    TEST_ASSERT_EQUAL_UINT32(0, st.pre + st.write + st.verify);
    TEST_ASSERT_TRUE(st.txns > 100);   /* polling went on the whole time */
    TEST_ASSERT_EQUAL_size_t(0, r->n_lines);
    rig_finish(r);
}

/* ------------------------------------------------------------ (b) check, table driven */

typedef struct {
    const char *name;
    struct { uint16_t reg, raw; bool stale; } set[4];   /* register changes before the check; reg 0 ends the list */
    wgm_status_t st;
    ps_health_t health;
    wgm_intent_t in;
    bool accepted;
    wgm_reject_t reason;
    uint16_t detail, lo, hi;
} check_row_t;

#define SP_IN(v)   { WGM_T_SP, (v) }
#define MODE_IN(v) { WGM_T_MODE, (v) }
#define FAN_IN(v)  { WGM_T_FAN, (v) }
#define ONLINE_ST  { .failures = 0 }
#define ACCEPT     true, 0, 0, 0, 0
#define REJECT(why, d, l, h) false, (why), (d), (l), (h)

static const check_row_t k_check_rows[] = {
    { "sp ok",               {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(215), ACCEPT },
    { "sp equal to current", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(INIT_SP), ACCEPT },
    { "mode ok",             {{0}}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_COOL), ACCEPT },
    { "fan ok",              {{0}}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_HIGH), ACCEPT },
    { "invalid sp step",     {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(213), REJECT(WGM_REJ_INVALID, 0, 0, 0) },
    { "invalid mode",        {{0}}, ONLINE_ST, PS_ONLINE, MODE_IN(3), REJECT(WGM_REJ_INVALID, 0, 0, 0) },
    { "invalid fan",         {{0}}, ONLINE_ST, PS_ONLINE, FAN_IN(3), REJECT(WGM_REJ_INVALID, 0, 0, 0) },
    { "health stopped",      {{0}}, ONLINE_ST, PS_STOPPED, SP_IN(215), REJECT(WGM_REJ_HEALTH, 0, 0, 0) },
    { "health degraded",     {{0}}, ONLINE_ST, PS_DEGRADED, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_HEALTH, 0, 0, 0) },
    { "health offline",      {{0}}, ONLINE_ST, PS_OFFLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_HEALTH, 0, 0, 0) },
    { "health latched",      {{0}}, ONLINE_ST, PS_LATCHED, SP_IN(215), REJECT(WGM_REJ_HEALTH, 0, 0, 0) },
    { "policy latched",      {{0}}, { .latched = true }, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_LATCHED, 0, 0, 0) },
    { "web flag 1",  {{ REG_WEB, WEB_FLAG(1) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_WEB_FLAG, 1, 0, 0) },
    { "web flag 2",  {{ REG_WEB, WEB_FLAG(2) }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_WEB_FLAG, 2, 0, 0) },
    { "web flag 3",  {{ REG_WEB, WEB_FLAG(3) }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_WEB_FLAG, 3, 0, 0) },
    { "web flag 6",  {{ REG_WEB, WEB_FLAG(6) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_WEB_FLAG, 6, 0, 0) },
    { "web flag 7",  {{ REG_WEB, WEB_FLAG(7) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_WEB_FLAG, 7, 0, 0) },
    { "web flag 8",  {{ REG_WEB, WEB_FLAG(8) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_WEB_FLAG, 8, 0, 0) },
    { "web flag 0 allowed", {{ REG_WEB, WEB_FLAG(0) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), ACCEPT },
    { "web flag 4 allowed inside", {{ REG_WEB, WEB_FLAG(4) }}, ONLINE_ST, PS_ONLINE, SP_IN(215), ACCEPT },
    { "web flag 4 refuses 5.0", {{ REG_SPL, 50 }, { REG_SPH, 350 }, { REG_WEB, WEB_FLAG(4) }}, ONLINE_ST, PS_ONLINE,
      SP_IN(50), REJECT(WGM_REJ_LIMIT, 0, 51, 350) },
    { "web flag 4 accepts 5.5", {{ REG_SPL, 50 }, { REG_SPH, 350 }, { REG_WEB, WEB_FLAG(4) }}, ONLINE_ST, PS_ONLINE,
      SP_IN(55), ACCEPT },
    { "no flag 4 accepts 5.0", {{ REG_SPL, 50 }, { REG_SPH, 350 }}, ONLINE_ST, PS_ONLINE, SP_IN(50), ACCEPT },
    { "stale web flag set still blocks", {{ REG_WEB, WEB_FLAG(2), true }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW),
      REJECT(WGM_REJ_WEB_FLAG, 2, 0, 0) },
    { "sp stale 231", {{ REG_SP, INIT_SP, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_STALE, REG_SP, 0, 0) },
    { "sp stale 202", {{ REG_SPL, INIT_SPL, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_STALE, REG_SPL, 0, 0) },
    { "sp stale 203", {{ REG_SPH, INIT_SPH, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_STALE, REG_SPH, 0, 0) },
    { "sp stale 247", {{ REG_WEB, 0, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_STALE, REG_WEB, 0, 0) },
    { "mode stale 247", {{ REG_WEB, 0, true }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_STALE, REG_WEB, 0, 0) },
    { "fan stale 247", {{ REG_WEB, 0, true }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_STALE, REG_WEB, 0, 0) },
    { "sp stale 245 ignored without bit 5", {{ REG_SPL_W, INIT_SPL_W, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), ACCEPT },
    { "sp stale 246 ignored without bit 5", {{ REG_SPH_W, INIT_SPH_W, true }}, ONLINE_ST, PS_ONLINE, SP_IN(215), ACCEPT },
    { "sp stale 245 with bit 5", {{ REG_WEB, WEB_FLAG(5) }, { REG_SPL_W, INIT_SPL_W, true }}, ONLINE_ST, PS_ONLINE,
      SP_IN(215), REJECT(WGM_REJ_STALE, REG_SPL_W, 0, 0) },
    { "sp stale 246 with bit 5", {{ REG_WEB, WEB_FLAG(5) }, { REG_SPH_W, INIT_SPH_W, true }}, ONLINE_ST, PS_ONLINE,
      SP_IN(215), REJECT(WGM_REJ_STALE, REG_SPH_W, 0, 0) },
    { "mode stale 201", {{ REG_PRG, INIT_PRG, true }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_STALE, REG_PRG, 0, 0) },
    { "mode stale 233", {{ REG_SEASON, INIT_SEASON, true }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_STALE, REG_SEASON, 0, 0) },
    { "mode stale 104 under 233 = 0", {{ REG_SEASON, 0 }, { REG_STAT, STAT_HEAT, true }}, ONLINE_ST, PS_ONLINE,
      MODE_IN(WGM_MODE_HEAT), REJECT(WGM_REJ_STALE, REG_STAT, 0, 0) },
    { "mode stale 104 ignored under 233 = 3", {{ REG_STAT, STAT_HEAT, true }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_HEAT), ACCEPT },
    { "fan stale 201", {{ REG_PRG, INIT_PRG, true }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_STALE, REG_PRG, 0, 0) },
    { "sp below 202", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(155), REJECT(WGM_REJ_LIMIT, 0, INIT_SPL, INIT_SPH) },
    { "sp above 203", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(285), REJECT(WGM_REJ_LIMIT, 0, INIT_SPL, INIT_SPH) },
    { "sp at 202 and 203", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(INIT_SPL), ACCEPT },
    { "sp at 203", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(INIT_SPH), ACCEPT },
    { "sp below 245 with bit 5", {{ REG_WEB, WEB_FLAG(5) }}, ONLINE_ST, PS_ONLINE, SP_IN(195), REJECT(WGM_REJ_LIMIT, 0, INIT_SPL_W, INIT_SPH_W) },
    { "sp above 246 with bit 5", {{ REG_WEB, WEB_FLAG(5) }}, ONLINE_ST, PS_ONLINE, SP_IN(245), REJECT(WGM_REJ_LIMIT, 0, INIT_SPL_W, INIT_SPH_W) },
    { "sp inside 245/246 with bit 5", {{ REG_WEB, WEB_FLAG(5) }}, ONLINE_ST, PS_ONLINE, SP_IN(220), ACCEPT },
    { "sp 195 without bit 5 ignores 245", {{0}}, ONLINE_ST, PS_ONLINE, SP_IN(195), ACCEPT },
    { "sp below absolute 5.0", {{ REG_SPL, 50 }, { REG_SPH, 350 }}, ONLINE_ST, PS_ONLINE, SP_IN(45), REJECT(WGM_REJ_LIMIT, 0, 50, 350) },
    { "sp above 203 maximum 35.0", {{ REG_SPL, 50 }, { REG_SPH, 350 }}, ONLINE_ST, PS_ONLINE, SP_IN(355), REJECT(WGM_REJ_LIMIT, 0, 50, 350) },
    { "fan undefined code", {{ REG_PRG, INIT_PRG | PRG_UNDEFINED }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_UNDEFINED_MODE, 0, 0, 0) },
    { "mode off undefined code", {{ REG_PRG, INIT_PRG | PRG_UNDEFINED }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_OFF), REJECT(WGM_REJ_UNDEFINED_MODE, 0, 0, 0) },
    { "mode heat undefined, standby needs a 201 op", {{ REG_PRG, INIT_PRG | PRG_UNDEFINED | PRG_STANDBY }}, ONLINE_ST,
      PS_ONLINE, MODE_IN(WGM_MODE_HEAT), REJECT(WGM_REJ_UNDEFINED_MODE, 0, 0, 0) },
    { "mode heat undefined, no 201 op", {{ REG_PRG, INIT_PRG | PRG_UNDEFINED }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_HEAT), ACCEPT },
    { "fan in standby", {{ REG_PRG, INIT_PRG | PRG_STANDBY }}, ONLINE_ST, PS_ONLINE, FAN_IN(WGM_FAN_LOW), REJECT(WGM_REJ_STANDBY, 0, 0, 0) },
    { "mode in standby ok", {{ REG_PRG, INIT_PRG | PRG_STANDBY }}, ONLINE_ST, PS_ONLINE, MODE_IN(WGM_MODE_HEAT), ACCEPT },
    { "hour cap reached", {{0}}, { .hour_count = WGM_CAP_HOUR }, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_CAP_HOUR, 0, 0, 0) },
    { "hour cap one left", {{0}}, { .hour_count = WGM_CAP_HOUR - 1 }, PS_ONLINE, SP_IN(215), ACCEPT },
    { "day cap reached", {{0}}, { .day_count = WGM_CAP_DAY }, PS_ONLINE, SP_IN(215), REJECT(WGM_REJ_CAP_DAY, 0, 0, 0) },
    { "day cap one left", {{0}}, { .day_count = WGM_CAP_DAY - 1 }, PS_ONLINE, SP_IN(215), ACCEPT },
};

TEST_CASE("e2e matter b: write_guard_matter_check reports every reject reason, table driven", "[e2e_matter]")
{
    static const struct { uint16_t reg, raw; } defaults[] = {
        { REG_PRG, INIT_PRG }, { REG_SP, INIT_SP }, { REG_SEASON, INIT_SEASON }, { REG_STAT, 0 },
        { REG_SPL, INIT_SPL }, { REG_SPH, INIT_SPH }, { REG_SPL_W, INIT_SPL_W }, { REG_SPH_W, INIT_SPH_W }, { REG_WEB, 0 },
    };
    const int64_t now_ms = 1000 * SECOND_MS;
    for (size_t i = 0; i < sizeof(k_check_rows) / sizeof(k_check_rows[0]); i++) {
        const check_row_t *row = &k_check_rows[i];
        reg_model_t m;
        reg_model_init(&m, STALE_FAST_MS, STALE_SLOW_MS);
        for (size_t d = 0; d < sizeof(defaults) / sizeof(defaults[0]); d++) {
            reg_model_set_ok(&m, defaults[d].reg, defaults[d].raw, now_ms);
        }
        for (size_t k = 0; k < sizeof(row->set) / sizeof(row->set[0]) && row->set[k].reg != 0; k++) {
            reg_model_set_ok(&m, row->set[k].reg, row->set[k].raw, row->set[k].stale ? 0 : now_ms);
        }
        wgm_reject_info_t why;
        bool ok = write_guard_matter_check(&row->st, row->health, &m, &row->in, now_ms, &why);
        char msg[96];
        snprintf(msg, sizeof(msg), "row %u: %s", (unsigned)i, row->name);
        TEST_ASSERT_EQUAL_MESSAGE(row->accepted, ok, msg);
        if (!row->accepted) {
            TEST_ASSERT_EQUAL_INT_MESSAGE(row->reason, why.reason, msg);
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(row->detail, why.detail, msg);
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(row->lo, why.lo, msg);
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(row->hi, why.hi, msg);
        }
    }
}

TEST_CASE("e2e matter b2: the unrounded request is tested against the limits, not only its rounded value", "[e2e_matter]")
{
    const int64_t now_ms = 1000 * SECOND_MS;
    reg_model_t m;
    reg_model_init(&m, STALE_FAST_MS, STALE_SLOW_MS);
    reg_model_set_ok(&m, REG_SPL, INIT_SPL, now_ms);
    reg_model_set_ok(&m, REG_SPH, INIT_SPH, now_ms);
    reg_model_set_ok(&m, REG_WEB, 0, now_ms);
    TEST_ASSERT_TRUE(write_guard_matter_setpoint_centi_in_limits(&m, 1600));    /* lower limit, exact */
    TEST_ASSERT_FALSE(write_guard_matter_setpoint_centi_in_limits(&m, 1599));   /* rounds up to 16.0, still refused */
    TEST_ASSERT_TRUE(write_guard_matter_setpoint_centi_in_limits(&m, 2800));    /* upper limit, exact */
    TEST_ASSERT_FALSE(write_guard_matter_setpoint_centi_in_limits(&m, 2801));
    reg_model_set_ok(&m, REG_SPL_W, INIT_SPL_W, now_ms);
    reg_model_set_ok(&m, REG_SPH_W, INIT_SPH_W, now_ms);
    reg_model_set_ok(&m, REG_WEB, WEB_FLAG(5), now_ms);   /* web limits 20.0-24.0 apply */
    TEST_ASSERT_FALSE(write_guard_matter_setpoint_centi_in_limits(&m, 1999));
    TEST_ASSERT_TRUE(write_guard_matter_setpoint_centi_in_limits(&m, 2400));
    TEST_ASSERT_FALSE(write_guard_matter_setpoint_centi_in_limits(&m, 2401));
}

/* ------------------------------------------------------------ (c) setpoint happy path */

TEST_CASE("e2e matter c: setpoint intent waits the 2 s debounce, then PRE WRITE VERIFY, DONE, caps counted", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    int64_t t0 = r->clock_ms;
    intent_ok(r, WGM_T_SP, 215);
    expect_prefix(r, 'W', "INTENT sp 215");
    run_for(r, WGM_DEBOUNCE_MS - 100);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_TRUE(status(r).target[WGM_T_SP].pending);
    run_until_quiet(r);
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(t0 + 2000, write_start(r, 0));
    expect_sequence(r, "P231 W231 V231");
    expect_line(r, 'W', "DONE 231 00d2 -> 00d7 hour 1 day 1");
    TEST_ASSERT_EQUAL_UINT16(215, fake_raw(r, REG_SP));
    TEST_ASSERT_EQUAL_UINT16(215, model_raw(r, REG_SP));
    wgm_status_t st = status(r);
    TEST_ASSERT_EQUAL_UINT16(1, st.hour_count);
    TEST_ASSERT_EQUAL_UINT16(1, st.day_count);
    TEST_ASSERT_EQUAL_UINT32(1, st.target[WGM_T_SP].outcome_seq);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_DONE, st.target[WGM_T_SP].last_outcome);
    TEST_ASSERT_FALSE(st.target[WGM_T_SP].pending);
    rig_finish(r);
}

/* ------------------------------------------------------------ (d) coalescing */

TEST_CASE("e2e matter d: five setpoint intents within 1.5 s give one FC06 with the last value", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    static const uint16_t values[] = { 215, 220, 225, 230, 235 };
    for (size_t i = 0; i < 5; i++) {
        intent_ok(r, WGM_T_SP, values[i]);
        run_for(r, 300);
    }
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(235, write_value(r, 0));
    TEST_ASSERT_EQUAL_UINT16(235, fake_raw(r, REG_SP));
    TEST_ASSERT_EQUAL_size_t(1, count_prefix(r, 'W', "DONE 231"));
    rig_finish(r);
}

/* ------------------------------------------------------------ (e) mode */

static void expect_mode_run(mrig_t *r, wgm_mode_t mode, const char *sequence)
{
    intent_ok(r, WGM_T_MODE, mode);
    run_until_quiet(r);
    expect_sequence(r, sequence);
}

TEST_CASE("e2e matter e1: Off is a read-modify-write of bit 7", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    expect_mode_run(r, WGM_MODE_OFF, "P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_STANDBY, fake_raw(r, REG_PRG));
    expect_line(r, 'W', "DONE 201 0150 -> 01d0 hour 1 day 1");
    rig_finish(r);
}

TEST_CASE("e2e matter e2: Off to Heat with 233 = 3 writes only 201", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_STANDBY);
    expect_mode_run(r, WGM_MODE_HEAT, "P233 P201 W201 V201");
    expect_line(r, 'W', "SKIP 233 unchanged 0003");
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG, fake_raw(r, REG_PRG));
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT32(1, status(r).target[WGM_T_MODE].outcome_seq);
    rig_finish(r);
}

TEST_CASE("e2e matter e3: Off to Cool with 233 = 3 writes 233 first and 201 at least 15 s later", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_STANDBY);
    expect_mode_run(r, WGM_MODE_COOL, "P233 W233 V233 P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT16(5, fake_raw(r, REG_SEASON));
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG, fake_raw(r, REG_PRG));
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(15000, write_start(r, 1) - write_start(r, 0));
    TEST_ASSERT_EQUAL_UINT32(1, status(r).target[WGM_T_MODE].outcome_seq);   /* one intent, one final outcome */
    rig_finish(r);
}

TEST_CASE("e2e matter e4: when 233 fails 201 is never written", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_STANDBY);
    fake_set_write(&r->fake, REG_SEASON, FAKE_WRITE_EXC, 3);
    expect_mode_run(r, WGM_MODE_COOL, "P233 W233 V233");
    run_for(r, 60 * SECOND_MS);
    expect_sequence(r, "P233 W233 V233");
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_STANDBY, fake_raw(r, REG_PRG));
    TEST_ASSERT_EQUAL_INT(WGM_OUT_FAILED, status(r).target[WGM_T_MODE].last_outcome);
    rig_finish(r);
}

TEST_CASE("e2e matter e5: Heat to Cool while on writes 233 only", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    expect_mode_run(r, WGM_MODE_COOL, "P233 W233 V233 P201");
    expect_line(r, 'W', "SKIP 201 unchanged 0150");
    TEST_ASSERT_EQUAL_UINT16(5, fake_raw(r, REG_SEASON));
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    rig_finish(r);
}

TEST_CASE("e2e matter e6: Off to Off ends as SKIP without FC06", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_STANDBY);
    expect_mode_run(r, WGM_MODE_OFF, "P201");
    expect_line(r, 'W', "SKIP 201 unchanged 01d0");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_INT(WGM_OUT_SKIP, status(r).target[WGM_T_MODE].last_outcome);
    rig_finish(r);
}

/* ------------------------------------------------------------ (f) 233 = 0 */

static void rig_seasonal_auto(mrig_t *r, uint16_t stat)
{
    rig_ready(r);
    set_reg(r, REG_SEASON, 0);
    set_reg(r, REG_STAT, stat);
    run_for(r, 6 * SECOND_MS);   /* the polls keep the model on the new values */
}

static void expect_never_writes_season_zero(const mrig_t *r)
{
    const ps_txn_t *j;
    size_t count = fake_journal(&r->fake, &j);
    for (size_t i = 0; i < count; i++) {
        TEST_ASSERT_FALSE_MESSAGE(j[i].req.kind == PS_KIND_WRITE && j[i].req.reg == REG_SEASON && j[i].val[0] == 0,
                                  "233 = 0 was written");
    }
}

TEST_CASE("e2e matter f1: under 233 = 0 a request equal to the derived mode writes no 233", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_seasonal_auto(r, STAT_HEAT);
    expect_mode_run(r, WGM_MODE_HEAT, "P233 P201");
    expect_line(r, 'W', "SKIP 233 unchanged 0000");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(0, fake_raw(r, REG_SEASON));
    rig_finish(r);
}

TEST_CASE("e2e matter f2: under 233 = 0 a different request writes 3 or 5, never 0", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_seasonal_auto(r, STAT_HEAT);
    expect_mode_run(r, WGM_MODE_COOL, "P233 W233 V233 P201");
    TEST_ASSERT_EQUAL_UINT16(5, fake_raw(r, REG_SEASON));
    expect_never_writes_season_zero(r);
    rig_finish(r);
}

TEST_CASE("e2e matter f3: under 233 = 0 with STAT showing neither season the request writes 3", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_seasonal_auto(r, 0);
    expect_mode_run(r, WGM_MODE_HEAT, "P233 W233 V233 P201");
    TEST_ASSERT_EQUAL_UINT16(3, fake_raw(r, REG_SEASON));
    expect_never_writes_season_zero(r);
    rig_finish(r);
}

TEST_CASE("e2e matter f4: Cool under 233 = 0 with STAT showing cool writes no 233", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_seasonal_auto(r, STAT_COOL);
    expect_mode_run(r, WGM_MODE_COOL, "P233 P201");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    rig_finish(r);
}

/* ------------------------------------------------------------ (g) fan */

static void fan_case(uint16_t start_prg, wgm_fan_t fan, uint16_t expected_prg)
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, start_prg);
    intent_ok(r, WGM_T_FAN, fan);
    run_until_quiet(r);
    expect_sequence(r, "P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT16(expected_prg, write_value(r, 0));
    TEST_ASSERT_EQUAL_UINT16(expected_prg, fake_raw(r, REG_PRG));
    rig_finish(r);
}

TEST_CASE("e2e matter g1: the three fan codes", "[e2e_matter]")
{
    fan_case(INIT_PRG | PRG_FAN_HIGH, WGM_FAN_AUTO, INIT_PRG);
    fan_case(INIT_PRG, WGM_FAN_LOW, INIT_PRG | PRG_FAN_LOW);
    fan_case(INIT_PRG, WGM_FAN_HIGH, INIT_PRG | PRG_FAN_HIGH);
}

TEST_CASE("e2e matter g2: Low while in night is skipped without FC06", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_FAN_NIGHT);
    intent_ok(r, WGM_T_FAN, WGM_FAN_LOW);
    run_until_quiet(r);
    expect_sequence(r, "P201");
    expect_line(r, 'W', "SKIP 201 unchanged 0152");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    rig_finish(r);
}

TEST_CASE("e2e matter g3: a fan intent in standby is rejected", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_STANDBY);
    TEST_ASSERT_FALSE(intent(r, WGM_T_FAN, WGM_FAN_LOW));
    expect_line(r, 'W', "REJECT fan standby");
    run_for(r, 10 * SECOND_MS);
    expect_sequence(r, "");
    rig_finish(r);
}

TEST_CASE("e2e matter g4: an undefined fan code seen at PRE ends the intent without FC06", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_LOW);
    /* The panel change lands before the PRE and after the last poll, so the PRE is the first to see it. */
    fake_panel_set(&r->fake, REG_PRG, INIT_PRG | PRG_UNDEFINED, r->clock_ms + WGM_DEBOUNCE_MS - 500);
    run_until_quiet(r);
    expect_sequence(r, "P201");
    expect_line(r, 'W', "REJECT fan undefined_mode");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    rig_finish(r);
}

/* ------------------------------------------------------------ (h) read-modify-write */

TEST_CASE("e2e matter h1: MODE keeps the fan bits and every other bit of 201", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_FAN_HIGH);
    intent_ok(r, WGM_T_MODE, WGM_MODE_OFF);
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_FAN_HIGH | PRG_STANDBY, write_value(r, 0));
    rig_finish(r);
}

TEST_CASE("e2e matter h2: FAN keeps bit 4, bits 6, 8 and the standby bit set by the panel just before the PRE", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    fake_panel_set(&r->fake, REG_PRG, INIT_PRG | PRG_STANDBY, r->clock_ms + WGM_DEBOUNCE_MS - 500);
    run_until_quiet(r);
    expect_sequence(r, "P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_STANDBY | PRG_FAN_HIGH, write_value(r, 0));
    rig_finish(r);
}

TEST_CASE("e2e matter h3: setpoint and season writes are full words", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_SP, 165);
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT16(165, write_value(r, 0));
    rig_finish(r);
}

/* ------------------------------------------------------------ (i) local change wins */

TEST_CASE("e2e matter i1: a panel change seen by a poll during the debounce drops the intent", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    run_for(r, 4500);   /* the next fast poll round follows within the debounce of the intent below */
    intent_ok(r, WGM_T_SP, 215);
    fake_panel_set(&r->fake, REG_SP, 225, r->clock_ms);
    run_until_quiet(r);
    expect_line(r, 'W', "DROP 231 local 00e1");
    expect_sequence(r, "");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_INT(WGM_OUT_DROPPED, status(r).target[WGM_T_SP].last_outcome);
    TEST_ASSERT_EQUAL_UINT16(225, fake_raw(r, REG_SP));
    rig_finish(r);
}

TEST_CASE("e2e matter i2: a panel change between the debounce and the PRE drops the intent at PRE", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_SP, 215);
    fake_panel_set(&r->fake, REG_SP, 225, r->clock_ms + WGM_DEBOUNCE_MS - 500);
    run_until_quiet(r);
    expect_sequence(r, "P231");
    expect_line(r, 'W', "DROP 231 local 00e1");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(225, fake_raw(r, REG_SP));
    rig_finish(r);
}

/* ------------------------------------------------------------ (j) spacing */

TEST_CASE("e2e matter j: intents on all three targets within 1 s run in fill order, 15 s apart", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_SP, 215);
    run_for(r, 400);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_for(r, 400);
    intent_ok(r, WGM_T_MODE, WGM_MODE_OFF);
    run_until_quiet(r);
    expect_sequence(r, "P231 W231 V231 P201 W201 V201 P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT16(215, write_value(r, 0));
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_FAN_HIGH, write_value(r, 1));
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG | PRG_FAN_HIGH | PRG_STANDBY, write_value(r, 2));
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(15000, write_start(r, 1) - write_start(r, 0));
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(15000, write_start(r, 2) - write_start(r, 1));
    rig_finish(r);
}

/* ------------------------------------------------------------ (k) caps */

TEST_CASE("e2e matter k1: the 61st frame in an hour bucket is rejected, a new bucket resets it", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    r->g.hour_count = WGM_CAP_HOUR - 1;   /* 59 frames already sent in this bucket */
    intent_ok(r, WGM_T_SP, 215);
    run_until_quiet(r);
    expect_line(r, 'W', "DONE 231 00d2 -> 00d7 hour 60 day 1");
    TEST_ASSERT_EQUAL_UINT16(WGM_CAP_HOUR, status(r).hour_count);
    TEST_ASSERT_FALSE(intent(r, WGM_T_SP, 220));
    expect_line(r, 'W', "REJECT sp cap_hour");
    r->clock_ms += HOUR_MS;
    run_for(r, READY_MS);   /* polls refresh the model after the jump */
    TEST_ASSERT_EQUAL_UINT16(0, status(r).hour_count);
    TEST_ASSERT_EQUAL_UINT16(1, r->g.day_count);
    intent_ok(r, WGM_T_SP, 220);
    run_until_quiet(r);
    expect_line(r, 'W', "DONE 231 00d7 -> 00dc hour 1 day 2");
    rig_finish(r);
}

TEST_CASE("e2e matter k2: the 501st frame in a day bucket is rejected, a new bucket resets it", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    r->g.day_count = WGM_CAP_DAY - 1;
    intent_ok(r, WGM_T_SP, 215);
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT16(WGM_CAP_DAY, status(r).day_count);
    TEST_ASSERT_FALSE(intent(r, WGM_T_SP, 220));
    expect_line(r, 'W', "REJECT sp cap_day");
    r->clock_ms += DAY_MS;
    run_for(r, READY_MS);
    TEST_ASSERT_EQUAL_UINT16(0, status(r).day_count);
    intent_ok(r, WGM_T_SP, 220);
    run_until_quiet(r);
    expect_line(r, 'W', "DONE 231 00d7 -> 00dc hour 1 day 1");
    rig_finish(r);
}

/* ------------------------------------------------------------ (l) bursts */

/* An intent runs up to its PRE; a burst starts now and covers the next 100 ms gap, the WRITE echo and the
 * immediate VERIFY. */
static void run_to_pre_then_burst(mrig_t *r, int64_t burst_len_ms, bool write_lands)
{
    run_until_txn(r, PS_KIND_PRE);
    fake_burst(&r->fake, r->clock_ms, r->clock_ms + burst_len_ms, write_lands);
}

#define FAN_HIGH_PRG (INIT_PRG | PRG_FAN_HIGH)

TEST_CASE("e2e matter l1: a burst over the echo and the immediate VERIFY, write landed: LANDED at +15 s", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_to_pre_then_burst(r, 1500, true);
    run_until_quiet(r);
    expect_line(r, 'W', "SETTLE 201 write_BADFRAME");
    expect_prefix(r, 'W', "LANDED 201 0153 after ");
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(MIN_SETTLE_AFTER_MS, number_after(r, "LANDED 201 0153 after "));
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_LANDED, status(r).target[WGM_T_FAN].last_outcome);
    TEST_ASSERT_EQUAL_UINT16(FAN_HIGH_PRG, model_raw(r, REG_PRG));
    rig_finish(r);
}

TEST_CASE("e2e matter l2: the same burst, write lost: not_landed is counted and FC06 is not resent", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_to_pre_then_burst(r, 1500, false);
    run_until_quiet(r);
    run_for(r, 60 * SECOND_MS);
    expect_line(r, 'W', "SETTLE 201 write_BADFRAME");
    expect_line(r, 'W', "FAIL 201 not_landed 0150 failures 1/3");
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT8(1, status(r).failures);
    TEST_ASSERT_EQUAL_UINT16(INIT_PRG, fake_raw(r, REG_PRG));
    rig_finish(r);
}

TEST_CASE("e2e matter l3: a burst over the first two settle reads, the third decides", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    /* reads at +15 s and +20 s from the WRITE (about 100 ms after the PRE) fall inside, +25 s outside */
    run_to_pre_then_burst(r, 100 + 21 * SECOND_MS, true);
    run_until_quiet(r);
    expect_prefix(r, 'W', "LANDED 201 0153 after ");
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(25000, number_after(r, "LANDED 201 0153 after "));
    TEST_ASSERT_TRUE_MESSAGE(r->saw_not_online, "the burst left polling ONLINE: the settle reads were not tested in DEGRADED");
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    rig_finish(r);
}

TEST_CASE("e2e matter l4: a burst over all three settle reads: unverified, counted", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_to_pre_then_burst(r, 100 + 26 * SECOND_MS, true);
    run_until_quiet(r);
    expect_line(r, 'W', "FAIL 201 unverified failures 1/3");
    TEST_ASSERT_EQUAL_UINT8(1, status(r).failures);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_INT(WGM_OUT_FAILED, status(r).target[WGM_T_FAN].last_outcome);
    rig_finish(r);
}

TEST_CASE("e2e matter l5: E.5 replay, a landed fan write triggers a burst, the next intent waits and is DONE first try",
          "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    set_reg(r, REG_PRG, INIT_PRG | PRG_FAN_LOW);
    fake_burst_after_write(&r->fake, REG_PRG, 5800, 6500);   /* E.5: +5.8 s .. +12.3 s after the write */
    intent_ok(r, WGM_T_FAN, WGM_FAN_AUTO);
    run_until_txn(r, PS_KIND_WRITE);
    int64_t first_write_ms = write_start(r, 0);
    run_until(r, first_write_ms + 5500);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(2, fake_write_count(&r->fake));
    TEST_ASSERT_GREATER_OR_EQUAL_INT64(MIN_FC06_SPACING_MS, write_start(r, 1) - first_write_ms);
    expect_sequence(r, "P201 W201 V201 P201 W201 V201");
    TEST_ASSERT_EQUAL_size_t(2, count_prefix(r, 'W', "DONE 201"));
    expect_no_prefix(r, 'W', "SETTLE");
    expect_no_prefix(r, 'W', "ABORTED");
    expect_no_prefix(r, 'W', "FAIL");
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    TEST_ASSERT_EQUAL_UINT16(FAN_HIGH_PRG, fake_raw(r, REG_PRG));
    rig_finish(r);
}

TEST_CASE("e2e matter l6: an unsolicited burst degrades polling; new intents are rejected, a pending one waits", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    run_for(r, 4500);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    fake_burst(&r->fake, r->clock_ms + 100, r->clock_ms + 100 + 8 * SECOND_MS, true);   /* D.9x: nobody asked for it */
    while (poll_sched_health(&r->sched) == PS_ONLINE) {
        run_for(r, 100);
    }
    TEST_ASSERT_TRUE(status(r).target[WGM_T_FAN].pending);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_FALSE(intent(r, WGM_T_MODE, WGM_MODE_OFF));
    expect_line(r, 'W', "REJECT mode health");
    run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    expect_sequence(r, "P201 W201 V201");
    expect_prefix(r, 'W', "DONE 201");
    TEST_ASSERT_EQUAL_UINT16(FAN_HIGH_PRG, fake_raw(r, REG_PRG));
    rig_finish(r);
}

TEST_CASE("e2e matter l7: a local change during the settle is SUPERSEDED and not counted", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_to_pre_then_burst(r, 1500, true);
    run_until_txn(r, PS_KIND_WRITE);
    fake_panel_set(&r->fake, REG_PRG, INIT_PRG | PRG_FAN_LOW, write_start(r, 0) + 8000);
    run_until_quiet(r);
    expect_line(r, 'W', "SUPERSEDED 201 0151");
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_SUPERSEDED, status(r).target[WGM_T_FAN].last_outcome);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    rig_finish(r);
}

TEST_CASE("e2e matter l8: an exception to the FC06 is an immediate counted failure without settle reads", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    fake_set_write(&r->fake, REG_PRG, FAKE_WRITE_EXC, 3);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    run_until_quiet(r);
    run_for(r, 60 * SECOND_MS);
    expect_line(r, 'W', "FAIL 201 write_EXC 3 failures 1/3");
    expect_no_prefix(r, 'W', "SETTLE");
    expect_sequence(r, "P201 W201 V201");
    TEST_ASSERT_EQUAL_UINT8(1, status(r).failures);
    rig_finish(r);
}

/* ------------------------------------------------------------ (m) latch */

/* One setpoint intent, run to its end; the fake answers the FC06 as scripted. */
static void sp_intent_run(mrig_t *r, uint16_t value)
{
    intent_ok(r, WGM_T_SP, value);
    run_until_quiet(r);
}

TEST_CASE("e2e matter m1: three consecutive counted failures latch until reboot, later intents are rejected", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_EXC, 3);
    sp_intent_run(r, 215);
    sp_intent_run(r, 220);
    TEST_ASSERT_FALSE(status(r).latched);
    expect_no_prefix(r, 'A', "LATCHED");
    intent_ok(r, WGM_T_SP, 225);
    intent_ok(r, WGM_T_FAN, WGM_FAN_LOW);   /* pending when the latch comes */
    run_until_quiet(r);
    TEST_ASSERT_TRUE(status(r).latched);
    expect_line(r, 'W', "FAIL 231 write_EXC 3 failures 3/3");
    expect_line(r, 'A', "LATCHED failures 3");
    expect_line(r, 'W', "REJECT fan latched");
    TEST_ASSERT_FALSE(status(r).target[WGM_T_FAN].pending);
    TEST_ASSERT_FALSE(intent(r, WGM_T_SP, 230));
    expect_line(r, 'W', "REJECT sp latched");
    TEST_ASSERT_EQUAL_UINT32(3, fake_write_count(&r->fake));
    run_for(r, 60 * SECOND_MS);
    TEST_ASSERT_EQUAL_UINT32(3, fake_write_count(&r->fake));
    rig_finish(r);
}

TEST_CASE("e2e matter m2: a DONE in between resets the failure count", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_EXC, 3);
    sp_intent_run(r, 215);
    sp_intent_run(r, 220);
    TEST_ASSERT_EQUAL_UINT8(2, status(r).failures);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_OK, 0);
    sp_intent_run(r, 225);
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_EXC, 3);
    sp_intent_run(r, 230);
    sp_intent_run(r, 235);
    TEST_ASSERT_EQUAL_UINT8(2, status(r).failures);
    TEST_ASSERT_FALSE(status(r).latched);
    sp_intent_run(r, 240);
    TEST_ASSERT_TRUE(status(r).latched);
    rig_finish(r);
}

TEST_CASE("e2e matter m3: a settle LANDED also resets the failure count", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_EXC, 3);
    sp_intent_run(r, 215);
    TEST_ASSERT_EQUAL_UINT8(1, status(r).failures);
    fake_set_write(&r->fake, REG_SP, FAKE_WRITE_SILENT_LANDED, 0);
    sp_intent_run(r, 220);
    expect_prefix(r, 'W', "LANDED 231 00dc after ");
    TEST_ASSERT_EQUAL_UINT8(0, status(r).failures);
    rig_finish(r);
}

/* ------------------------------------------------------------ (n) bus events and the A6 analog */

typedef enum { LOSS_PENDING, LOSS_BEFORE_WRITE, LOSS_SETTLING } loss_state_t;

static void apply_loss(mrig_t *r, wgm_bus_event_t e, bool hook)
{
    if (hook) {
        write_guard_matter_bus_event(&r->g, e, r->clock_ms, &r->ev);
        capture(r);
    }
    switch (e) {
    case WGM_BUS_POLL_OFF: poll_sched_stop(&r->sched); break;
    case WGM_BUS_LATCHED:  poll_sched_latch(&r->sched); break;
    case WGM_BUS_ADDR:     TEST_ASSERT_EQUAL_INT(0, poll_sched_set_addr(&r->sched, OTHER_ADDR, r->clock_ms)); break;
    case WGM_BUS_SILENCE:
    case WGM_BUS_LINK:     break;
    }
}

static void loss_case(wgm_bus_event_t e, loss_state_t state, bool hook)
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    if (state != LOSS_PENDING) {
        run_until_txn(r, PS_KIND_PRE);
    }
    if (state == LOSS_SETTLING) {
        fake_burst(&r->fake, r->clock_ms, r->clock_ms + 1500, true);   /* the immediate VERIFY is lost */
        run_until_txn(r, PS_KIND_VERIFY);
    }
    int64_t loss_ms = r->clock_ms;
    apply_loss(r, e, hook);
    run_for(r, 60 * SECOND_MS);
    char msg[64];
    snprintf(msg, sizeof(msg), "event %d state %d hook %d", (int)e, (int)state, (int)hook);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(0, count_txns_since(r, loss_ms), msg);
    TEST_ASSERT_FALSE_MESSAGE(policy_busy(r), msg);
    switch (state) {
    case LOSS_PENDING:
        expect_line(r, 'W', "REJECT fan health");
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(0, fake_write_count(&r->fake), msg);
        break;
    case LOSS_BEFORE_WRITE:
        expect_line(r, 'W', e == WGM_BUS_ADDR ? "ABORTED 201 addr" : "ABORTED 201 health");
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(0, fake_write_count(&r->fake), msg);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(0, status(r).failures, msg);
        break;
    case LOSS_SETTLING:
        expect_line(r, 'W', "FAIL 201 unverified failures 1/3");
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(1, fake_write_count(&r->fake), msg);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(1, status(r).failures, msg);
        break;
    }
    rig_finish(r);
}

TEST_CASE("e2e matter n1: every bus-event hook ends pending, pre-write and settling intents with no TX afterwards",
          "[e2e_matter]")
{
    static const wgm_bus_event_t events[] = { WGM_BUS_POLL_OFF, WGM_BUS_SILENCE, WGM_BUS_ADDR, WGM_BUS_LATCHED, WGM_BUS_LINK };
    static const loss_state_t states[] = { LOSS_PENDING, LOSS_BEFORE_WRITE, LOSS_SETTLING };
    for (size_t e = 0; e < sizeof(events) / sizeof(events[0]); e++) {
        for (size_t s = 0; s < sizeof(states) / sizeof(states[0]); s++) {
            loss_case(events[e], states[s], true);
        }
    }
}

TEST_CASE("e2e matter n2: without the hook, STOPPED, LATCHED and a new address still stop all TX", "[e2e_matter]")
{
    static const wgm_bus_event_t events[] = { WGM_BUS_POLL_OFF, WGM_BUS_LATCHED, WGM_BUS_ADDR };
    static const loss_state_t states[] = { LOSS_PENDING, LOSS_BEFORE_WRITE, LOSS_SETTLING };
    for (size_t e = 0; e < sizeof(events) / sizeof(events[0]); e++) {
        for (size_t s = 0; s < sizeof(states) / sizeof(states[0]); s++) {
            loss_case(events[e], states[s], false);
        }
    }
}

/* ------------------------------------------------------------ (o) expiry */

TEST_CASE("e2e matter o: a pending intent expires after 60 s while polling is degraded", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    rig_ready(r);
    int64_t t0 = r->clock_ms;
    intent_ok(r, WGM_T_FAN, WGM_FAN_HIGH);
    fake_set_dead(&r->fake, t0 + 500, t0 + 10 * 60 * SECOND_MS);
    run_for(r, WGM_INTENT_EXPIRY_MS - SECOND_MS);
    TEST_ASSERT_TRUE(status(r).target[WGM_T_FAN].pending);
    TEST_ASSERT_TRUE(r->saw_not_online);
    run_for(r, 2 * SECOND_MS);
    expect_line(r, 'W', "REJECT fan expired");
    TEST_ASSERT_FALSE(status(r).target[WGM_T_FAN].pending);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_REJECTED, status(r).target[WGM_T_FAN].last_outcome);
    expect_sequence(r, "");
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    rig_finish(r);
}

/* ------------------------------------------------------------ the FC06 adapter gate in the policy loop */

/* The production adapter shape: the step permission is taken like bus_mwrite_step does, the gate decides at the
 * call. The gate's tx function has no context, so it reaches the fake through the static rig. */
static mwrite_gate_t g_gate;
/* >= 0: just before the call, the gate's last transmit is made exactly this old (the adapter takes the write's own
 * start time as the reference, so the age at the call is the spacing it measures). */
static int64_t g_gate_age_ms;

static ps_res_t gate_tx(uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    return fake_write(&g_rig.fake, addr, reg, value, exc);
}

static ps_res_t gated_write(void *ctx, uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    mrig_t *r = ctx;
    if (g_gate_age_ms >= 0) {
        g_gate.have_tx = true;
        g_gate.last_tx_ms = r->clock_ms - g_gate_age_ms;
    }
    return mwrite_gate_write(&g_gate, true, r->clock_ms, gate_tx, addr, reg, value, exc);
}

static void gated_rig_ready(mrig_t *r)
{
    rig_ready(r);
    g_gate = (mwrite_gate_t){0};
    g_gate_age_ms = -1;
    r->env.write = gated_write;
    r->env.write_ctx = r;
}

static void gated_run_until_quiet(mrig_t *r)
{
    for (int i = 0; policy_busy(r); i++) {
        TEST_ASSERT_LESS_THAN_INT(STEP_LIMIT, i);
        ps_txn_t txn;
        int64_t wait_ms;
        g_gate.tx_allowed = write_guard_matter_may_transmit(&r->g, &r->sched, r->clock_ms);
        if (!mstep(r, &txn, &wait_ms)) {
            advance(r, wait_ms, INT64_MAX);
        }
    }
}

TEST_CASE("e2e matter g1: legitimate intents 15 s apart pass the adapter gate", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    gated_rig_ready(r);
    intent_ok(r, WGM_T_SP, 215);
    intent_ok(r, WGM_T_FAN, WGM_FAN_LOW);
    gated_run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(2, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(0, status(r).failures);
    expect_line(r, 'W', "DONE 231 00d2 -> 00d7 hour 1 day 1");
    rig_finish(r);
}

TEST_CASE("e2e matter g2: an adapter that refuses sends no FC06 and the policy counts a failure", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    gated_rig_ready(r);
    g_gate.have_tx = true;   /* the adapter believes it sent a frame a moment ago: its own spacing refuses */
    g_gate.last_tx_ms = r->clock_ms;
    intent_ok(r, WGM_T_SP, 215);
    gated_run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(1, status(r).failures);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_FAILED, status(r).target[WGM_T_SP].last_outcome);
    TEST_ASSERT_EQUAL_UINT16(INIT_SP, fake_raw(r, REG_SP));
}

TEST_CASE("e2e matter gate a: a write whose start is exactly the spacing after the gate's last transmit is not refused", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    gated_rig_ready(r);
    g_gate_age_ms = WGM_FC06_SPACING_MS;
    intent_ok(r, WGM_T_SP, 215);
    gated_run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(1, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(0, status(r).failures);
    TEST_ASSERT_EQUAL_INT64(r->g.last_write_ms, g_gate.last_tx_ms);   /* both spacings share the write's start time */
    rig_finish(r);
}

TEST_CASE("e2e matter gate b: a gate refusal 1 ms short is one failed write, no resend, no extra FC06 frame", "[e2e_matter]")
{
    mrig_t *r = &g_rig;
    gated_rig_ready(r);
    g_gate_age_ms = WGM_FC06_SPACING_MS - 1;
    intent_ok(r, WGM_T_SP, 215);
    gated_run_until_quiet(r);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));
    TEST_ASSERT_EQUAL_UINT16(1, status(r).failures);
    TEST_ASSERT_EQUAL_INT(WGM_OUT_FAILED, status(r).target[WGM_T_SP].last_outcome);
    TEST_ASSERT_EQUAL_UINT16(INIT_SP, fake_raw(r, REG_SP));
    g_gate_age_ms = -1;   /* the gate's record is not touched by the refusal; let any resend through to see it */
    run_for(r, WGM_FC06_SPACING_MS * 2);
    TEST_ASSERT_EQUAL_UINT32(0, fake_write_count(&r->fake));   /* no resend of the failed write */
    TEST_ASSERT_EQUAL_UINT16(1, status(r).failures);
}
