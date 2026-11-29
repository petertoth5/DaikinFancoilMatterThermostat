/* test_bus_mwrite_gate.c - host Unity tests for the pure decisions of the Matter-image FC06 adapter (spec 021b). */

#include "unity.h"
#include "bus_mwrite_gate.h"

#define T0 100000
#define ADDR 1
#define REG_SP_RAW 231
#define VALUE 215

static struct { unsigned calls; uint8_t addr; uint16_t reg, value; ps_res_t result; } s_tx;

static ps_res_t fake_tx(uint8_t addr, uint16_t reg, uint16_t value, uint8_t *exc)
{
    (void)exc;
    s_tx.calls++;
    s_tx.addr = addr;
    s_tx.reg = reg;
    s_tx.value = value;
    return s_tx.result;
}

static ps_res_t write_at(mwrite_gate_t *gate, bool online, int64_t now_ms)
{
    uint8_t exc = 0;
    return mwrite_gate_write(gate, online, now_ms, fake_tx, ADDR, REG_SP_RAW, VALUE, &exc);
}

static mwrite_gate_t fresh_gate(void)
{
    s_tx.calls = 0;
    s_tx.result = PS_RES_OK;
    return (mwrite_gate_t){ .tx_allowed = true };
}

TEST_CASE("gate: an allowed write reaches tx once with its arguments and consumes the permission", "[bus_mwrite_gate]")
{
    mwrite_gate_t gate = fresh_gate();
    TEST_ASSERT_EQUAL_INT(PS_RES_OK, write_at(&gate, true, T0));
    TEST_ASSERT_EQUAL_UINT(1, s_tx.calls);
    TEST_ASSERT_EQUAL_UINT8(ADDR, s_tx.addr);
    TEST_ASSERT_EQUAL_UINT16(REG_SP_RAW, s_tx.reg);
    TEST_ASSERT_EQUAL_UINT16(VALUE, s_tx.value);
    TEST_ASSERT_FALSE(gate.tx_allowed);
    TEST_ASSERT_EQUAL_INT64(T0, gate.last_tx_ms);
    gate.tx_allowed = false;
    TEST_ASSERT_EQUAL_INT(PS_RES_ERROR, write_at(&gate, true, T0 + 2 * WGM_FC06_SPACING_MS));
    TEST_ASSERT_EQUAL_UINT(1, s_tx.calls);   /* no second frame on the same permission */
}

TEST_CASE("gate: tx result is passed through", "[bus_mwrite_gate]")
{
    mwrite_gate_t gate = fresh_gate();
    s_tx.result = PS_RES_EXCEPTION;
    TEST_ASSERT_EQUAL_INT(PS_RES_EXCEPTION, write_at(&gate, true, T0));
}

TEST_CASE("gate: no step permission refuses without calling tx", "[bus_mwrite_gate]")
{
    mwrite_gate_t gate = fresh_gate();
    gate.tx_allowed = false;
    TEST_ASSERT_EQUAL_INT(PS_RES_ERROR, write_at(&gate, true, T0));
    TEST_ASSERT_EQUAL_UINT(0, s_tx.calls);
    TEST_ASSERT_FALSE(gate.have_tx);
}

TEST_CASE("gate: a bus that is not online refuses without calling tx", "[bus_mwrite_gate]")
{
    mwrite_gate_t gate = fresh_gate();
    TEST_ASSERT_EQUAL_INT(PS_RES_ERROR, write_at(&gate, false, T0));
    TEST_ASSERT_EQUAL_UINT(0, s_tx.calls);
    TEST_ASSERT_TRUE(gate.tx_allowed);   /* a refusal does not consume the permission nor start the spacing */
    TEST_ASSERT_FALSE(gate.have_tx);
}

TEST_CASE("gate: its own 15 s spacing refuses even with step permission, boundary exact", "[bus_mwrite_gate]")
{
    mwrite_gate_t gate = fresh_gate();
    TEST_ASSERT_EQUAL_INT(PS_RES_OK, write_at(&gate, true, T0));
    gate.tx_allowed = true;
    TEST_ASSERT_EQUAL_INT(PS_RES_ERROR, write_at(&gate, true, T0));
    TEST_ASSERT_EQUAL_INT(PS_RES_ERROR, write_at(&gate, true, T0 + WGM_FC06_SPACING_MS - 1));
    TEST_ASSERT_EQUAL_UINT(1, s_tx.calls);
    TEST_ASSERT_EQUAL_INT64(T0, gate.last_tx_ms);   /* refusals do not move the spacing reference */
    TEST_ASSERT_EQUAL_INT(PS_RES_OK, write_at(&gate, true, T0 + WGM_FC06_SPACING_MS));
    TEST_ASSERT_EQUAL_UINT(2, s_tx.calls);
    TEST_ASSERT_EQUAL_INT64(T0 + WGM_FC06_SPACING_MS, gate.last_tx_ms);   /* the time passed in is the reference */
}

TEST_CASE("gate: bus event reasons map to the policy events, anything else reads as LINK", "[bus_mwrite_gate]")
{
    TEST_ASSERT_EQUAL_INT(WGM_BUS_POLL_OFF, mwrite_bus_event_of(WG_DISARM_POLL_OFF));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_SILENCE, mwrite_bus_event_of(WG_DISARM_SILENCE));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_ADDR, mwrite_bus_event_of(WG_DISARM_ADDR));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_LATCHED, mwrite_bus_event_of(WG_DISARM_LATCHED));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_LINK, mwrite_bus_event_of(WG_DISARM_LINK));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_LINK, mwrite_bus_event_of(WG_DISARM_USER));
    TEST_ASSERT_EQUAL_INT(WGM_BUS_LINK, mwrite_bus_event_of((wg_reason_t)99));
}

TEST_CASE("status: a running target is pending, an idle run adds nothing, other targets are untouched", "[bus_mwrite_gate]")
{
    wgm_status_t st = {0};
    st.target[WGM_T_SP].pending = true;   /* a slot still queued stays pending */
    wgm_run_t run = { .phase = WGM_PH_IDLE, .target = WGM_T_FAN };
    mwrite_mark_run_pending(&run, &st);
    TEST_ASSERT_FALSE(st.target[WGM_T_FAN].pending);
    wgm_phase_t phases[] = { WGM_PH_PRE, WGM_PH_WRITE, WGM_PH_VERIFY, WGM_PH_SETTLE };
    for (size_t i = 0; i < sizeof(phases) / sizeof(phases[0]); i++) {
        st.target[WGM_T_FAN].pending = false;
        run.phase = phases[i];
        mwrite_mark_run_pending(&run, &st);
        TEST_ASSERT_TRUE(st.target[WGM_T_FAN].pending);
        TEST_ASSERT_FALSE(st.target[WGM_T_MODE].pending);
        TEST_ASSERT_TRUE(st.target[WGM_T_SP].pending);
    }
}
