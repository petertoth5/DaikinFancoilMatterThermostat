/* bridge_hold.c - see bridge_hold.h (task 021b). */

#include "bridge_hold.h"

void bridge_hold_init(bridge_hold_t *h)
{
    for (unsigned g = 0; g < BRIDGE_HOLD_GROUPS; g++) {
        h->slot[g] = (bridge_hold_slot_t){ .active = false, .outcome_seq = 0, .start_ms = 0 };
    }
}

void bridge_hold_start(bridge_hold_t *h, unsigned group, uint32_t outcome_seq, int64_t now_ms)
{
    if (group >= BRIDGE_HOLD_GROUPS) {
        return;
    }
    h->slot[group] = (bridge_hold_slot_t){ .active = true, .outcome_seq = outcome_seq, .start_ms = now_ms };
}

static bool slot_done(const bridge_hold_slot_t *slot, uint32_t outcome_seq, bool pending, int64_t now_ms)
{
    const int64_t age_ms = now_ms - slot->start_ms;
    if (age_ms >= BRIDGE_HOLD_MAX_MS) {
        return true;
    }
    return !pending && (outcome_seq != slot->outcome_seq || age_ms >= BRIDGE_HOLD_IDLE_MARGIN_MS);
}

uint32_t bridge_hold_update(bridge_hold_t *h, const uint32_t *outcome_seq, uint32_t pending_mask, int64_t now_ms)
{
    uint32_t released = 0;
    for (unsigned g = 0; g < BRIDGE_HOLD_GROUPS; g++) {
        bridge_hold_slot_t *slot = &h->slot[g];
        if (!slot->active) {
            continue;
        }
        if (slot_done(slot, outcome_seq[g], (pending_mask & (1u << g)) != 0u, now_ms)) {
            slot->active = false;
            released |= 1u << g;
        }
    }
    return released;
}

uint32_t bridge_hold_active(const bridge_hold_t *h)
{
    uint32_t active = 0;
    for (unsigned g = 0; g < BRIDGE_HOLD_GROUPS; g++) {
        if (h->slot[g].active) {
            active |= 1u << g;
        }
    }
    return active;
}
