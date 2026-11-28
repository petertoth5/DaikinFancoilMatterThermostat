file(GLOB test_sources "${CMAKE_CURRENT_LIST_DIR}/test_*.c")
get_filename_component(fake_slave_src "${CMAKE_CURRENT_LIST_DIR}/../../../../test/host/main/fake_slave.c" ABSOLUTE)

idf_component_register(SRCS test_main.c ${fake_slave_src} ${test_sources}
                       INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../../../test/host/main"
                       REQUIRES unity daikin_regs reg_model poll_sched sim_source mapping
                       WHOLE_ARCHIVE)  # keep TEST_CASE registrations from being dropped by the linker

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
