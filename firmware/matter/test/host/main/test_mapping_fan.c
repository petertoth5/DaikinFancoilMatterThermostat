/* test_mapping_fan.c - host Unity tests for mapping_fan and mapping_fan_changed (task 020, Design 8 table, B5). */

#include "unity.h"
#include "mapping.h"

#define T0 100000
#define STALE_FAST_MS 15000
#define STALE_SLOW_MS 180000

#define REG_PRG 201
#define PRG_STBY 0x0080

typedef struct {
    reg_model_t model;
    map_state_t state;
} fixture_t;

static void fixture_init(fixture_t *f)
{
    reg_model_init(&f->model, STALE_FAST_MS, STALE_SLOW_MS);
    mapping_init(&f->state);
}

static map_fan_t map_prg(fixture_t *f, uint16_t raw)
{
    TEST_ASSERT_EQUAL(0, reg_model_set_ok(&f->model, REG_PRG, raw, T0));
    map_fan_t out;
    mapping_fan(&f->state, &f->model, T0, &out);
    return out;
}

static void assert_fan(const map_fan_t *f, uint8_t mode, bool setting_valid, uint8_t setting, uint8_t current)
{
    TEST_ASSERT_EQUAL_UINT8(mode, f->fan_mode);
    TEST_ASSERT_EQUAL(setting_valid, f->pct_setting_valid);
    TEST_ASSERT_EQUAL_UINT8(setting, f->pct_setting);
    TEST_ASSERT_EQUAL_UINT8(current, f->pct_current);
}

TEST_CASE("fan constants are the Matter enum values", "[mapping_fan]")
{
    TEST_ASSERT_EQUAL_INT(0, MAP_FANMODE_OFF);
    TEST_ASSERT_EQUAL_INT(1, MAP_FANMODE_LOW);
    TEST_ASSERT_EQUAL_INT(2, MAP_FANMODE_MEDIUM);
    TEST_ASSERT_EQUAL_INT(3, MAP_FANMODE_HIGH);
    TEST_ASSERT_EQUAL_INT(4, MAP_FANMODE_ON);
    TEST_ASSERT_EQUAL_INT(5, MAP_FANMODE_AUTO);
    TEST_ASSERT_EQUAL_INT(6, MAP_FANMODE_SMART);
    TEST_ASSERT_EQUAL_INT(3, MAP_FAN_SEQ_OFF_LOW_HIGH_AUTO);
}

TEST_CASE("fan: initial value is Auto, null setting, 0 current, no flags", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_fan_t out;
    mapping_fan(&f.state, &f.model, T0, &out);   /* 201 never read */
    assert_fan(&out, MAP_FANMODE_AUTO, false, 0, 0);
    TEST_ASSERT_FALSE(out.night_flag);
    TEST_ASSERT_FALSE(out.undefined_flag);
}

TEST_CASE("fan: 201 bits 0-2 table rows with standby clear", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_fan_t out = map_prg(&f, 0x0000);
    assert_fan(&out, MAP_FANMODE_AUTO, false, 0, 50);   /* B5: nominal 50 */
    out = map_prg(&f, 0x0001);
    assert_fan(&out, MAP_FANMODE_LOW, true, 50, 50);
    TEST_ASSERT_FALSE(out.night_flag);
    out = map_prg(&f, 0x0003);
    assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
    out = map_prg(&f, 0x0002);
    assert_fan(&out, MAP_FANMODE_LOW, true, 50, 50);
    TEST_ASSERT_TRUE(out.night_flag);
    TEST_ASSERT_FALSE(out.undefined_flag);
}

TEST_CASE("fan: the night flag clears when the code changes", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_prg(&f, 0x0002);
    map_fan_t out = map_prg(&f, 0x0001);
    TEST_ASSERT_FALSE(out.night_flag);
}

TEST_CASE("fan: codes 4-7 keep the last value and raise undefined_flag", "[mapping_fan]")
{
    for (uint16_t code = 4; code <= 7; code++) {
        fixture_t f;
        fixture_init(&f);
        map_prg(&f, 0x0003);
        map_fan_t out = map_prg(&f, code);
        assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
        TEST_ASSERT_TRUE(out.undefined_flag);
        out = map_prg(&f, 0x0001);                  /* a defined code clears the flag */
        assert_fan(&out, MAP_FANMODE_LOW, true, 50, 50);
        TEST_ASSERT_FALSE(out.undefined_flag);
    }
}

TEST_CASE("fan: codes 4-7 before any defined code keep the initial value", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_fan_t out = map_prg(&f, 0x0004);
    assert_fan(&out, MAP_FANMODE_AUTO, false, 0, 0);
    TEST_ASSERT_TRUE(out.undefined_flag);
}

TEST_CASE("fan: standby reports Off 0 0 with every speed code (B5)", "[mapping_fan]")
{
    for (uint16_t code = 0; code <= 7; code++) {
        fixture_t f;
        fixture_init(&f);
        map_prg(&f, 0x0003);
        map_fan_t out = map_prg(&f, PRG_STBY | code);   /* 0x0083 is the value seen on site */
        assert_fan(&out, MAP_FANMODE_OFF, true, 0, 0);
        TEST_ASSERT_FALSE(out.night_flag);
        TEST_ASSERT_FALSE(out.undefined_flag);
    }
}

TEST_CASE("fan: leaving standby restores the speed code", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_prg(&f, PRG_STBY | 0x0003);
    map_fan_t out = map_prg(&f, 0x0003);
    assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
}

TEST_CASE("fan: stale, unsupported or timed-out 201 keeps the last value", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_prg(&f, 0x0003);
    map_fan_t out;
    mapping_fan(&f.state, &f.model, T0 + STALE_FAST_MS + 1, &out);   /* 201 is stale */
    assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
    reg_model_set_timeout(&f.model, REG_PRG, T0 + 1);
    mapping_fan(&f.state, &f.model, T0 + 1, &out);
    assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
    reg_model_set_unsupported(&f.model, REG_PRG, 2, T0 + 2);
    mapping_fan(&f.state, &f.model, T0 + 2, &out);
    assert_fan(&out, MAP_FANMODE_HIGH, true, 100, 100);
}

TEST_CASE("fan: stale 201 keeps the night flag of the kept value", "[mapping_fan]")
{
    fixture_t f;
    fixture_init(&f);
    map_prg(&f, 0x0002);
    map_fan_t out;
    mapping_fan(&f.state, &f.model, T0 + STALE_FAST_MS + 1, &out);
    TEST_ASSERT_TRUE(out.night_flag);
}

/* ------------------------------------------------------------------ mapping_fan_changed */

static map_fan_t base_fan(void)
{
    map_state_t st;
    mapping_init(&st);
    return st.kept_fan;
}

TEST_CASE("fan_changed: identical gives 0, first gives all bits", "[mapping_fan]")
{
    map_fan_t a = base_fan();
    map_fan_t b = base_fan();
    TEST_ASSERT_EQUAL_UINT32(0, mapping_fan_changed(&a, &b, false));
    TEST_ASSERT_EQUAL_UINT32(MAP_FCH_ALL, mapping_fan_changed(&a, &b, true));
}

TEST_CASE("fan_changed: each field has its own bit, flags set none", "[mapping_fan]")
{
    map_fan_t a = base_fan();
    map_fan_t b = base_fan();
    b.fan_mode = MAP_FANMODE_LOW;
    TEST_ASSERT_EQUAL_UINT32(MAP_FCH_MODE, mapping_fan_changed(&a, &b, false));
    b = base_fan();
    b.pct_setting_valid = true;                       /* null -> 0 */
    TEST_ASSERT_EQUAL_UINT32(MAP_FCH_PCT_SETTING, mapping_fan_changed(&a, &b, false));
    a.pct_setting_valid = b.pct_setting_valid = true;
    b.pct_setting = 50;
    TEST_ASSERT_EQUAL_UINT32(MAP_FCH_PCT_SETTING, mapping_fan_changed(&a, &b, false));
    b = a;
    b.pct_current = 50;
    TEST_ASSERT_EQUAL_UINT32(MAP_FCH_PCT_CURRENT, mapping_fan_changed(&a, &b, false));
    b = a;
    b.night_flag = true;
    b.undefined_flag = true;
    TEST_ASSERT_EQUAL_UINT32(0, mapping_fan_changed(&a, &b, false));
}

TEST_CASE("fan_changed: a null setting ignores a stale pct_setting value", "[mapping_fan]")
{
    map_fan_t a = base_fan();
    map_fan_t b = base_fan();
    b.pct_setting = 77;                               /* both null: the value is meaningless */
    TEST_ASSERT_EQUAL_UINT32(0, mapping_fan_changed(&a, &b, false));
}
