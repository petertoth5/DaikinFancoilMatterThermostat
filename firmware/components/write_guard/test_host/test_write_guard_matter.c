/* test_write_guard_matter.c - host Unity tests for the Matter write policy (spec 021a): the MW12 log
 * lines and the intent/slot/status API on their own. The sequences against the fake slave are in
 * test/host/main/test_e2e_matter_write.c. */

#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "daikin_regs.h"
#include "write_guard_matter.h"

#define LONG_AGO_MS 0
#define NOW_MS      1000000

static void expect_line(const wgm_event_t *e, const char *expected)
{
    char buf[128];
    size_t n = write_guard_matter_format_event(buf, sizeof(buf), e);
    TEST_ASSERT_EQUAL_STRING(expected, buf);
    TEST_ASSERT_EQUAL_UINT32(strlen(expected), n);
}

static wgm_event_t ev(wgm_ev_kind_t kind)
{
    wgm_event_t e;
    memset(&e, 0, sizeof(e));
    e.kind = kind;
    e.t_ms = 123456;
    return e;
}

TEST_CASE("write_guard_matter format: INTENT lines", "[write_guard_matter]")
{
    wgm_event_t e = ev(WGM_EV_INTENT);
    e.intent = (wgm_intent_t){ WGM_T_SP, 215 };
    expect_line(&e, "W 123456 INTENT sp 215");
    e.intent = (wgm_intent_t){ WGM_T_MODE, WGM_MODE_OFF };
    expect_line(&e, "W 123456 INTENT mode off");
    e.intent.value = WGM_MODE_HEAT;
    expect_line(&e, "W 123456 INTENT mode heat");
    e.intent.value = WGM_MODE_COOL;
    expect_line(&e, "W 123456 INTENT mode cool");
    e.intent = (wgm_intent_t){ WGM_T_FAN, WGM_FAN_AUTO };
    expect_line(&e, "W 123456 INTENT fan auto");
    e.intent.value = WGM_FAN_LOW;
    expect_line(&e, "W 123456 INTENT fan low");
    e.intent.value = WGM_FAN_HIGH;
    expect_line(&e, "W 123456 INTENT fan high");
}

TEST_CASE("write_guard_matter format: REJECT lines", "[write_guard_matter]")
{
    static const struct { wgm_target_t target; wgm_reject_t reason; uint16_t detail, lo, hi; const char *line; } cases[] = {
        { WGM_T_SP, WGM_REJ_HEALTH, 0, 0, 0, "W 123456 REJECT sp health" },
        { WGM_T_MODE, WGM_REJ_LATCHED, 0, 0, 0, "W 123456 REJECT mode latched" },
        { WGM_T_FAN, WGM_REJ_WEB_FLAG, 6, 0, 0, "W 123456 REJECT fan web_flag 6" },
        { WGM_T_SP, WGM_REJ_STALE, 202, 0, 0, "W 123456 REJECT sp stale 202" },
        { WGM_T_SP, WGM_REJ_STALE, 104, 0, 0, "W 123456 REJECT sp stale 104" },
        { WGM_T_SP, WGM_REJ_LIMIT, 0, 160, 280, "W 123456 REJECT sp limit 160-280" },
        { WGM_T_FAN, WGM_REJ_UNDEFINED_MODE, 0, 0, 0, "W 123456 REJECT fan undefined_mode" },
        { WGM_T_FAN, WGM_REJ_STANDBY, 0, 0, 0, "W 123456 REJECT fan standby" },
        { WGM_T_SP, WGM_REJ_CAP_HOUR, 0, 0, 0, "W 123456 REJECT sp cap_hour" },
        { WGM_T_SP, WGM_REJ_CAP_DAY, 0, 0, 0, "W 123456 REJECT sp cap_day" },
        { WGM_T_MODE, WGM_REJ_EXPIRED, 0, 0, 0, "W 123456 REJECT mode expired" },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wgm_event_t e = ev(WGM_EV_REJECT);
        e.intent.target = cases[i].target;
        e.reject = (wgm_reject_info_t){ cases[i].reason, cases[i].detail, cases[i].lo, cases[i].hi };
        expect_line(&e, cases[i].line);
    }
}

TEST_CASE("write_guard_matter format: DROP SKIP ABORTED DONE lines", "[write_guard_matter]")
{
    wgm_event_t e = ev(WGM_EV_DROP);
    e.reg = 231;
    e.new_raw = 0x00e1;
    expect_line(&e, "W 123456 DROP 231 local 00e1");
    e = ev(WGM_EV_SKIP);
    e.reg = 201;
    e.old_raw = 0x0152;
    expect_line(&e, "W 123456 SKIP 201 unchanged 0152");
    e = ev(WGM_EV_ABORTED);
    e.reg = 233;
    e.abort = WGM_ABORT_PRE;
    e.res = PS_RES_BAD_FRAME;
    expect_line(&e, "W 123456 ABORTED 233 pre_BADFRAME");
    e.abort = WGM_ABORT_ADDR;
    expect_line(&e, "W 123456 ABORTED 233 addr");
    e.abort = WGM_ABORT_HEALTH;
    expect_line(&e, "W 123456 ABORTED 233 health");
    e = ev(WGM_EV_DONE);
    e.reg = 201;
    e.old_raw = 0x0150;
    e.new_raw = 0x0153;
    e.hour = 3;
    e.day = 17;
    expect_line(&e, "W 123456 DONE 201 0150 -> 0153 hour 3 day 17");
}

TEST_CASE("write_guard_matter format: SETTLE LANDED SUPERSEDED FAIL LATCHED lines", "[write_guard_matter]")
{
    wgm_event_t e = ev(WGM_EV_SETTLE);
    e.reg = 201;
    e.settle = WGM_SETTLE_WRITE;
    e.res = PS_RES_BAD_FRAME;
    expect_line(&e, "W 123456 SETTLE 201 write_BADFRAME");
    e.settle = WGM_SETTLE_VERIFY;
    e.res = PS_RES_TIMEOUT;
    expect_line(&e, "W 123456 SETTLE 201 verify_TIMEOUT");
    e.settle = WGM_SETTLE_MISMATCH;
    e.new_raw = 0x0150;
    expect_line(&e, "W 123456 SETTLE 201 mismatch 0150");
    e = ev(WGM_EV_LANDED);
    e.reg = 201;
    e.new_raw = 0x0153;
    e.after_ms = 15120;
    expect_line(&e, "W 123456 LANDED 201 0153 after 15120");
    e = ev(WGM_EV_SUPERSEDED);
    e.reg = 201;
    e.new_raw = 0x0151;
    expect_line(&e, "W 123456 SUPERSEDED 201 0151");
    e = ev(WGM_EV_FAIL);
    e.reg = 231;
    e.fail = WGM_FAIL_NOT_LANDED;
    e.new_raw = 0x00d2;
    e.failures = 1;
    expect_line(&e, "W 123456 FAIL 231 not_landed 00d2 failures 1/3");
    e.fail = WGM_FAIL_UNVERIFIED;
    e.failures = 2;
    expect_line(&e, "W 123456 FAIL 231 unverified failures 2/3");
    e.fail = WGM_FAIL_WRITE_EXC;
    e.exc = 3;
    e.failures = 3;
    expect_line(&e, "W 123456 FAIL 231 write_EXC 3 failures 3/3");
    e = ev(WGM_EV_LATCHED);
    e.failures = 3;
    expect_line(&e, "A 123456 LATCHED failures 3");
}

TEST_CASE("write_guard_matter format: small buffers and malformed events give 0", "[write_guard_matter]")
{
    wgm_event_t e = ev(WGM_EV_LATCHED);
    e.failures = 3;
    char buf[8] = "xxxxxxx";
    TEST_ASSERT_EQUAL_UINT32(0, write_guard_matter_format_event(buf, sizeof(buf), &e));
    TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
    TEST_ASSERT_EQUAL_UINT32(0, write_guard_matter_format_event(buf, 0, &e));
    char exact[32];
    size_t len = strlen("A 123456 LATCHED failures 3");
    TEST_ASSERT_EQUAL_UINT32(len, write_guard_matter_format_event(exact, len + 1, &e));
    TEST_ASSERT_EQUAL_UINT32(0, write_guard_matter_format_event(exact, len, &e));
    e = ev(WGM_EV_INTENT);
    e.intent = (wgm_intent_t){ WGM_T_FAN, 9 };
    TEST_ASSERT_EQUAL_UINT32(0, write_guard_matter_format_event(buf, sizeof(buf), &e));
    e = ev(WGM_EV_REJECT);
    e.intent.target = WGM_T_COUNT;
    TEST_ASSERT_EQUAL_UINT32(0, write_guard_matter_format_event(exact, sizeof(exact), &e));
}

/* ------------------------------------------------------------ intent API without a bus */

typedef struct {
    poll_sched_t sched;
    reg_model_t model;
    write_guard_matter_t g;
    wgm_events_t ev;
} unit_t;

static unit_t g_unit;

static void unit_init(unit_t *u)
{
    static const ps_config_t cfg = { .addr = 1, .gap_ms = 100, .fast_ms = 5000, .slow_ms = 60000,
                                     .offline_probe_ms = 30000, .retries = 1, .offline_after = 5 };
    static const struct { uint16_t reg, raw; } regs[] = {
        { 201, 0x0150 }, { 231, 210 }, { 233, 3 }, { 104, 0 }, { 202, 160 }, { 203, 280 }, { 245, 200 }, { 246, 240 }, { 247, 0 },
    };
    TEST_ASSERT_EQUAL_INT(0, poll_sched_init(&u->sched, &cfg));
    poll_sched_start(&u->sched, LONG_AGO_MS);
    reg_model_init(&u->model, 15000, 180000);
    for (size_t i = 0; i < sizeof(regs) / sizeof(regs[0]); i++) {
        reg_model_set_ok(&u->model, regs[i].reg, regs[i].raw, NOW_MS);
    }
    write_guard_matter_init(&u->g);
}

static bool put(unit_t *u, wgm_target_t t, uint16_t value, int64_t now_ms)
{
    wgm_intent_t in = { t, value };
    return write_guard_matter_intent(&u->g, &u->sched, &u->model, &in, now_ms, &u->ev);
}

TEST_CASE("write_guard_matter intent: a malformed intent is rejected without an event", "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    TEST_ASSERT_FALSE(put(u, WGM_T_SP, 213, NOW_MS));
    TEST_ASSERT_EQUAL_UINT32(0, u->ev.n);
    TEST_ASSERT_FALSE(put(u, WGM_T_MODE, 3, NOW_MS));
    TEST_ASSERT_FALSE(put(u, WGM_T_FAN, 3, NOW_MS));
    TEST_ASSERT_FALSE(put(u, WGM_T_COUNT, 0, NOW_MS));
    TEST_ASSERT_EQUAL_UINT32(0, u->ev.n);
    wgm_status_t st;
    write_guard_matter_get_status(&u->g, NOW_MS, &st);
    TEST_ASSERT_FALSE(st.target[WGM_T_SP].pending || st.target[WGM_T_MODE].pending || st.target[WGM_T_FAN].pending);
}

TEST_CASE("write_guard_matter intent: a rejected intent gives a REJECT event and fills no slot", "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    TEST_ASSERT_FALSE(put(u, WGM_T_SP, 155, NOW_MS));
    TEST_ASSERT_EQUAL_UINT32(1, u->ev.n);
    TEST_ASSERT_EQUAL_INT(WGM_EV_REJECT, u->ev.e[0].kind);
    TEST_ASSERT_EQUAL_INT(WGM_REJ_LIMIT, u->ev.e[0].reject.reason);
    wgm_status_t st;
    write_guard_matter_get_status(&u->g, NOW_MS, &st);
    TEST_ASSERT_FALSE(st.target[WGM_T_SP].pending);
}

TEST_CASE("write_guard_matter intent: a new intent for a filled slot replaces the value and restarts the debounce",
          "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    TEST_ASSERT_TRUE(put(u, WGM_T_SP, 215, NOW_MS));
    TEST_ASSERT_EQUAL_INT(WGM_EV_INTENT, u->ev.e[0].kind);
    TEST_ASSERT_EQUAL_INT64(NOW_MS + WGM_DEBOUNCE_MS, u->g.slot[WGM_T_SP].debounce_end_ms);
    TEST_ASSERT_TRUE(put(u, WGM_T_SP, 220, NOW_MS + 1500));
    TEST_ASSERT_EQUAL_UINT16(220, u->g.slot[WGM_T_SP].value);
    TEST_ASSERT_EQUAL_INT64(NOW_MS + 1500 + WGM_DEBOUNCE_MS, u->g.slot[WGM_T_SP].debounce_end_ms);
    TEST_ASSERT_EQUAL_INT64(NOW_MS, u->g.slot[WGM_T_SP].first_ms);   /* the 60 s expiry counts from the first fill */
    TEST_ASSERT_EQUAL_UINT16(210, u->g.slot[WGM_T_SP].base_a);       /* baseline kept from the first fill */
}

TEST_CASE("write_guard_matter intent: baselines come from the model at the first fill", "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    TEST_ASSERT_TRUE(put(u, WGM_T_MODE, WGM_MODE_OFF, NOW_MS));
    TEST_ASSERT_EQUAL_UINT16(0, u->g.slot[WGM_T_MODE].base_a);   /* 201 bit 7 */
    TEST_ASSERT_EQUAL_UINT16(3, u->g.slot[WGM_T_MODE].base_b);   /* 233 */
    TEST_ASSERT_TRUE(put(u, WGM_T_FAN, WGM_FAN_HIGH, NOW_MS));
    TEST_ASSERT_EQUAL_UINT16(0, u->g.slot[WGM_T_FAN].base_a);    /* 201 bits 0-2 */
    TEST_ASSERT_TRUE(u->g.slot[WGM_T_FAN].fill_order > u->g.slot[WGM_T_MODE].fill_order);
}

TEST_CASE("write_guard_matter status and may_transmit", "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    TEST_ASSERT_TRUE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS));
    u->g.have_write = true;
    u->g.last_write_ms = NOW_MS;
    TEST_ASSERT_FALSE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS + WGM_FC06_SPACING_MS - 1));
    TEST_ASSERT_TRUE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS + WGM_FC06_SPACING_MS));
    u->g.run.phase = WGM_PH_SETTLE;
    TEST_ASSERT_FALSE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS + 10 * WGM_FC06_SPACING_MS));
    wgm_status_t st;
    write_guard_matter_get_status(&u->g, NOW_MS, &st);
    TEST_ASSERT_TRUE(st.settling);
    u->g.run.phase = WGM_PH_IDLE;
    u->g.latched = true;
    TEST_ASSERT_FALSE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS + 10 * WGM_FC06_SPACING_MS));
    u->g.latched = false;
    poll_sched_stop(&u->sched);
    TEST_ASSERT_FALSE(write_guard_matter_may_transmit(&u->g, &u->sched, NOW_MS + 10 * WGM_FC06_SPACING_MS));
}

TEST_CASE("write_guard_matter status: counters live in fixed hour and day buckets", "[write_guard_matter]")
{
    unit_t *u = &g_unit;
    unit_init(u);
    u->g.hour_bucket = 1;
    u->g.hour_count = 7;
    u->g.day_bucket = 0;
    u->g.day_count = 9;
    wgm_status_t st;
    write_guard_matter_get_status(&u->g, 3600000 + 5, &st);   /* hour bucket 1, day bucket 0 */
    TEST_ASSERT_EQUAL_UINT16(7, st.hour_count);
    TEST_ASSERT_EQUAL_UINT16(9, st.day_count);
    write_guard_matter_get_status(&u->g, 2 * 3600000, &st);   /* next hour bucket */
    TEST_ASSERT_EQUAL_UINT16(0, st.hour_count);
    TEST_ASSERT_EQUAL_UINT16(9, st.day_count);
    write_guard_matter_get_status(&u->g, 86400000, &st);      /* next day bucket */
    TEST_ASSERT_EQUAL_UINT16(0, st.day_count);
}
