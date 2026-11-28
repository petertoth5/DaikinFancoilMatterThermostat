cmake_minimum_required(VERSION 3.22)

# Production Matter project (task 020). Default image: the phase-1 read-only bus stack feeds the Matter
# mapping (CONFIG_DMT_SOURCE_BUS, build/). Dev overlay: the simulated source (CONFIG_DMT_SOURCE_SIM, build_sim/).
# The bus components are listed in both variants; each variant links only what it references and the ELF
# check below proves it.
set(EXTRA_COMPONENT_DIRS
    ../components/daikin_regs ../components/reg_model
    ../components/mb_rtu ../components/rs485_port ../components/mb_link ../components/poll_sched
    ../components/bus_task ../components/write_guard
    components)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(daikin_matter_skeleton)

# Build variants: the SIM image only in build_sim/, the BUS image anywhere else, so an image cannot be built
# into the other one's directory. A Matter image never contains bus writes (PR9; 021b adds them deliberately).
get_filename_component(dmt_build_dir_name ${CMAKE_BINARY_DIR} NAME)
if(CONFIG_DMT_SOURCE_SIM AND NOT dmt_build_dir_name STREQUAL "build_sim")
    message(FATAL_ERROR "CONFIG_DMT_SOURCE_SIM=y (SIM image) must be built in a directory named build_sim, not '${dmt_build_dir_name}'")
endif()
if(CONFIG_DMT_SOURCE_BUS AND dmt_build_dir_name STREQUAL "build_sim")
    message(FATAL_ERROR "build_sim is the SIM image directory: CONFIG_DMT_SOURCE_SIM must be y (sdkconfig.defaults.sim)")
endif()
if(CONFIG_DMT_BUS_WRITE)
    message(FATAL_ERROR "CONFIG_DMT_BUS_WRITE is set: a Matter image must not contain bus writes (task 020)")
endif()

if(CONFIG_DMT_SOURCE_BUS)
    set(dmt_guard_mode bus)
else()
    set(dmt_guard_mode sim)
endif()

# Guard on the sources: self-test and source scan before the link, either failing fails the build.
add_custom_target(matter_bus_sources
    COMMAND ${PYTHON} tools/check_matter_bus.py --self-test
    COMMAND ${PYTHON} tools/check_matter_bus.py --sources ${CMAKE_CURRENT_SOURCE_DIR}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Matter bus guard: sources"
    VERBATIM)
add_dependencies(${CMAKE_PROJECT_NAME}.elf matter_bus_sources)

# Symbol check on the linked image in the mode of this variant: a forbidden or missing symbol, or an unusable
# nm output, fails the build.
add_custom_command(TARGET ${CMAKE_PROJECT_NAME}.elf POST_BUILD
    COMMAND ${PYTHON} tools/check_matter_bus.py --nm ${CMAKE_NM} --mode ${dmt_guard_mode} $<TARGET_FILE:${CMAKE_PROJECT_NAME}.elf>
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Matter bus guard: ELF symbols (${dmt_guard_mode})"
    VERBATIM)
