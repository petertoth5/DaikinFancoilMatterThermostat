/* dmt_console.c - the single REPL of the Matter image (task 020), as in the phase-1 firmware/main/main.c. */

#include "dmt_console.h"

#include <esp_console.h>

#include "sdkconfig.h"

#define REPL_PROMPT "dmt>"
#define REPL_STACK_BYTES 8192  /* mb regs/status/stats hold a bus_snapshot_t (about 2.6 KB) on the stack */

static esp_console_repl_t *s_repl;

static esp_err_t new_repl(esp_console_repl_t **repl)
{
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = REPL_PROMPT;
    repl_config.task_stack_size = REPL_STACK_BYTES;
#if CONFIG_ESP_CONSOLE_UART
    esp_console_dev_uart_config_t dev_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    return esp_console_new_repl_uart(&dev_config, &repl_config, repl);
#elif CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    esp_console_dev_usb_serial_jtag_config_t dev_config = ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    return esp_console_new_repl_usb_serial_jtag(&dev_config, &repl_config, repl);
#else
#error "Unsupported console: select the UART or USB Serial/JTAG console"
#endif
}

esp_err_t dmt_console_create(void)
{
    esp_err_t err = new_repl(&s_repl);
    if (err != ESP_OK) {
        return err;
    }
    return esp_console_register_help_command();
}

esp_err_t dmt_console_start(void)
{
    return esp_console_start_repl(s_repl);
}
