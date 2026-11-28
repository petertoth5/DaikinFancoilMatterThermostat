#include "fan_ep.h"

#include <cinttypes>

#include <esp_log.h>

#include <app/clusters/fan-control-server/CodegenIntegration.h>

#include "sdkconfig.h"
#if CONFIG_DMT_MATTER_WRITE
#include "matter_writes.h"
#endif

using namespace esp_matter;
using namespace chip::app::Clusters;

namespace {

[[maybe_unused]] const char *TAG = "fan_ep";  // used only by the read-only image

// The map_fan_t / mapping.h constants are the Matter enum values (external, CHIP FanControl Enums.h).
static_assert(MAP_FANMODE_OFF == static_cast<uint8_t>(FanControl::FanModeEnum::kOff), "FanMode Off");
static_assert(MAP_FANMODE_LOW == static_cast<uint8_t>(FanControl::FanModeEnum::kLow), "FanMode Low");
static_assert(MAP_FANMODE_MEDIUM == static_cast<uint8_t>(FanControl::FanModeEnum::kMedium), "FanMode Medium");
static_assert(MAP_FANMODE_HIGH == static_cast<uint8_t>(FanControl::FanModeEnum::kHigh), "FanMode High");
static_assert(MAP_FANMODE_ON == static_cast<uint8_t>(FanControl::FanModeEnum::kOn), "FanMode On");
static_assert(MAP_FANMODE_AUTO == static_cast<uint8_t>(FanControl::FanModeEnum::kAuto), "FanMode Auto");
static_assert(MAP_FANMODE_SMART == static_cast<uint8_t>(FanControl::FanModeEnum::kSmart), "FanMode Smart");
static_assert(MAP_FAN_SEQ_OFF_LOW_HIGH_AUTO == static_cast<uint8_t>(FanControl::FanModeSequenceEnum::kOffLowHighAuto),
              "FanModeSequence Off/Low/High/Auto");

uint16_t s_endpoint_id = 0;

endpoint::fan::config_t initial_config()
{
    endpoint::fan::config_t config;
    cluster::fan_control::config_t &f = config.fan_control;
    f.fan_mode = MAP_FANMODE_AUTO;
    f.fan_mode_sequence = MAP_FAN_SEQ_OFF_LOW_HIGH_AUTO;
    f.percent_setting = nullable<uint8_t>();  // null, valid in Auto only
    f.percent_current = 0;
    return config;
}

bool ok(chip::Protocols::InteractionModel::Status status)
{
    return status == chip::Protocols::InteractionModel::Status::Success;
}

// Off and Auto are set as modes. Low and High are set through PercentSetting (50 / 100): the server derives the
// mode from it, whereas SetFanMode(Low) would set the setting to 33.
bool apply_setting(FanControlCluster &cluster, const map_fan_t &fan)
{
    switch (fan.fan_mode) {
    case MAP_FANMODE_OFF:
        return ok(cluster.SetFanMode(FanControl::FanModeEnum::kOff));
    case MAP_FANMODE_AUTO:
        return ok(cluster.SetFanMode(FanControl::FanModeEnum::kAuto));
    default:
        return ok(cluster.SetPercentSetting(chip::app::DataModel::MakeNullable<chip::Percent>(fan.pct_setting)));
    }
}

}  // namespace

esp_err_t fan_ep_create(node_t *node)
{
    endpoint::fan::config_t config = initial_config();
    endpoint_t *endpoint = endpoint::fan::create(node, &config, ENDPOINT_FLAG_NONE, nullptr);
    if (!endpoint) {
        return ESP_FAIL;
    }
    s_endpoint_id = endpoint::get_id(endpoint);
    return ESP_OK;
}

uint16_t fan_ep_id()
{
    return s_endpoint_id;
}

esp_err_t fan_ep_attribute_cb(attribute::callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                              uint32_t attribute_id, esp_matter_attr_val_t *val, void *)
{
    // Own updates go straight to the server cluster and never reach this callback.
    if (type != attribute::PRE_UPDATE || endpoint_id != s_endpoint_id || cluster_id != FanControl::Id) {
        return ESP_OK;
    }
#if CONFIG_DMT_MATTER_WRITE
    return matter_writes_fan(attribute_id, val);   // the write policy decides, only FanMode and PercentSetting pass
#else
    (void)val;
    ESP_LOGW(TAG, "rejected external write to attribute 0x%08" PRIX32, attribute_id);
    return ESP_ERR_NOT_SUPPORTED;
#endif
}

esp_err_t fan_ep_apply(const map_fan_t *fan)
{
    FanControlCluster *cluster = FanControl::FindClusterOnEndpoint(s_endpoint_id);
    if (!cluster) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!apply_setting(*cluster, *fan)) {
        return ESP_FAIL;
    }
    cluster->SetPercentCurrent(fan->pct_current);  // returns whether the value changed, not a failure
    return ESP_OK;
}
