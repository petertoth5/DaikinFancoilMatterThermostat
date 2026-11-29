#pragma once

/* write_guard_matter.h - policy for the Matter-driven register writes (spec 021a; pure C99, no IDF,
 * no hardware). Turns intents (setpoint, SystemMode, fan) into guarded FC06 sequences: no arming, D22
 * debounce and caps, >= 15 s between FC06 frames, no FC06 resend, verify-after-settle, local change
 * wins, latch after 3 consecutive failures. The FC06 itself goes out through the injected wg_write_fn.
 * The console policy (write_guard.h) is separate and unchanged; its env and write function are reused.
 *
 * Time is int64_t ms from the injected clock. Every public function that takes a wgm_events_t resets it
 * first and fills it with the W/A log events of that call; write_guard_matter_format_event prints one.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "poll_sched.h"
#include "reg_model.h"
#include "write_guard.h"

/* ------------------------------------------------------------ constants (V1-V3, D22) */
#define WGM_DEBOUNCE_MS       2000
#define WGM_FC06_SPACING_MS   15000   /* between the starts of two FC06 frames, all registers */
#define WGM_SETTLE_MS         15000   /* first settle read, from the start of the WRITE */
#define WGM_SETTLE_READS      3
#define WGM_SETTLE_STEP_MS    5000
#define WGM_CAP_HOUR          60
#define WGM_CAP_DAY           500
#define WGM_MAX_FAILURES      3
#define WGM_INTENT_EXPIRY_MS  60000

/* ------------------------------------------------------------ intents */
typedef enum { WGM_T_SP, WGM_T_MODE, WGM_T_FAN, WGM_T_COUNT } wgm_target_t;
typedef enum { WGM_MODE_OFF, WGM_MODE_HEAT, WGM_MODE_COOL } wgm_mode_t;
typedef enum { WGM_FAN_AUTO, WGM_FAN_LOW, WGM_FAN_HIGH } wgm_fan_t;

/* value: SP raw tenths (a multiple of 5), MODE a wgm_mode_t, FAN a wgm_fan_t. */
typedef struct { wgm_target_t target; uint16_t value; } wgm_intent_t;

/* ------------------------------------------------------------ check */
typedef enum {
    WGM_REJ_INVALID,         /* malformed intent: no log event */
    WGM_REJ_HEALTH, WGM_REJ_LATCHED, WGM_REJ_WEB_FLAG, WGM_REJ_STALE, WGM_REJ_LIMIT,
    WGM_REJ_UNDEFINED_MODE, WGM_REJ_STANDBY, WGM_REJ_CAP_HOUR, WGM_REJ_CAP_DAY, WGM_REJ_EXPIRED
} wgm_reject_t;

/* detail: web flag number or stale register; lo, hi: allowed raw range of a limit rejection. */
typedef struct { wgm_reject_t reason; uint16_t detail, lo, hi; } wgm_reject_info_t;

typedef enum {
    WGM_OUT_NONE, WGM_OUT_DONE, WGM_OUT_SKIP, WGM_OUT_LANDED, WGM_OUT_SUPERSEDED, WGM_OUT_DROPPED,
    WGM_OUT_REJECTED, WGM_OUT_ABORTED, WGM_OUT_FAILED
} wgm_outcome_t;

typedef struct {
    bool latched;
    uint8_t failures;
    uint16_t hour_count, day_count;   /* FC06 frames in the current fixed hour / day bucket */
    bool settling;
    struct { bool pending; uint32_t outcome_seq; wgm_outcome_t last_outcome; } target[WGM_T_COUNT];
} wgm_status_t;

/* ------------------------------------------------------------ events (MW12) */
typedef enum {
    WGM_EV_INTENT, WGM_EV_REJECT, WGM_EV_DROP, WGM_EV_SKIP, WGM_EV_ABORTED, WGM_EV_DONE, WGM_EV_SETTLE,
    WGM_EV_LANDED, WGM_EV_SUPERSEDED, WGM_EV_FAIL, WGM_EV_LATCHED
} wgm_ev_kind_t;

typedef enum { WGM_ABORT_PRE, WGM_ABORT_ADDR, WGM_ABORT_HEALTH } wgm_abort_t;
typedef enum { WGM_SETTLE_WRITE, WGM_SETTLE_VERIFY, WGM_SETTLE_MISMATCH } wgm_settle_cause_t;
typedef enum { WGM_FAIL_NOT_LANDED, WGM_FAIL_UNVERIFIED, WGM_FAIL_WRITE_EXC } wgm_fail_t;

typedef struct {
    wgm_ev_kind_t kind;
    int64_t t_ms;
    wgm_intent_t intent;            /* INTENT; REJECT: the target */
    wgm_reject_info_t reject;       /* REJECT */
    uint16_t reg;                   /* every kind below INTENT/REJECT/LATCHED */
    uint16_t old_raw, new_raw;      /* DONE old -> new; DROP, SKIP, SETTLE mismatch, LANDED, SUPERSEDED, FAIL not_landed: new_raw */
    uint16_t hour, day;             /* DONE */
    int64_t after_ms;               /* LANDED */
    wgm_abort_t abort;              /* ABORTED */
    wgm_settle_cause_t settle;      /* SETTLE */
    wgm_fail_t fail;                /* FAIL */
    ps_res_t res;                   /* ABORTED pre_<RES>, SETTLE write_/verify_<RES> */
    uint8_t exc;                    /* FAIL write_EXC <code> */
    uint8_t failures;               /* FAIL, LATCHED */
} wgm_event_t;

#define WGM_EVENTS_MAX 12
typedef struct { wgm_event_t e[WGM_EVENTS_MAX]; size_t n; } wgm_events_t;

/* ------------------------------------------------------------ state */
typedef enum { WGM_BUS_POLL_OFF, WGM_BUS_SILENCE, WGM_BUS_ADDR, WGM_BUS_LATCHED, WGM_BUS_LINK } wgm_bus_event_t;
typedef enum { WGM_PH_IDLE, WGM_PH_PRE, WGM_PH_WRITE, WGM_PH_VERIFY, WGM_PH_SETTLE } wgm_phase_t;

/* Defined here for static allocation; fields are private by convention. */
typedef struct {
    bool used;
    uint16_t value;
    uint8_t addr;                   /* slave address at fill */
    int64_t first_ms, debounce_end_ms;
    uint32_t fill_order;
    bool rebase;                    /* filled while this target ran: baseline is taken when the run ends */
    uint16_t base_a, base_b;        /* SP: 231; MODE: 201 bit 7 and 233; FAN: 201 bits 0-2 */
} wgm_slot_t;

typedef struct {
    wgm_phase_t phase;
    wgm_target_t target;
    uint16_t value;
    uint16_t base_a, base_b;
    uint8_t op, n_ops;              /* MODE Heat/Cool: op 0 = 233, op 1 = 201 */
    uint8_t addr;                   /* slave address of the PRE of this op */
    uint16_t reg, mask, want, base_field;
    uint16_t pre, new_raw;
    int64_t write_ms;
    uint8_t settle_reads;
    bool write_failed, write_exc;
    ps_res_t write_res;
    uint8_t exc;
} wgm_run_t;

typedef struct write_guard_matter {
    wgm_slot_t slot[WGM_T_COUNT];
    wgm_run_t run;
    uint32_t fill_counter;
    bool latched;
    uint8_t failures;
    bool have_write;
    int64_t last_write_ms;
    int64_t hour_bucket, day_bucket;
    uint16_t hour_count, day_count;
    uint32_t outcome_seq[WGM_T_COUNT];
    wgm_outcome_t last_outcome[WGM_T_COUNT];
} write_guard_matter_t;

/* ------------------------------------------------------------ API */
void write_guard_matter_init(write_guard_matter_t *g);

/* Pure check of an intent (MW2). 021b calls it in PRE_UPDATE. false: *why filled. */
bool write_guard_matter_check(const wgm_status_t *st, ps_health_t h, const reg_model_t *m,
                              const wgm_intent_t *in, int64_t now_ms, wgm_reject_info_t *why);

/* Whether a setpoint as requested, in 0.01 degC before the 0.5 degC rounding, lies inside the limits that
 * write_guard_matter_check applies to the rounded value (same registers and flags). Used by 021b to refuse a request
 * that only rounding would bring inside. Meaningful after the check accepted the intent (limits fresh). */
bool write_guard_matter_setpoint_centi_in_limits(const reg_model_t *m, int16_t centi);

/* Check, then fill or refill the slot of the target (newest wins, debounce restarts). true: accepted
 * (event INTENT). false: rejected (event REJECT), or malformed (no event). */
bool write_guard_matter_intent(write_guard_matter_t *g, const poll_sched_t *s, const reg_model_t *m,
                               const wgm_intent_t *in, int64_t now_ms, wgm_events_t *ev);

/* At most one transaction (*txn filled, true); otherwise delegates to poll_step and returns its result.
 * *wait_until_ms is written only when false is returned. */
bool write_guard_matter_step(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env,
                             ps_txn_t *txn, wgm_events_t *ev, int64_t *wait_until_ms);

/* 021b calls this before the action takes effect (MW8). */
void write_guard_matter_bus_event(write_guard_matter_t *g, wgm_bus_event_t e, int64_t now_ms, wgm_events_t *ev);

/* MW7: health ONLINE, not latched, no write settling, FC06 spacing elapsed. */
bool write_guard_matter_may_transmit(const write_guard_matter_t *g, const poll_sched_t *s, int64_t now_ms);

void write_guard_matter_get_status(const write_guard_matter_t *g, int64_t now_ms, wgm_status_t *out);

/* Format one event as its W or A log line (no trailing newline). Returns the length; 0 if n is too
 * small (buf is then NUL-terminated if n > 0) or the event is malformed. */
size_t write_guard_matter_format_event(char *buf, size_t n, const wgm_event_t *e);
