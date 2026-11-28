#pragma once

/* mapping_inverse.h - Matter attribute values -> write intents (task 021a part B; pure C99, no IDF).
 * Inputs are the external Matter enum values (mapping.h MAP_*), outputs the intents of write_guard_matter.
 * A rejected value produces no intent; the reason is logged by the caller (021b). */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "write_guard_matter.h"  /* phase-1 pure C header without extern "C" guards */

typedef enum {
    MAPINV_OK,
    MAPINV_REJ_RANGE,        /* setpoint outside 5.00..40.00 degC (PR4) */
    MAPINV_REJ_SYSTEM_MODE,  /* SystemMode other than Off, Cool, Heat (PR2) */
    MAPINV_REJ_FAN_OFF,      /* FanMode Off / PercentSetting 0 (PR3) */
    MAPINV_REJ_FAN_MODE,     /* FanMode Medium, On, Smart or unknown */
    MAPINV_REJ_PERCENT       /* PercentSetting null or above 100 */
} mapinv_res_t;

/* Occupied heating or cooling setpoint in 0.01 degC to an SP intent, rounded to the nearest 0.5 degC with
 * quarters up (PR4). */
mapinv_res_t mapping_inverse_setpoint(int16_t centi, wgm_intent_t *out);

mapinv_res_t mapping_inverse_system_mode(uint8_t system_mode, wgm_intent_t *out);

/* fan_mode is a MAP_FANMODE_* value. */
mapinv_res_t mapping_inverse_fan_mode(uint8_t fan_mode, wgm_intent_t *out);

/* PercentSetting: 1-75 Low, 76-100 High. is_null = the attribute value null. */
mapinv_res_t mapping_inverse_percent(bool is_null, uint8_t percent, wgm_intent_t *out);

/* Short log word of a rejection ("range", "system_mode", "fan_off", "fan_mode", "percent"); "ok" for MAPINV_OK. */
const char *mapping_inverse_reject_name(mapinv_res_t res);

#ifdef __cplusplus
}
#endif
