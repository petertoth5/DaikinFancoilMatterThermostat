/* test_bridge_hold.c - host Unity tests for the bridge republish hold (task 021b R1). */

#include "unity.h"
#include "bridge_hold.h"

#define T0 100000

enum { SP = 0, MODE = 1, FAN = 2 };

static void update_pending_expect(bridge_hold_t *h, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t pending,
                                  int64_t now_ms, uint32_t released)
{
    const uint32_t seq[BRIDGE_HOLD_GROUPS] = { s0, s1, s2 };
    TEST_ASSERT_EQUAL_HEX32(released, bridge_hold_update(h, seq, pending, now_ms));
}

static void update_expect(bridge_hold_t *h, uint32_t s0, uint32_t s1, uint32_t s2, int64_t now_ms, uint32_t released)
{
    update_pending_expect(h, s0, s1, s2, 0, now_ms, released);
}

TEST_CASE("no hold: nothing active, nothing released", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    TEST_ASSERT_EQUAL_HEX32(0, bridge_hold_active(&h));
    update_expect(&h, 5, 6, 7, T0, 0);
}

TEST_CASE("hold stays while the outcome counter is unchanged", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, SP, 4, T0);
    TEST_ASSERT_EQUAL_HEX32(1u << SP, bridge_hold_active(&h));
    update_expect(&h, 4, 0, 0, T0 + BRIDGE_HOLD_IDLE_MARGIN_MS - 1, 0);
    update_pending_expect(&h, 4, 0, 0, 1u << SP, T0 + BRIDGE_HOLD_MAX_MS - 1, 0);
    TEST_ASSERT_EQUAL_HEX32(1u << SP, bridge_hold_active(&h));
}

TEST_CASE("hold is released when the outcome counter changes, once", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, MODE, 9, T0);
    update_expect(&h, 0, 10, 0, T0 + 2000, 1u << MODE);
    TEST_ASSERT_EQUAL_HEX32(0, bridge_hold_active(&h));
    update_expect(&h, 0, 11, 0, T0 + 3000, 0);   /* forced push happens once */
}

TEST_CASE("hold is released at the cap without an outcome", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, FAN, 1, T0);
    update_pending_expect(&h, 0, 0, 1, 1u << FAN, T0 + BRIDGE_HOLD_MAX_MS - 1, 0);
    update_pending_expect(&h, 0, 0, 1, 1u << FAN, T0 + BRIDGE_HOLD_MAX_MS, 1u << FAN);   /* even while pending */
    TEST_ASSERT_EQUAL_HEX32(0, bridge_hold_active(&h));
}

TEST_CASE("holds of different groups are independent", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, SP, 1, T0);
    bridge_hold_start(&h, FAN, 2, T0 + 30000);
    TEST_ASSERT_EQUAL_HEX32((1u << SP) | (1u << FAN), bridge_hold_active(&h));
    update_pending_expect(&h, 1, 0, 3, 1u << SP, T0 + 31000, 1u << FAN);          /* fan outcome only */
    TEST_ASSERT_EQUAL_HEX32(1u << SP, bridge_hold_active(&h));
    update_pending_expect(&h, 1, 0, 3, 1u << SP, T0 + BRIDGE_HOLD_MAX_MS, 1u << SP); /* setpoint timed out */
    TEST_ASSERT_EQUAL_HEX32(0, bridge_hold_active(&h));
}

TEST_CASE("a new write restarts the cap of its group", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, SP, 1, T0);
    bridge_hold_start(&h, SP, 1, T0 + 40000);
    update_pending_expect(&h, 1, 0, 0, 1u << SP, T0 + 40000 + BRIDGE_HOLD_MAX_MS - 1, 0);
    update_pending_expect(&h, 1, 0, 0, 1u << SP, T0 + 40000 + BRIDGE_HOLD_MAX_MS, 1u << SP);
}

TEST_CASE("a group outside the table is ignored", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, BRIDGE_HOLD_GROUPS, 1, T0);
    TEST_ASSERT_EQUAL_HEX32(0, bridge_hold_active(&h));
}

TEST_CASE("a counter that wraps around still counts as a change", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, SP, UINT32_MAX, T0);
    update_expect(&h, 0, 0, 0, T0 + 1000, 1u << SP);   /* UINT32_MAX + 1 wraps to 0: a change */
}

TEST_CASE("a second write while the first runs does not release the hold", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, SP, 4, T0);
    bridge_hold_start(&h, SP, 4, T0 + 20000);   /* second write, same group: restarts the hold */
    /* the first run ends (counter 5) while the second is queued or running: pending keeps the hold */
    update_pending_expect(&h, 5, 0, 0, 1u << SP, T0 + 21000, 0);
    update_pending_expect(&h, 5, 0, 0, 1u << SP, T0 + 40000, 0);
    TEST_ASSERT_EQUAL_HEX32(1u << SP, bridge_hold_active(&h));
    update_pending_expect(&h, 6, 0, 0, 0, T0 + 41000, 1u << SP);   /* the second ended: released at once */
}

TEST_CASE("a write the bus side rejected without outcome is released after the margin", "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, MODE, 3, T0);
    update_pending_expect(&h, 0, 3, 0, 0, T0 + BRIDGE_HOLD_IDLE_MARGIN_MS - 1, 0);
    update_pending_expect(&h, 0, 3, 0, 0, T0 + BRIDGE_HOLD_IDLE_MARGIN_MS, 1u << MODE);
}

TEST_CASE("a queued or running target holds past the margin, an outcome change alone does not release it",
          "[bridge_hold]")
{
    bridge_hold_t h;
    bridge_hold_init(&h);
    bridge_hold_start(&h, FAN, 1, T0);
    update_pending_expect(&h, 0, 0, 1, 1u << FAN, T0 + 3 * BRIDGE_HOLD_IDLE_MARGIN_MS, 0);
    update_pending_expect(&h, 0, 0, 2, 1u << FAN, T0 + 4 * BRIDGE_HOLD_IDLE_MARGIN_MS, 0);
    update_pending_expect(&h, 0, 0, 2, 0, T0 + 5 * BRIDGE_HOLD_IDLE_MARGIN_MS, 1u << FAN);
}

TEST_CASE("the backstop is 150 s (R1) and the idle margin 2 s", "[bridge_hold]")
{
    TEST_ASSERT_EQUAL_INT(150000, BRIDGE_HOLD_MAX_MS);
    TEST_ASSERT_EQUAL_INT(2000, BRIDGE_HOLD_IDLE_MARGIN_MS);
}
