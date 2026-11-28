/* map_console.c - `map show` (task 020): the EP1/EP2 mapping of a fresh snapshot plus the console flags
 * (PR2/PR3). It keeps its own map_state_t, so "keep" values can differ from what the bridge published. */

#include "map_console.h"

#include <stdio.h>
#include <string.h>

#include <esp_console.h>

#include "mapping.h"

static map_console_snapshot_fn_t s_get_snapshot;
static map_state_t s_state;
static reg_model_t s_model;  /* static: too big for the console task stack; only the console task uses it */

static const char *mode_name(uint8_t mode)
{
    switch (mode) {
    case MAP_MODE_OFF: return "Off";
    case MAP_MODE_COOL: return "Cool";
    case MAP_MODE_HEAT: return "Heat";
    default: return "?";
    }
}

static const char *fan_mode_name(uint8_t mode)
{
    switch (mode) {
    case MAP_FANMODE_OFF: return "Off";
    case MAP_FANMODE_LOW: return "Low";
    case MAP_FANMODE_MEDIUM: return "Medium";
    case MAP_FANMODE_HIGH: return "High";
    case MAP_FANMODE_ON: return "On";
    case MAP_FANMODE_AUTO: return "Auto";
    case MAP_FANMODE_SMART: return "Smart";
    default: return "?";
    }
}

void map_console_print_thermostat(const map_thermostat_t *t)
{
    if (t->local_temp_valid) {
        printf("LocalTemperature %d\n", t->local_temp);
    } else {
        printf("LocalTemperature null\n");
    }
    printf("Setpoint heat=%d cool=%d observed=%d\n", t->heat_sp, t->cool_sp, t->sp_observed);
    printf("Limits heat=[%d,%d] cool=[%d,%d]\n", t->min_heat, t->max_heat, t->min_cool, t->max_cool);
    printf("SystemMode %s\n", mode_name(t->system_mode));
}

static void print_fan(const map_fan_t *f)
{
    printf("FanMode %s\n", fan_mode_name(f->fan_mode));
    if (f->pct_setting_valid) {
        printf("PercentSetting %u\n", f->pct_setting);
    } else {
        printf("PercentSetting null\n");
    }
    printf("PercentCurrent %u\n", f->pct_current);
}

static int cmd_map_show(void)
{
    int64_t now_ms = 0;
    s_get_snapshot(&s_model, &now_ms);
    map_thermostat_t t;
    map_fan_t f;
    mapping_thermostat(&s_state, &s_model, now_ms, &t);
    mapping_fan(&s_state, &s_model, now_ms, &f);
    map_console_print_thermostat(&t);
    print_fan(&f);
    printf("flags: sp_observed=%d season_auto=%d limits_conflict=%d fan_night=%d fan_undefined=%d\n", t.sp_observed,
           t.season_auto_flag, t.limits_conflict, f.night_flag, f.undefined_flag);
    return 0;
}

static int cmd_map(int argc, char **argv)
{
    if (argc != 2 || strcmp(argv[1], "show") != 0) {
        printf("usage: map show\n");
        return 1;
    }
    return cmd_map_show();
}

esp_err_t map_console_register(map_console_snapshot_fn_t get_snapshot)
{
    s_get_snapshot = get_snapshot;
    mapping_init(&s_state);
    const esp_console_cmd_t cmd = {
        .command = "map",
        .help = "map show: current EP1/EP2 mapping and flags from a fresh snapshot (own keep state; may differ from what the bridge published)",
        .hint = NULL,
        .func = cmd_map,
    };
    return esp_console_cmd_register(&cmd);
}
