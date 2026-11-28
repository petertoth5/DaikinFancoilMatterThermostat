# The register source is chosen by CONFIG_DMT_SOURCE_*: bus_source.c only in the BUS image, sim_console.c only in the
# SIM image. REQUIRES lists both stacks in every variant (the config is not readable while IDF scans the
# requirements); a static archive member that nothing references is not linked, and tools/check_matter_bus.py
# proves it on the ELF.
set(dmt_main_srcs app_main.cpp thermostat_ep.cpp fan_ep.cpp reset_button.c dmt_console.c map_console.c)
if(CONFIG_DMT_SOURCE_BUS)
    list(APPEND dmt_main_srcs bus_source.c)
    if(CONFIG_DMT_MATTER_WRITE)
        list(APPEND dmt_main_srcs matter_writes.cpp)
    endif()
else()
    list(APPEND dmt_main_srcs sim_console.c)
endif()

idf_component_register(SRCS ${dmt_main_srcs}
                       INCLUDE_DIRS "."
                       REQUIRES esp_matter nvs_flash esp_driver_gpio esp_timer console freertos
                                esp_wifi esp_netif esp_event
                                sim_source mapping matter_bridge bus_task mb_link write_guard)

# Our sources only; managed_components and IDF keep their own warning settings.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
