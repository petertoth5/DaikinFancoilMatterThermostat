#pragma once

/* dmt_console.h - the one `dmt>` console of the Matter image (task 020). The sources of the commands
 * (mb, sim, map) register into it; no other file creates a REPL. */

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Creates the REPL (prompt "dmt>") and registers `help`. Commands register after this call. */
esp_err_t dmt_console_create(void);

/** Starts the REPL created above. Call last: commands cannot be added afterwards. */
esp_err_t dmt_console_start(void);

#ifdef __cplusplus
}
#endif
