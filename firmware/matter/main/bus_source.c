/* bus_source.c - bus_task wiring for the Matter BUS image (task 020). Same configuration as the phase-1
 * firmware/main/main.c, field for field; no timing or address is chosen here. */

#include "bus_source.h"

#include <esp_console.h>
#include <esp_timer.h>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "bus_task.h"
#include "mb_link.h"
#include "sdkconfig.h"

/* Console never on the bus UART (S4). Symbols: ESP-IDF v6.0.2 components/esp_stdio/Kconfig. */
#if CONFIG_ESP_CONSOLE_UART && (CONFIG_ESP_CONSOLE_UART_NUM == CONFIG_DMT_BUS_UART_PORT)
#error "The console UART must not be the bus UART (CONFIG_DMT_BUS_UART_PORT)"
#endif

#define MS_PER_S 1000u
#define US_PER_MS 1000

/* hold_err is filled by bus_source_hold_receive(). */
static bus_task_config_t s_cfg = {
    .link = {
        .port = {
            .uart_port = CONFIG_DMT_BUS_UART_PORT,
            .tx_gpio = CONFIG_DMT_BUS_TX_GPIO,
            .rx_gpio = CONFIG_DMT_BUS_RX_GPIO,
            .de_gpio = CONFIG_DMT_BUS_DE_GPIO,
            .baud = CONFIG_DMT_BUS_BAUD,
        },
        .resp_timeout_ms = CONFIG_DMT_BUS_RESP_TIMEOUT_MS,
    },
    .sched = {
        .addr = CONFIG_DMT_BUS_SLAVE_ADDR,
        .gap_ms = CONFIG_DMT_BUS_GAP_MS,
        .fast_ms = CONFIG_DMT_POLL_FAST_S * MS_PER_S,
        .slow_ms = CONFIG_DMT_POLL_SLOW_S * MS_PER_S,
        .offline_probe_ms = CONFIG_DMT_BUS_OFFLINE_PROBE_S * MS_PER_S,
        .retries = CONFIG_DMT_BUS_READ_RETRIES,
        .offline_after = CONFIG_DMT_BUS_OFFLINE_AFTER,
    },
    .boot_silence_ms = CONFIG_DMT_BUS_BOOT_SILENCE_MS,
};

static bus_snapshot_t s_snapshot;  /* static: about 2.6 KB, too big for the Matter task stack */
static StaticSemaphore_t s_snapshot_lock_storage;
static SemaphoreHandle_t s_snapshot_lock;  /* the bridge (Matter task) and `map show` (console task) share s_snapshot */

void bus_source_hold_receive(void)
{
    s_cfg.hold_err = mb_link_hold_receive(&s_cfg.link);
}

/* Runtime twin of the #error above. */
bool bus_source_console_ok(void)
{
#if CONFIG_ESP_CONSOLE_UART
    esp_console_dev_uart_config_t dev_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    return dev_config.channel != s_cfg.link.port.uart_port;
#else
    return true;
#endif
}

esp_err_t bus_source_register_console(void)
{
    return mb_console_register(&s_cfg);
}

esp_err_t bus_source_start(void)
{
    s_snapshot_lock = xSemaphoreCreateMutexStatic(&s_snapshot_lock_storage);
    return bus_task_start(&s_cfg);
}

void bus_source_snapshot(reg_model_t *out, int64_t *now_ms)
{
    xSemaphoreTake(s_snapshot_lock, portMAX_DELAY);
    bus_task_get_snapshot(&s_snapshot);
    *out = s_snapshot.model;
    xSemaphoreGive(s_snapshot_lock);
    *now_ms = esp_timer_get_time() / US_PER_MS;
}

#if CONFIG_DMT_MATTER_WRITE
void bus_source_write_view(reg_model_t *model, ps_health_t *health, wgm_status_t *status, int64_t *now_ms)
{
    xSemaphoreTake(s_snapshot_lock, portMAX_DELAY);
    bus_task_get_snapshot(&s_snapshot);
    *model = s_snapshot.model;
    *health = s_snapshot.health;
    *status = s_snapshot.matter_write;
    xSemaphoreGive(s_snapshot_lock);
    *now_ms = esp_timer_get_time() / US_PER_MS;
}

esp_err_t bus_source_intent(const wgm_intent_t *intent)
{
    return bus_task_command(BT_CMD_MATTER_INTENT, (uint32_t)intent->target, intent->value);
}

void bus_source_outcomes(uint32_t outcome_seq[WGM_T_COUNT], uint32_t *pending_mask)
{
    *pending_mask = 0;
    xSemaphoreTake(s_snapshot_lock, portMAX_DELAY);
    bus_task_get_snapshot(&s_snapshot);
    for (int t = 0; t < WGM_T_COUNT; t++) {
        outcome_seq[t] = s_snapshot.matter_write.target[t].outcome_seq;
        if (s_snapshot.matter_write.target[t].pending) {
            *pending_mask |= 1u << t;
        }
    }
    xSemaphoreGive(s_snapshot_lock);
}
#endif
