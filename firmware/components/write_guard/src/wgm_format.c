/* wgm_format.c - the W and A log lines of the Matter write policy (spec 021a MW12; pure C99).
 * Format (t in ms, hhhh = 4-digit lowercase hex, registers 3-digit decimal as in the T lines):
 *   W <t> INTENT sp <raw>|mode off|heat|cool|fan auto|low|high
 *   W <t> REJECT <sp|mode|fan> <health|latched|web_flag <n>|stale <reg>|limit <lo>-<hi>|undefined_mode|
 *                               standby|cap_hour|cap_day|expired>
 *   W <t> DROP <reg> local <hhhh>           W <t> SKIP <reg> unchanged <hhhh>
 *   W <t> ABORTED <reg> <pre_<RES>|addr|health>
 *   W <t> DONE <reg> <old> -> <new> hour <n> day <n>
 *   W <t> SETTLE <reg> <write_<RES>|verify_<RES>|mismatch <hhhh>>
 *   W <t> LANDED <reg> <hhhh> after <ms>    W <t> SUPERSEDED <reg> <hhhh>
 *   W <t> FAIL <reg> <not_landed <hhhh>|unverified|write_EXC <code>> failures <k>/3
 *   A <t> LATCHED failures <k>
 */

#include "write_guard_matter.h"
#include <stdio.h>
#include "txn_log.h"

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))

/* Indexed by the enum values; the order is part of the format. */
static const char *const TARGET_NAMES[] = { "sp", "mode", "fan" };
static const char *const MODE_NAMES[] = { "off", "heat", "cool" };
static const char *const FAN_NAMES[] = { "auto", "low", "high" };
static const char *const REJECT_NAMES[] = { "invalid", "health", "latched", "web_flag", "stale", "limit",
                                            "undefined_mode", "standby", "cap_hour", "cap_day", "expired" };

static int format_intent_value(char *buf, size_t n, const wgm_intent_t *in)
{
    switch (in->target) {
    case WGM_T_SP:   return snprintf(buf, n, "sp %u", (unsigned)in->value);
    case WGM_T_MODE: return in->value < COUNT_OF(MODE_NAMES) ? snprintf(buf, n, "mode %s", MODE_NAMES[in->value]) : -1;
    case WGM_T_FAN:  return in->value < COUNT_OF(FAN_NAMES) ? snprintf(buf, n, "fan %s", FAN_NAMES[in->value]) : -1;
    case WGM_T_COUNT: break;
    }
    return -1;
}

static int format_reject_detail(char *buf, size_t n, const wgm_reject_info_t *r)
{
    switch (r->reason) {
    case WGM_REJ_STALE:    return snprintf(buf, n, " %03u", (unsigned)r->detail);
    case WGM_REJ_WEB_FLAG: return snprintf(buf, n, " %u", (unsigned)r->detail);
    case WGM_REJ_LIMIT:    return snprintf(buf, n, " %u-%u", (unsigned)r->lo, (unsigned)r->hi);
    default:               return snprintf(buf, n, "%s", "");
    }
}

static int format_abort(char *buf, size_t n, const wgm_event_t *e)
{
    switch (e->abort) {
    case WGM_ABORT_PRE:    return snprintf(buf, n, "pre_%s", txn_log_res_name(e->res));
    case WGM_ABORT_ADDR:   return snprintf(buf, n, "addr");
    case WGM_ABORT_HEALTH: return snprintf(buf, n, "health");
    }
    return -1;
}

static int format_settle_cause(char *buf, size_t n, const wgm_event_t *e)
{
    switch (e->settle) {
    case WGM_SETTLE_WRITE:    return snprintf(buf, n, "write_%s", txn_log_res_name(e->res));
    case WGM_SETTLE_VERIFY:   return snprintf(buf, n, "verify_%s", txn_log_res_name(e->res));
    case WGM_SETTLE_MISMATCH: return snprintf(buf, n, "mismatch %04x", (unsigned)e->new_raw);
    }
    return -1;
}

static int format_fail_detail(char *buf, size_t n, const wgm_event_t *e)
{
    switch (e->fail) {
    case WGM_FAIL_NOT_LANDED: return snprintf(buf, n, "not_landed %04x", (unsigned)e->new_raw);
    case WGM_FAIL_UNVERIFIED: return snprintf(buf, n, "unverified");
    case WGM_FAIL_WRITE_EXC:  return snprintf(buf, n, "write_EXC %u", (unsigned)e->exc);
    }
    return -1;
}

/* Lines with a variable middle part build it in a small scratch buffer first. */
#define PART_MAX 48

static int format_line(char *buf, size_t n, const wgm_event_t *e)
{
    char part[PART_MAX];
    long long t = (long long)e->t_ms;
    unsigned reg = (unsigned)e->reg;
    switch (e->kind) {
    case WGM_EV_INTENT:
        return format_intent_value(part, sizeof(part), &e->intent) < 0 ? -1
               : snprintf(buf, n, "W %lld INTENT %s", t, part);
    case WGM_EV_REJECT: {
        char detail[PART_MAX];
        if ((unsigned)e->intent.target >= WGM_T_COUNT || (unsigned)e->reject.reason >= COUNT_OF(REJECT_NAMES) ||
            format_reject_detail(detail, sizeof(detail), &e->reject) < 0) {
            return -1;
        }
        return snprintf(buf, n, "W %lld REJECT %s %s%s", t, TARGET_NAMES[e->intent.target],
                        REJECT_NAMES[e->reject.reason], detail);
    }
    case WGM_EV_DROP:
        return snprintf(buf, n, "W %lld DROP %03u local %04x", t, reg, (unsigned)e->new_raw);
    case WGM_EV_SKIP:
        return snprintf(buf, n, "W %lld SKIP %03u unchanged %04x", t, reg, (unsigned)e->old_raw);
    case WGM_EV_ABORTED:
        return format_abort(part, sizeof(part), e) < 0 ? -1 : snprintf(buf, n, "W %lld ABORTED %03u %s", t, reg, part);
    case WGM_EV_DONE:
        return snprintf(buf, n, "W %lld DONE %03u %04x -> %04x hour %u day %u", t, reg, (unsigned)e->old_raw,
                        (unsigned)e->new_raw, (unsigned)e->hour, (unsigned)e->day);
    case WGM_EV_SETTLE:
        return format_settle_cause(part, sizeof(part), e) < 0 ? -1 : snprintf(buf, n, "W %lld SETTLE %03u %s", t, reg, part);
    case WGM_EV_LANDED:
        return snprintf(buf, n, "W %lld LANDED %03u %04x after %lld", t, reg, (unsigned)e->new_raw, (long long)e->after_ms);
    case WGM_EV_SUPERSEDED:
        return snprintf(buf, n, "W %lld SUPERSEDED %03u %04x", t, reg, (unsigned)e->new_raw);
    case WGM_EV_FAIL:
        return format_fail_detail(part, sizeof(part), e) < 0 ? -1
               : snprintf(buf, n, "W %lld FAIL %03u %s failures %u/%u", t, reg, part, (unsigned)e->failures,
                          (unsigned)WGM_MAX_FAILURES);
    case WGM_EV_LATCHED:
        return snprintf(buf, n, "A %lld LATCHED failures %u", t, (unsigned)e->failures);
    }
    return -1;
}

size_t write_guard_matter_format_event(char *buf, size_t n, const wgm_event_t *e)
{
    if (n == 0) {
        return 0;
    }
    int len = format_line(buf, n, e);
    if (len < 0 || (size_t)len >= n) {
        buf[0] = '\0';
        return 0;
    }
    return (size_t)len;
}
