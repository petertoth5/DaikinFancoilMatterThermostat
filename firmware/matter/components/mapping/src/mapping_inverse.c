/* mapping_inverse.c - see mapping_inverse.h (task 021a part B). */

#include "mapping_inverse.h"

#include "mapping.h"

#define CENTI_PER_HALF_DEGREE 50   /* the setpoint grid: 0.5 degC in 0.01 degC */
#define CENTI_PER_RAW_TENTH 10     /* register 231 unit: 0.1 degC */
#define PERCENT_LOW_MAX 75         /* PercentSetting 1-75 Low, 76-100 High (minor default) */
#define PERCENT_MAX 100

static mapinv_res_t make(wgm_intent_t *out, wgm_target_t target, uint16_t value)
{
    out->target = target;
    out->value = value;
    return MAPINV_OK;
}

mapinv_res_t mapping_inverse_setpoint(int16_t centi, wgm_intent_t *out)
{
    if (centi < MAP_ABS_MIN_CENTI || centi > MAP_ABS_MAX_CENTI) {
        return MAPINV_REJ_RANGE;
    }
    int32_t rounded = ((centi + CENTI_PER_HALF_DEGREE / 2) / CENTI_PER_HALF_DEGREE) * CENTI_PER_HALF_DEGREE;
    return make(out, WGM_T_SP, (uint16_t)(rounded / CENTI_PER_RAW_TENTH));
}

mapinv_res_t mapping_inverse_system_mode(uint8_t system_mode, wgm_intent_t *out)
{
    switch (system_mode) {
    case MAP_MODE_OFF:  return make(out, WGM_T_MODE, WGM_MODE_OFF);
    case MAP_MODE_HEAT: return make(out, WGM_T_MODE, WGM_MODE_HEAT);
    case MAP_MODE_COOL: return make(out, WGM_T_MODE, WGM_MODE_COOL);
    default:            return MAPINV_REJ_SYSTEM_MODE;
    }
}

mapinv_res_t mapping_inverse_fan_mode(uint8_t fan_mode, wgm_intent_t *out)
{
    switch (fan_mode) {
    case MAP_FANMODE_LOW:  return make(out, WGM_T_FAN, WGM_FAN_LOW);
    case MAP_FANMODE_HIGH: return make(out, WGM_T_FAN, WGM_FAN_HIGH);
    case MAP_FANMODE_AUTO: return make(out, WGM_T_FAN, WGM_FAN_AUTO);
    case MAP_FANMODE_OFF:  return MAPINV_REJ_FAN_OFF;
    default:               return MAPINV_REJ_FAN_MODE;
    }
}

mapinv_res_t mapping_inverse_percent(bool is_null, uint8_t percent, wgm_intent_t *out)
{
    if (is_null || percent > PERCENT_MAX) {
        return MAPINV_REJ_PERCENT;
    }
    if (percent == 0) {
        return MAPINV_REJ_FAN_OFF;
    }
    return make(out, WGM_T_FAN, percent <= PERCENT_LOW_MAX ? WGM_FAN_LOW : WGM_FAN_HIGH);
}

const char *mapping_inverse_reject_name(mapinv_res_t res)
{
    switch (res) {
    case MAPINV_OK:              return "ok";
    case MAPINV_REJ_RANGE:       return "range";
    case MAPINV_REJ_SYSTEM_MODE: return "system_mode";
    case MAPINV_REJ_FAN_OFF:     return "fan_off";
    case MAPINV_REJ_FAN_MODE:    return "fan_mode";
    case MAPINV_REJ_PERCENT:     return "percent";
    }
    return "?";
}
