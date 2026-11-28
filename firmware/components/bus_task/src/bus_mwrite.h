#pragma once

/* bus_mwrite.h - Matter-image glue between bus_task and the Matter write policy (spec 021b, CONFIG_DMT_MATTER_WRITE).
 * bus_task context only: these functions are not thread-safe. The event lines of every call go out through the
 * emit function given to bus_mwrite_init. */

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "mb_link.h"
#include "poll_sched.h"
#include "reg_model.h"
#include "write_guard.h"
#include "write_guard_matter.h"

typedef void (*bus_mwrite_emit_fn)(const char *line);

/* mb_link_res_t to ps_res_t; defined in bus_task.c and shared with the FC06 adapter. */
ps_res_t bus_task_map_result(mb_link_res_t r);

/* sched and model are the bus_task's own; link is the config given to mb_link_init. Call once, before the task
 * starts. */
esp_err_t bus_mwrite_init(poll_sched_t *sched, reg_model_t *model, const mb_link_config_t *link,
                          bus_mwrite_emit_fn emit);

/* Replaces poll_step: at most one transaction (true, *txn filled); the events of the step wait for
 * bus_mwrite_emit_events so that the T line of the transaction is printed first. */
bool bus_mwrite_step(const ps_env_t *env, ps_txn_t *txn, int64_t *wait_until_ms);
/* Prints the events of the last bus_mwrite_step; true if there were any. */
bool bus_mwrite_emit_events(void);

/* BT_CMD_MATTER_INTENT: target is a wgm_target_t, value the intent value. Out-of-range arguments are ignored. */
void bus_mwrite_intent(uint32_t target, uint32_t value, int64_t now_ms);

/* MW8: called before the action takes effect and also when nothing is pending. reason is the wg_reason_t of
 * the shared bus_task hooks. */
void bus_mwrite_bus_event(wg_reason_t reason, int64_t now_ms);

void bus_mwrite_get_status(int64_t now_ms, wgm_status_t *out);
