file(GLOB test_sources "${CMAKE_CURRENT_LIST_DIR}/test_*.c")
get_filename_component(fake_slave_src "${CMAKE_CURRENT_LIST_DIR}/../../../../test/host/main/fake_slave.c" ABSOLUTE)
# bridge_hold is the pure part of matter_bridge (esp_matter is never built for the host): compiled by path.
get_filename_component(bridge_hold_dir "${CMAKE_CURRENT_LIST_DIR}/../../../components/matter_bridge" ABSOLUTE)

idf_component_register(SRCS test_main.c ${fake_slave_src} ${bridge_hold_dir}/src/bridge_hold.c ${test_sources}
                       INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../../../test/host/main" "${bridge_hold_dir}/include"
                       REQUIRES unity daikin_regs reg_model poll_sched write_guard sim_source mapping
                       WHOLE_ARCHIVE)  # keep TEST_CASE registrations from being dropped by the linker

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
