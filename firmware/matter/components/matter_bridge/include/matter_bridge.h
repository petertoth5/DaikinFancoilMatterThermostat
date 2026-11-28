#pragma once

/* matter_bridge.h - feeds EP1 Thermostat attributes and the EP2 Fan Control values from a register-model snapshot
 * (tasks 016, 020).
 * The snapshot getter is the phase-2b seam: the simulation is replaced by the bus without touching this
 * component or mapping. The bridge knows neither the source nor any bus code. */

#include <cstdint>

#include <esp_err.h>
#include <esp_matter.h>

#include "bridge_hold.h"
#include "mapping.h"

extern "C" {
#include "reg_model.h"  // phase-1 pure C header without extern "C" guards
}

/* Copies the current register model and the time of the copy (same clock the model was fed with) into the outputs. */
typedef void (*bridge_snapshot_fn_t)(reg_model_t *out, int64_t *now_ms);

/* Own update of a Thermostat attribute on the bridge's endpoint, called in the Matter context only
 * (thermostat_ep_update_own lifts the write guard around it). Injected because main depends on this component. */
typedef esp_err_t (*bridge_update_fn_t)(uint32_t attribute_id, esp_matter_attr_val_t *val);

/* Own update of the EP2 Fan Control values, called in the Matter context only (fan_ep_apply). Injected like
 * bridge_update_fn_t: the Fan Control server cluster is driven directly, not through attribute updates. */
typedef esp_err_t (*bridge_fan_apply_fn_t)(const map_fan_t *fan);

/* Fills the final-outcome counters of the Matter write targets, indexed by bridge_hold group (setpoints, SystemMode,
 * fan), and the mask (1u << group) of the targets with a write queued or running. Optional (nullptr in the read-only image); called from the bridge cycle in the Matter context. */
typedef void (*bridge_outcomes_fn_t)(uint32_t outcome_seq[BRIDGE_HOLD_GROUPS], uint32_t *pending_mask);

/** Starts the republish hold of a group after an accepted external write (task 021b R1): the bridge does not push
 * the group until its target is idle and the outcome counter differs from outcome_seq (or the bus side dropped the
 * intent without an outcome: a short margin; 150 s backstop), then pushes it forcibly from the bus
 * mapping. Call in the Matter context only, after matter_bridge_start(). now_ms is the esp_timer ms clock. */
void matter_bridge_hold(unsigned group, uint32_t outcome_seq, int64_t now_ms);

/** Marks the three NONVOLATILE attributes of EP1 (thermostat_endpoint_id) for deferred persistence, schedules the
 * first cycle at once and then one cycle per second. Call after esp_matter::start() (needs the Matter work queue). */
esp_err_t matter_bridge_start(uint16_t thermostat_endpoint_id, bridge_snapshot_fn_t get_snapshot,
                              bridge_update_fn_t update_own, bridge_fan_apply_fn_t apply_fan,
                              bridge_outcomes_fn_t get_outcomes);
