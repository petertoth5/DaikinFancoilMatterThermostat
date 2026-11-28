#pragma once

#include <cstdint>

#include <esp_err.h>
#include <esp_matter.h>

#include "mapping.h"

/* EP2 Fan Control (device type 0x002B), read-only towards controllers unless writes are enabled (tasks 020, 021b).
 * FanModeSequence 3 = Off/Low/High/Auto. */

/** Create EP2 on `node` and store its endpoint id. Call before esp_matter::start(). */
esp_err_t fan_ep_create(esp_matter::node_t *node);

/** Endpoint id of EP2; valid after a successful fan_ep_create(). */
uint16_t fan_ep_id();

/** esp_matter attribute callback for EP2: external writes to the Fan Control cluster are rejected (read-only image) or
 * handed to matter_writes (production image, task 021b). */
esp_err_t fan_ep_attribute_cb(esp_matter::attribute::callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                              uint32_t attribute_id, esp_matter_attr_val_t *val, void *priv_data);

/** Own update of the Fan Control values on EP2. Call only from the Matter context (chip task or under
 * esp_matter::lock::ScopedChipStackLock). Drives the Fan Control server cluster directly: in esp_matter 1.6.1 it
 * keeps its own state, so esp_matter::attribute::update would not reach controllers. */
esp_err_t fan_ep_apply(const map_fan_t *fan);
