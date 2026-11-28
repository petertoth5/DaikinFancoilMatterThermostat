#pragma once

/* bus_source.h - the Matter image's only door to the phase-1 bus stack (tasks 020, 021b, BUS image only).
 * No bus type is exposed here. The only way to the bus from the Matter side is a write intent (production image,
 * CONFIG_DMT_MATTER_WRITE), queued to bus_task and executed there by the write policy. */

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>

#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "reg_model.h"
#if CONFIG_DMT_MATTER_WRITE
#include "write_guard_matter.h"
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

#if CONFIG_DMT_MATTER_WRITE
/** Fresh copy of what an external write needs to be checked (one lock around the copy only): the register model,
 * the bus health, the write policy status and the time of the copy on the esp_timer ms clock. */
void bus_source_write_view(reg_model_t *model, ps_health_t *health, wgm_status_t *status, int64_t *now_ms);

/** Queues a write intent to bus_task; never blocks. ESP_ERR_TIMEOUT: the queue is full. */
esp_err_t bus_source_intent(const wgm_intent_t *intent);

/** The final-outcome counters of the three write targets, indexed by wgm_target_t, and the mask (1u << target) of
 * the targets with an intent queued or running (bridge_outcomes_fn_t). */
void bus_source_outcomes(uint32_t outcome_seq[WGM_T_COUNT], uint32_t *pending_mask);
#endif

#ifdef __cplusplus
}
#endif
