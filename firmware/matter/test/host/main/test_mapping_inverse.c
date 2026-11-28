/* test_mapping_inverse.c - host Unity tests for the inverse mapping (task 021a part B, PR2-PR4). */

#include "unity.h"
#include "mapping.h"
#include "mapping_inverse.h"

static void assert_intent(mapinv_res_t res, const wgm_intent_t *in, wgm_target_t target, uint16_t value)
{
    TEST_ASSERT_EQUAL(MAPINV_OK, res);
    TEST_ASSERT_EQUAL(target, in->target);
    TEST_ASSERT_EQUAL_UINT16(value, in->value);
}

static void assert_setpoint(int16_t centi, uint16_t raw)
{
    wgm_intent_t in = {0};
    assert_intent(mapping_inverse_setpoint(centi, &in), &in, WGM_T_SP, raw);
}

static void assert_setpoint_rejected(int16_t centi)
{
    wgm_intent_t in = {WGM_T_COUNT, 0xFFFF};
    TEST_ASSERT_EQUAL(MAPINV_REJ_RANGE, mapping_inverse_setpoint(centi, &in));
    TEST_ASSERT_EQUAL(WGM_T_COUNT, in.target);   /* untouched on a reject */
}

TEST_CASE("setpoint rounds to the nearest 0.5 degC, quarters up", "[mapping_inverse]")
{
    assert_setpoint(2200, 220);
    assert_setpoint(2224, 220);
    assert_setpoint(2225, 225);
    assert_setpoint(2250, 225);
    assert_setpoint(2274, 225);
    assert_setpoint(2275, 230);
    assert_setpoint(2299, 230);
}

TEST_CASE("setpoint bounds 5.00 and 40.00 accepted, outside rejected", "[mapping_inverse]")
{
    assert_setpoint(500, 50);
    assert_setpoint(4000, 400);
    assert_setpoint(3999, 400);
    assert_setpoint_rejected(499);
    assert_setpoint_rejected(4001);
    assert_setpoint_rejected(0);
    assert_setpoint_rejected(-1);
    assert_setpoint_rejected(INT16_MAX);
    assert_setpoint_rejected(INT16_MIN);
}

TEST_CASE("every accepted setpoint is a multiple of 5 raw", "[mapping_inverse]")
{
    for (int centi = 500; centi <= 4000; centi++) {
        wgm_intent_t in;
        TEST_ASSERT_EQUAL(MAPINV_OK, mapping_inverse_setpoint((int16_t)centi, &in));
        TEST_ASSERT_EQUAL_UINT16(0, in.value % 5);
    }
}

TEST_CASE("SystemMode Off, Cool, Heat map; everything else is rejected", "[mapping_inverse]")
{
    wgm_intent_t in;
    assert_intent(mapping_inverse_system_mode(0, &in), &in, WGM_T_MODE, WGM_MODE_OFF);
    assert_intent(mapping_inverse_system_mode(3, &in), &in, WGM_T_MODE, WGM_MODE_COOL);
    assert_intent(mapping_inverse_system_mode(4, &in), &in, WGM_T_MODE, WGM_MODE_HEAT);
    const uint8_t rejected[] = {1, 2, 5, 6, 7, 8, 255};   /* Auto 1, Precooling 5, FanOnly 7, Dry 8, ... */
    for (size_t i = 0; i < sizeof(rejected); i++) {
        TEST_ASSERT_EQUAL(MAPINV_REJ_SYSTEM_MODE, mapping_inverse_system_mode(rejected[i], &in));
    }
}

TEST_CASE("FanMode Low, High, Auto map; Off, Medium, On, Smart, unknown are rejected", "[mapping_inverse]")
{
    wgm_intent_t in;
    assert_intent(mapping_inverse_fan_mode(MAP_FANMODE_LOW, &in), &in, WGM_T_FAN, WGM_FAN_LOW);
    assert_intent(mapping_inverse_fan_mode(MAP_FANMODE_HIGH, &in), &in, WGM_T_FAN, WGM_FAN_HIGH);
    assert_intent(mapping_inverse_fan_mode(MAP_FANMODE_AUTO, &in), &in, WGM_T_FAN, WGM_FAN_AUTO);
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_OFF, mapping_inverse_fan_mode(MAP_FANMODE_OFF, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_MODE, mapping_inverse_fan_mode(MAP_FANMODE_MEDIUM, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_MODE, mapping_inverse_fan_mode(MAP_FANMODE_ON, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_MODE, mapping_inverse_fan_mode(MAP_FANMODE_SMART, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_MODE, mapping_inverse_fan_mode(7, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_MODE, mapping_inverse_fan_mode(255, &in));
}

TEST_CASE("PercentSetting 1-75 Low, 76-100 High, 0 fan_off, null and above 100 percent", "[mapping_inverse]")
{
    wgm_intent_t in;
    assert_intent(mapping_inverse_percent(false, 1, &in), &in, WGM_T_FAN, WGM_FAN_LOW);
    assert_intent(mapping_inverse_percent(false, 50, &in), &in, WGM_T_FAN, WGM_FAN_LOW);
    assert_intent(mapping_inverse_percent(false, 75, &in), &in, WGM_T_FAN, WGM_FAN_LOW);
    assert_intent(mapping_inverse_percent(false, 76, &in), &in, WGM_T_FAN, WGM_FAN_HIGH);
    assert_intent(mapping_inverse_percent(false, 100, &in), &in, WGM_T_FAN, WGM_FAN_HIGH);
    TEST_ASSERT_EQUAL(MAPINV_REJ_FAN_OFF, mapping_inverse_percent(false, 0, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_PERCENT, mapping_inverse_percent(true, 0, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_PERCENT, mapping_inverse_percent(true, 50, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_PERCENT, mapping_inverse_percent(false, 101, &in));
    TEST_ASSERT_EQUAL(MAPINV_REJ_PERCENT, mapping_inverse_percent(false, 255, &in));
}

TEST_CASE("every rejection has a log word", "[mapping_inverse]")
{
    TEST_ASSERT_EQUAL_STRING("range", mapping_inverse_reject_name(MAPINV_REJ_RANGE));
    TEST_ASSERT_EQUAL_STRING("system_mode", mapping_inverse_reject_name(MAPINV_REJ_SYSTEM_MODE));
    TEST_ASSERT_EQUAL_STRING("fan_off", mapping_inverse_reject_name(MAPINV_REJ_FAN_OFF));
    TEST_ASSERT_EQUAL_STRING("fan_mode", mapping_inverse_reject_name(MAPINV_REJ_FAN_MODE));
    TEST_ASSERT_EQUAL_STRING("percent", mapping_inverse_reject_name(MAPINV_REJ_PERCENT));
}
