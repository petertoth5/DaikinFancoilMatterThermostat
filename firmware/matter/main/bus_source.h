#pragma once

/* bus_source.h - the Matter image's only door to the phase-1 bus stack (task 020, BUS image only).
 * Read only: no bus type is exposed here and nothing in this file sends to the bus from the Matter side. */

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>

#include "reg_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** First statement of app_main (OS5): puts the transceiver in receive before anything else runs.
 * The result is kept and handed to bus_task; a failure is fatal for the bus (006-b). */
void bus_source_hold_receive(void);

/** T4: false when the console would share the bus UART; the caller must then not start the bus. */
bool bus_source_console_ok(void);

/** Registers the `mb` console command (after the REPL exists, before it starts). */
esp_err_t bus_source_register_console(void);

/** Starts the silence check and polling (bus_task). Call once, only after everything that can fail is done. */
esp_err_t bus_source_start(void);

/** Snapshot getter for the Matter bridge (bridge_snapshot_fn_t): the register model of the last transaction and the
 * time of the copy on the esp_timer ms clock the model was fed with. Callable from the Matter task and the console
 * task (one lock around the shared buffer), only after bus_source_start(). */
void bus_source_snapshot(reg_model_t *out, int64_t *now_ms);

#ifdef __cplusplus
}
#endif
