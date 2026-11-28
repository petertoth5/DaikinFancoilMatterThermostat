#include <esp_event.h>
#include <esp_log.h>
#include <esp_matter.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <nvs_flash.h>
#include <setup_payload/OnboardingCodesUtil.h>

#include "dmt_console.h"
#include "fan_ep.h"
#include "map_console.h"
#include "matter_bridge.h"
#include "reset_button.h"
#include "thermostat_ep.h"

#include "sdkconfig.h"
#if CONFIG_DMT_SOURCE_BUS
#include "bus_source.h"
#else
#include "sim_console.h"
#endif

using namespace esp_matter;

namespace {

const char *TAG = "app_main";

void factory_reset_action()
{
    ESP_LOGW(TAG, "BOOT held: factory reset");
    factory_reset();
}

// Runs in the Matter task. Printing the codes once the server is up and no fabric exists covers boot and
// the boot after a factory reset (architecture section 5 "Commissioning").
void on_matter_event(const chip::DeviceLayer::ChipDeviceEvent *event, intptr_t)
{
    if (event->Type != chip::DeviceLayer::DeviceEventType::kServerReady) {
        return;
    }
    if (chip::Server::GetInstance().GetFabricTable().FabricCount() != 0) {
        return;
    }
    PrintOnboardingCodes(chip::RendezvousInformationFlags(chip::RendezvousInformationFlag::kBLE));
}

esp_err_t identify_cb(identification::callback_type_t, uint16_t, uint8_t, uint8_t, void *)
{
    return ESP_OK;
}

// Failures are logged and abort app_main: a half-built node must not be started.
bool ok(esp_err_t err, const char *what)
{
    if (err == ESP_OK) {
        return true;
    }
    ESP_LOGE(TAG, "%s failed: %s", what, esp_err_to_name(err));
    return false;
}

// Same calls and order as the stack's own Wi-Fi init (ESP32Utils::InitWiFiStack), which then skips its copy.
// Wi-Fi is initialised, not started.
esp_err_t wifi_stack_init()
{
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) {
        return err;
    }
    // INVALID_STATE: the default loop already exists, as esp_matter::start also accepts.
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    if (!esp_netif_get_handle_from_ifkey("WIFI_STA_DEF") && !esp_netif_create_default_wifi_sta()) {
        return ESP_FAIL;
    }
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    return esp_wifi_init(&cfg);
}

// The stack promotes an AP-only mode to STA+AP and keeps STA+AP, so the mode must be STA before
// esp_matter::start; nothing changes it after esp_wifi_start. Also covers the boot after a factory reset.
esp_err_t wifi_force_station_only()
{
    wifi_mode_t mode = WIFI_MODE_NULL;
    esp_err_t err = esp_wifi_get_mode(&mode);
    if (err != ESP_OK) {
        return err;
    }
    switch (mode) {
    case WIFI_MODE_STA:
        ESP_LOGI(TAG, "Wi-Fi mode after init STA");
        return ESP_OK;
    case WIFI_MODE_NULL:
        ESP_LOGI(TAG, "Wi-Fi mode after init NULL, setting STA");
        break;
    default:
        ESP_LOGW(TAG, "Wi-Fi mode after init %s, forcing STA", mode == WIFI_MODE_AP ? "AP" : "STA+AP");
        break;
    }
    return esp_wifi_set_mode(WIFI_MODE_STA);
}

// Each endpoint rejects external writes to its own cluster only.
esp_err_t attribute_cb(attribute::callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                       uint32_t attribute_id, esp_matter_attr_val_t *val, void *priv_data)
{
    esp_err_t err = thermostat_ep_attribute_cb(type, endpoint_id, cluster_id, attribute_id, val, priv_data);
    if (err != ESP_OK) {
        return err;
    }
    return fan_ep_attribute_cb(type, endpoint_id, cluster_id, attribute_id, val, priv_data);
}

#if CONFIG_DMT_SOURCE_BUS
#if CONFIG_DMT_MATTER_WRITE
constexpr const char *kSourceLog = "dmt-matter source=bus writes=matter";
void source_outcomes(uint32_t outcome_seq[BRIDGE_HOLD_GROUPS], uint32_t *pending_mask)
{
    bus_source_outcomes(outcome_seq, pending_mask);
}
constexpr bridge_outcomes_fn_t kOutcomes = source_outcomes;
#else
constexpr const char *kSourceLog = "dmt-matter source=bus writes=none";
constexpr bridge_outcomes_fn_t kOutcomes = nullptr;
#endif
// Step 6 of the boot order: only after everything that can fail is done, so a failure leaves no bus traffic.
esp_err_t source_start() { return bus_source_start(); }
esp_err_t source_register_console() { return bus_source_register_console(); }
void source_snapshot(reg_model_t *out, int64_t *now_ms) { bus_source_snapshot(out, now_ms); }
#else
constexpr const char *kSourceLog = "dmt-matter source=sim";
constexpr bridge_outcomes_fn_t kOutcomes = nullptr;
esp_err_t source_start() { return sim_console_start(); }
esp_err_t source_register_console() { return sim_console_register(); }
void source_snapshot(reg_model_t *out, int64_t *now_ms) { sim_console_snapshot(out, now_ms); }
#endif

// Steps 4-5: node, endpoints, button, console. Nothing here may start the register source.
esp_err_t build_node_and_console()
{
    esp_err_t err = nvs_flash_init();
    if (err != ESP_OK) {
        return err;
    }
    err = wifi_stack_init();
    if (err != ESP_OK) {
        return err;
    }
    err = wifi_force_station_only();
    if (err != ESP_OK) {
        return err;
    }
    node::config_t node_config;
    node_t *node = node::create(&node_config, attribute_cb, identify_cb);
    if (!node) {
        ESP_LOGE(TAG, "node::create failed");
        return ESP_FAIL;
    }
    if ((err = thermostat_ep_create(node)) != ESP_OK || (err = fan_ep_create(node)) != ESP_OK ||
        (err = reset_button_start(factory_reset_action)) != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "%s", kSourceLog);
    if ((err = dmt_console_create()) != ESP_OK || (err = source_register_console()) != ESP_OK) {
        return err;
    }
    return map_console_register(source_snapshot);
}

}  // namespace

extern "C" void app_main(void)
{
#if CONFIG_DMT_SOURCE_BUS
    bus_source_hold_receive();  // first statement (OS5): transceiver in receive before NVS, Wi-Fi and BLE
    if (!bus_source_console_ok()) {
        ESP_LOGE(TAG, "console UART is the bus UART; bus and console not started");
        return;
    }
    esp_log_level_set("uart", ESP_LOG_WARN);  // keeps the driver-install INFO line off bus_task's output
#endif
    if (!ok(build_node_and_console(), "node and console setup")) {
        return;
    }
    if (!ok(source_start(), "register source start") || !ok(start(on_matter_event), "esp_matter::start") ||
        !ok(matter_bridge_start(thermostat_ep_id(), source_snapshot, thermostat_ep_update_own, fan_ep_apply, kOutcomes),
            "matter_bridge_start") ||
        !ok(dmt_console_start(), "dmt_console_start")) {
        return;
    }
}
