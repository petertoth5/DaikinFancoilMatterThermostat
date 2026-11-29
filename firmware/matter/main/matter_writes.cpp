#include "matter_writes.h"

#include <cinttypes>

#include <esp_log.h>

#include "bus_source.h"
#include "mapping.h"
#include "mapping_inverse.h"
#include "matter_bridge.h"

using namespace esp_matter;
using namespace chip::app::Clusters;

namespace {

const char *TAG = "matter_writes";

static_assert(WGM_T_COUNT == BRIDGE_HOLD_GROUPS, "one republish hold per write target");

// Static: the register model is too big for the Matter task stack. PRE_UPDATE callbacks run one at a time in the
// Matter context.
struct WriteView {
    reg_model_t model;
    ps_health_t health;
    wgm_status_t status;
    int64_t now_ms;
};
WriteView s_view;

esp_err_t reject(uint32_t attribute_id, const char *reason)
{
    ESP_LOGW(TAG, "rejected external write 0x%08" PRIX32 " %s", attribute_id, reason);
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t reject_by_check(uint32_t attribute_id, const wgm_intent_t &intent, const wgm_reject_info_t &why)
{
    char line[96];
    wgm_event_t event = {};
    event.kind = WGM_EV_REJECT;
    event.t_ms = s_view.now_ms;
    event.intent = intent;
    event.reject = why;
    if (write_guard_matter_format_event(line, sizeof(line), &event) == 0) {
        return reject(attribute_id, "invalid");
    }
    return reject(attribute_id, line);   // "W <t> REJECT <target> <reason>"
}

// Steps 2-5 of the write path: snapshot, policy check, queue to bus_task, republish hold.
// unrounded_centi: the setpoint as requested (0.01 degC), nullptr for the other targets.
esp_err_t submit(uint32_t attribute_id, const wgm_intent_t &intent, const int16_t *unrounded_centi = nullptr)
{
    bus_source_write_view(&s_view.model, &s_view.health, &s_view.status, &s_view.now_ms);
    wgm_reject_info_t why;
    if (!write_guard_matter_check(&s_view.status, s_view.health, &s_view.model, &intent, s_view.now_ms, &why)) {
        return reject_by_check(attribute_id, intent, why);
    }
    if (unrounded_centi && !write_guard_matter_setpoint_centi_in_limits(&s_view.model, *unrounded_centi)) {
        return reject(attribute_id, "limit (unrounded)");   // rounding must not bring a request inside the limits
    }
    if (bus_source_intent(&intent) != ESP_OK) {
        return reject(attribute_id, "busy");
    }
    matter_bridge_hold(intent.target, s_view.status.target[intent.target].outcome_seq, s_view.now_ms);
    return ESP_OK;
}

esp_err_t submit_decoded(uint32_t attribute_id, mapinv_res_t res, const wgm_intent_t &intent,
                         const int16_t *unrounded_centi = nullptr)
{
    if (res != MAPINV_OK) {
        return reject(attribute_id, mapping_inverse_reject_name(res));
    }
    return submit(attribute_id, intent, unrounded_centi);
}

esp_err_t submit_setpoint(uint32_t attribute_id, const esp_matter_attr_val_t &val)
{
    if (val.type != ESP_MATTER_VAL_TYPE_INT16) {
        return reject(attribute_id, "type");
    }
    wgm_intent_t intent = {};
    return submit_decoded(attribute_id, mapping_inverse_setpoint(val.val.i16, &intent), intent, &val.val.i16);
}

esp_err_t submit_system_mode(uint32_t attribute_id, const esp_matter_attr_val_t &val)
{
    if (val.type != ESP_MATTER_VAL_TYPE_ENUM8) {
        return reject(attribute_id, "type");
    }
    wgm_intent_t intent = {};
    return submit_decoded(attribute_id, mapping_inverse_system_mode(val.val.u8, &intent), intent);
}

esp_err_t submit_fan_mode(uint32_t attribute_id, const esp_matter_attr_val_t &val)
{
    if (val.type != ESP_MATTER_VAL_TYPE_ENUM8) {
        return reject(attribute_id, "type");
    }
    wgm_intent_t intent = {};
    return submit_decoded(attribute_id, mapping_inverse_fan_mode(val.val.u8, &intent), intent);
}

esp_err_t submit_percent_setting(uint32_t attribute_id, const esp_matter_attr_val_t &val)
{
    if (val.type != ESP_MATTER_VAL_TYPE_NULLABLE_UINT8) {
        return reject(attribute_id, "type");
    }
    const nullable<uint8_t> percent(val.val.u8);
    wgm_intent_t intent = {};
    return submit_decoded(attribute_id, mapping_inverse_percent(percent.is_null(), val.val.u8, &intent), intent);
}

}  // namespace

esp_err_t matter_writes_thermostat(uint32_t attribute_id, const esp_matter_attr_val_t *val)
{
    using namespace Thermostat::Attributes;
    switch (attribute_id) {
    case OccupiedHeatingSetpoint::Id:
    case OccupiedCoolingSetpoint::Id:
        return submit_setpoint(attribute_id, *val);
    case SystemMode::Id:
        return submit_system_mode(attribute_id, *val);
    default:
        return reject(attribute_id, "attribute");
    }
}

esp_err_t matter_writes_fan(uint32_t attribute_id, const esp_matter_attr_val_t *val)
{
    using namespace FanControl::Attributes;
    switch (attribute_id) {
    case FanMode::Id:
        return submit_fan_mode(attribute_id, *val);
    case PercentSetting::Id:
        return submit_percent_setting(attribute_id, *val);
    default:
        return reject(attribute_id, "attribute");
    }
}
