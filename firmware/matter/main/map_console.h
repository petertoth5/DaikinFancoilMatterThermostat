#pragma once

/* map_console.h - `map show`: the current EP1/EP2 mapping and its flags, from a fresh snapshot (task 020).
 * Works with either register source; the snapshot getter is injected. */

#include <stdint.h>

#include <esp_err.h>

#include "mapping.h"
#include "reg_model.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*map_console_snapshot_fn_t)(reg_model_t *out, int64_t *now_ms);

/** Prints the EP1 lines of a mapping result; shared with `sim show`. */
void map_console_print_thermostat(const map_thermostat_t *t);

/** Registers `map show` (after the REPL is created, before it starts). */
esp_err_t map_console_register(map_console_snapshot_fn_t get_snapshot);

#ifdef __cplusplus
}
#endif
