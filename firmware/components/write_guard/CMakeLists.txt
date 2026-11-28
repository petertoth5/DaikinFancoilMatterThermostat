# write_guard is the write-image safety layer (spec 019). Its sources are compiled only in the write
# image and in host tests; the read image sees the headers only, so no write_guard_ symbol can link.
# The Matter write policy (spec 021a) joins with CONFIG_DMT_MATTER_WRITE (defined by 021b) or on host.
set(wg_srcs "")
if(CONFIG_DMT_BUS_WRITE OR IDF_TARGET STREQUAL "linux")
    list(APPEND wg_srcs "src/write_guard.c" "src/wg_format.c")
endif()
if(CONFIG_DMT_MATTER_WRITE OR IDF_TARGET STREQUAL "linux")
    list(APPEND wg_srcs "src/write_guard_matter.c" "src/wgm_format.c")
endif()
if(wg_srcs)
    idf_component_register(SRCS ${wg_srcs}
                           INCLUDE_DIRS "include"
                           REQUIRES poll_sched reg_model daikin_regs)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
else()
    idf_component_register(INCLUDE_DIRS "include"
                           REQUIRES poll_sched reg_model daikin_regs)
endif()
