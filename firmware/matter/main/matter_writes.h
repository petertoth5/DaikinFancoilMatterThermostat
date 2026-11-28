#pragma once

#include <cstdint>

#include <esp_err.h>
#include <esp_matter.h>

/* External Matter writes to the bus (task 021b, production image only). Called from the esp_matter PRE_UPDATE
 * callbacks of EP1 and EP2 for external writes, in the Matter context. Each call decodes the value (inverse mapping),
 * checks the intent on a fresh snapshot (write policy MW2), queues it to bus_task and starts the republish hold of
 * its group. Never blocks and never touches the bus. ESP_OK: accepted (the attribute keeps the written value until
 * the outcome, see matter_bridge_hold); ESP_ERR_NOT_SUPPORTED: rejected, nothing queued, the reason is logged. */

esp_err_t matter_writes_thermostat(uint32_t attribute_id, const esp_matter_attr_val_t *val);
esp_err_t matter_writes_fan(uint32_t attribute_id, const esp_matter_attr_val_t *val);
