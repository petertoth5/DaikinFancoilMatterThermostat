idf_component_register(SRCS "src/mapping.c" "src/mapping_inverse.c"
                       INCLUDE_DIRS "include"
                       REQUIRES reg_model daikin_regs write_guard)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
