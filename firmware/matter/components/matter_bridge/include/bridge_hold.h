#pragma once

/* bridge_hold.h - republish hold of the Matter bridge (task 021b R1; pure C99, no IDF).
 * After an accepted external write the attribute group keeps the optimistic value: the bridge does not push it
 * until its target is idle and the write's final outcome is in (the outcome counter changed), or, for a write the
 * bus side rejected without an outcome, until a short margin has passed; 150 s is the backstop. The released group is then pushed forcibly from the bus mapping, even if that equals the last pushed value, because
 * the attribute holds the optimistic one. A group is the policy target: 0 setpoints, 1 SystemMode, 2 fan. */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BRIDGE_HOLD_GROUPS 3
#define BRIDGE_HOLD_MAX_MS 150000        /* backstop: debounce 2 s + spacing 15 s + settle 25 s, several queued writes */
#define BRIDGE_HOLD_IDLE_MARGIN_MS 2000  /* the intent needs time to reach bus_task before "not pending" means "done" */

typedef struct {
    bool active;
    uint32_t outcome_seq;   /* the counter when the hold started */
    int64_t start_ms;
} bridge_hold_slot_t;

typedef struct {
    bridge_hold_slot_t slot[BRIDGE_HOLD_GROUPS];
} bridge_hold_t;

void bridge_hold_init(bridge_hold_t *h);

/* Starts (or restarts) the hold of a group; group >= BRIDGE_HOLD_GROUPS is ignored. */
void bridge_hold_start(bridge_hold_t *h, unsigned group, uint32_t outcome_seq, int64_t now_ms);

/* Ends the holds of the groups that are not pending (pending_mask, 1u << group: queued or running in bus_task)
 * and whose counter differs from the recorded one or that ran BRIDGE_HOLD_IDLE_MARGIN_MS, and every hold that ran
 * BRIDGE_HOLD_MAX_MS. outcome_seq has BRIDGE_HOLD_GROUPS entries. Returns the groups released by this call as a mask (1u << group). */
uint32_t bridge_hold_update(bridge_hold_t *h, const uint32_t *outcome_seq, uint32_t pending_mask, int64_t now_ms);

/* Groups still held, as a mask (1u << group). */
uint32_t bridge_hold_active(const bridge_hold_t *h);

#ifdef __cplusplus
}
#endif
