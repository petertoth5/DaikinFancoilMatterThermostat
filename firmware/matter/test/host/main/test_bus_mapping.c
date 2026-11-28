/* test_bus_mapping.c - host chain test of task 020: fake slave -> poll_step -> reg_model -> mapping_thermostat +
 * mapping_fan. Simulated time; the fake fails the running test for any request closer than the 100 ms gap, so the
 * gap rule is active in every scenario. Register values are the D.3 values of the wiki register-map where the
 * scenario needs them. */

#include "unity.h"
#include "daikin_regs.h"
#include "fake_slave.h"
#include "mapping.h"
#include "poll_sched.h"
#include "reg_model.h"

#define SLAVE_ADDR 1
#define GAP_MS 100
#define FAST_MS 5000
#define SLOW_MS 60000
#define RETRIES 1
#define OFFLINE_AFTER 5
#define PROBE_MS 30000
#define RESP_TIMEOUT_MS 500
#define STALE_FAST_MS (3 * FAST_MS)
#define STALE_SLOW_MS (3 * SLOW_MS)
#define SECOND_MS 1000
#define CYCLE_MS (70 * SECOND_MS)       /* longer than one slow period: every group has been read */

/* D.3 raw values (wiki register-map "First live values"). */
#define RAW_T1 180                      /* 18.0 degC */
#define RAW_SP 220                      /* 22.0 degC, registers 008 and 231 */
#define RAW_STAT 0x8802
#define RAW_SPL 160
#define RAW_SPH 280
#define RAW_SPL_W 200
#define RAW_SPH_W 240
#define RAW_MAN_WINTER 3
#define RAW_MAN_SUMMER 5
#define RAW_PRG_HIGH 0x0003             /* the site value 0x0083 has the standby bit; this is the same with it clear */
#define RAW_PRG_STANDBY_HIGH 0x0083

#define STAT_COOL 0x0001
#define STAT_HEAT 0x0002

static const ps_config_t k_cfg = {
    .addr = SLAVE_ADDR, .gap_ms = GAP_MS, .fast_ms = FAST_MS, .slow_ms = SLOW_MS,
    .offline_probe_ms = PROBE_MS, .retries = RETRIES, .offline_after = OFFLINE_AFTER,
};

typedef struct {
    fake_slave_t fake;
    int64_t clock_ms;
    poll_sched_t sched;
    reg_model_t model;
    map_state_t map;
    ps_env_t env;
} rig_t;

static rig_t g_rig;   /* static: the fake carries large journal and replay tables */

static void rig_init(rig_t *r)
{
    r->clock_ms = 0;
    fake_init(&r->fake, SLAVE_ADDR, &r->clock_ms, RESP_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_INT(0, poll_sched_init(&r->sched, &k_cfg));
    reg_model_init(&r->model, STALE_FAST_MS, STALE_SLOW_MS);
    mapping_init(&r->map);
    r->env = (ps_env_t){ .link = fake_link, .link_ctx = &r->fake, .clock = fake_clock, .clock_ctx = &r->fake };
}

/* 001 and 009 are not set: the fake answers them with exception 02, as the panel does (D.3). */
static void rig_set_d3_values(rig_t *r, uint16_t prg, uint16_t man, uint16_t stat)
{
    fake_set_reg(&r->fake, 0, RAW_T1, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 8, RAW_SP, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 104, stat, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 105, 0, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 201, prg, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 202, RAW_SPL, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 203, RAW_SPH, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 231, RAW_SP, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 233, man, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 245, RAW_SPL_W, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 246, RAW_SPH_W, FAKE_DEFAULT_LATENCY_MS);
    fake_set_reg(&r->fake, 247, 0, FAKE_DEFAULT_LATENCY_MS);
}

static void rig_run_until(rig_t *r, int64_t end_ms)
{
    while (r->clock_ms < end_ms) {
        ps_txn_t txn;
        int64_t wait_ms;
        if (poll_step(&r->sched, &r->model, &r->env, &txn, &wait_ms)) {
            fake_tag_last(&r->fake, txn.req.kind);
            continue;
        }
        int64_t target = wait_ms < end_ms ? wait_ms : end_ms;
        TEST_ASSERT_GREATER_THAN_INT64_MESSAGE(r->clock_ms, target, "scheduler made no progress");
        r->clock_ms = target;
    }
}

static void rig_start_and_run(rig_t *r, int64_t duration_ms)
{
    poll_sched_start(&r->sched, r->clock_ms);
    rig_run_until(r, r->clock_ms + duration_ms);
}

static map_thermostat_t map_thermostat_now(rig_t *r)
{
    map_thermostat_t t;
    mapping_thermostat(&r->map, &r->model, r->clock_ms, &t);
    return t;
}

static map_fan_t map_fan_now(rig_t *r)
{
    map_fan_t f;
    mapping_fan(&r->map, &r->model, r->clock_ms, &f);
    return f;
}

static size_t requests_to(const rig_t *r, uint16_t reg)
{
    const ps_txn_t *journal;
    size_t n = fake_journal(&r->fake, &journal);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        count += journal[i].req.reg == reg;
    }
    return count;
}

TEST_CASE("bus mapping: all registers answer with the D.3 values", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, CYCLE_MS);

    TEST_ASSERT_EQUAL_INT(PS_ONLINE, poll_sched_health(&r->sched));
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_TRUE(t.local_temp_valid);
    TEST_ASSERT_EQUAL_INT16(1800, t.local_temp);
    TEST_ASSERT_EQUAL_INT16(2200, t.heat_sp);
    TEST_ASSERT_EQUAL_INT16(2200, t.cool_sp);
    TEST_ASSERT_TRUE(t.sp_observed);
    TEST_ASSERT_EQUAL_INT16(1600, t.min_heat);   /* 247 = 0: 245/246 do not apply */
    TEST_ASSERT_EQUAL_INT16(2800, t.max_heat);
    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_HEAT, t.system_mode);
    TEST_ASSERT_FALSE(t.limits_conflict);
    TEST_ASSERT_FALSE(t.season_auto_flag);

    map_fan_t f = map_fan_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_FANMODE_HIGH, f.fan_mode);
    TEST_ASSERT_TRUE(f.pct_setting_valid);
    TEST_ASSERT_EQUAL_UINT8(100, f.pct_setting);
    TEST_ASSERT_EQUAL_UINT8(100, f.pct_current);
}

TEST_CASE("bus mapping: the standby value seen on site (201 = 0x0083) reports Off for thermostat and fan", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_STANDBY_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, CYCLE_MS);

    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_OFF, map_thermostat_now(r).system_mode);
    map_fan_t f = map_fan_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_FANMODE_OFF, f.fan_mode);
    TEST_ASSERT_EQUAL_UINT8(0, f.pct_setting);
    TEST_ASSERT_EQUAL_UINT8(0, f.pct_current);
}

TEST_CASE("bus mapping: dead slave goes OFFLINE, LocalTemperature null at 15 s, the rest is kept", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, CYCLE_MS);
    map_thermostat_now(r);                              /* the bridge maps every second: the kept values are primed */
    map_fan_now(r);
    int64_t dead_from = r->clock_ms;
    fake_set_dead(&r->fake, dead_from, dead_from + 600 * SECOND_MS);

    rm_entry_t t1;
    TEST_ASSERT_TRUE(reg_model_get(&r->model, 0, &t1));
    rig_run_until(r, t1.t_ok_ms + STALE_FAST_MS - SECOND_MS);   /* 14 s after the last good 000: still fresh */
    TEST_ASSERT_TRUE(map_thermostat_now(r).local_temp_valid);
    rig_run_until(r, t1.t_ok_ms + STALE_FAST_MS + SECOND_MS);   /* 16 s: null */
    TEST_ASSERT_FALSE(map_thermostat_now(r).local_temp_valid);

    rig_run_until(r, dead_from + 120 * SECOND_MS);
    TEST_ASSERT_EQUAL_INT(PS_OFFLINE, poll_sched_health(&r->sched));
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_FALSE(t.local_temp_valid);
    TEST_ASSERT_EQUAL_INT16(2200, t.heat_sp);           /* PR8: everything else is kept */
    TEST_ASSERT_EQUAL_INT16(1600, t.min_heat);
    TEST_ASSERT_EQUAL_INT16(2800, t.max_heat);
    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_HEAT, t.system_mode);
    map_fan_t f = map_fan_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_FANMODE_HIGH, f.fan_mode);
    TEST_ASSERT_EQUAL_UINT8(100, f.pct_current);
}

TEST_CASE("bus mapping: recovery after an outage restores LocalTemperature", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, CYCLE_MS);
    int64_t dead_from = r->clock_ms;
    fake_set_dead(&r->fake, dead_from, dead_from + 100 * SECOND_MS);
    rig_run_until(r, dead_from + 90 * SECOND_MS);
    TEST_ASSERT_EQUAL_INT(PS_OFFLINE, poll_sched_health(&r->sched));

    rig_run_until(r, dead_from + 200 * SECOND_MS);      /* next OFFLINE probe (30 s) finds the slave again */
    TEST_ASSERT_NOT_EQUAL_INT(PS_OFFLINE, poll_sched_health(&r->sched));
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_TRUE(t.local_temp_valid);
    TEST_ASSERT_EQUAL_INT16(1800, t.local_temp);
}

TEST_CASE("bus mapping: exception 02 on the HEALTH probe of 000 is a failed read, not an unsupported register (U5)", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, CYCLE_MS);
    int64_t dead_from = r->clock_ms;
    fake_set_dead(&r->fake, dead_from, dead_from + 60 * SECOND_MS);
    rig_run_until(r, dead_from + 50 * SECOND_MS);
    TEST_ASSERT_EQUAL_INT(PS_OFFLINE, poll_sched_health(&r->sched));

    fake_set_exception(&r->fake, 0, 2);                 /* the slave is back, but answers 000 with exception 02 */
    while (poll_sched_health(&r->sched) == PS_OFFLINE) {
        TEST_ASSERT_TRUE(r->clock_ms < dead_from + 300 * SECOND_MS);
        rig_run_until(r, r->clock_ms + 1);              /* stops at the probe, before the next POLL of 000 */
    }
    TEST_ASSERT_EQUAL_INT(PS_ONLINE, poll_sched_health(&r->sched));   /* an exception proves the slave is alive */
    TEST_ASSERT_FALSE(map_thermostat_now(r).local_temp_valid);        /* but it is no temperature */

    fake_set_reg(&r->fake, 0, RAW_T1, FAKE_DEFAULT_LATENCY_MS);
    rig_run_until(r, r->clock_ms + 30 * SECOND_MS);
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_TRUE(t.local_temp_valid);               /* 000 was not marked unsupported: it is polled again */
    TEST_ASSERT_EQUAL_INT16(1800, t.local_temp);
}

TEST_CASE("bus mapping: 001 and 009 answer exception 02 once and are never polled again", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    rig_start_and_run(r, 3 * CYCLE_MS);
    TEST_ASSERT_EQUAL_UINT32(1, requests_to(r, 1));
    TEST_ASSERT_EQUAL_UINT32(1, requests_to(r, 9));
    TEST_ASSERT_TRUE(requests_to(r, 0) > 10);            /* the supported registers keep being polled */
}

TEST_CASE("bus mapping: 233 = 0 takes the mode from 104 bit 1 (Heat) or bit 0 (Cool)", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, 0, STAT_HEAT);
    rig_start_and_run(r, CYCLE_MS);
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_HEAT, t.system_mode);
    TEST_ASSERT_FALSE(t.season_auto_flag);

    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, 0, STAT_COOL);
    rig_start_and_run(r, CYCLE_MS);
    t = map_thermostat_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_COOL, t.system_mode);
    TEST_ASSERT_FALSE(t.season_auto_flag);
}

TEST_CASE("bus mapping: 233 = 0 with 104 both or neither keeps the last season and flags it", "[bus_mapping]")
{
    static const uint16_t unusable_stat[] = { STAT_HEAT | STAT_COOL, 0 };
    for (size_t i = 0; i < sizeof(unusable_stat) / sizeof(unusable_stat[0]); i++) {
        rig_t *r = &g_rig;
        rig_init(r);
        rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_SUMMER, RAW_STAT);   /* explicit summer first: last season Cool */
        rig_start_and_run(r, CYCLE_MS);
        TEST_ASSERT_EQUAL_UINT8(MAP_MODE_COOL, map_thermostat_now(r).system_mode);

        fake_set_reg(&r->fake, 233, 0, FAKE_DEFAULT_LATENCY_MS);
        fake_set_reg(&r->fake, 104, unusable_stat[i], FAKE_DEFAULT_LATENCY_MS);
        rig_run_until(r, r->clock_ms + 2 * FAST_MS);
        map_thermostat_t t = map_thermostat_now(r);
        TEST_ASSERT_EQUAL_UINT8(MAP_MODE_COOL, t.system_mode);
        TEST_ASSERT_TRUE(t.season_auto_flag);
    }
}

TEST_CASE("bus mapping: polling never started gives the null and default values", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    r->clock_ms = 10 * SECOND_MS;                        /* time passes, the scheduler is not started */
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_FALSE(t.local_temp_valid);
    TEST_ASSERT_EQUAL_INT16(2000, t.heat_sp);
    TEST_ASSERT_FALSE(t.sp_observed);
    TEST_ASSERT_EQUAL_INT16(MAP_ABS_MIN_CENTI, t.min_heat);
    TEST_ASSERT_EQUAL_INT16(MAP_ABS_MAX_CENTI, t.max_heat);
    TEST_ASSERT_EQUAL_UINT8(MAP_MODE_HEAT, t.system_mode);
    map_fan_t f = map_fan_now(r);
    TEST_ASSERT_EQUAL_UINT8(MAP_FANMODE_AUTO, f.fan_mode);
    TEST_ASSERT_FALSE(f.pct_setting_valid);
    TEST_ASSERT_EQUAL_UINT8(0, f.pct_current);
    TEST_ASSERT_EQUAL_UINT32(0, requests_to(r, 0) + requests_to(r, 201));   /* no request at all */
}

TEST_CASE("bus mapping: 247 bit 5 with 245/246 unsupported keeps the limits and flags the conflict (B6)", "[bus_mapping]")
{
    rig_t *r = &g_rig;
    rig_init(r);
    rig_set_d3_values(r, RAW_PRG_HIGH, RAW_MAN_WINTER, RAW_STAT);
    fake_set_reg(&r->fake, 247, 0x0020, FAKE_DEFAULT_LATENCY_MS);
    fake_set_exception(&r->fake, 245, 2);
    fake_set_exception(&r->fake, 246, 2);
    rig_start_and_run(r, CYCLE_MS);
    map_thermostat_t t = map_thermostat_now(r);
    TEST_ASSERT_TRUE(t.limits_conflict);
    TEST_ASSERT_EQUAL_INT16(MAP_ABS_MIN_CENTI, t.min_heat);   /* nothing usable was ever mapped */
    TEST_ASSERT_EQUAL_INT16(MAP_ABS_MAX_CENTI, t.max_heat);
}
