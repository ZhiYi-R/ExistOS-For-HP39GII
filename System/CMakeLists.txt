enable_language(ASM)

include_directories(./)
include_directories(./Core)
include_directories(./Drivers)
include_directories(./UI)
include_directories(./UI/Core)
include_directories(./UI/Screens)
include_directories(${CMAKE_SOURCE_DIR}/fonts)
include_directories(./UI/Lang)
include_directories(./Utils)
include_directories(./Fs)

include_directories(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core)
include_directories(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port)
include_directories(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/include)
include_directories(${CMAKE_SOURCE_DIR}/External/FatFs)

aux_source_directory(./Core                                          SYS_SRCS)
aux_source_directory(./Drivers                                       SYS_SRCS)
aux_source_directory(./UI                                            SYS_SRCS)
aux_source_directory(./UI/Core                                       SYS_SRCS)
aux_source_directory(./UI/Screens                                    SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/fonts                       SYS_SRCS)
aux_source_directory(./UI/Lang                                       SYS_SRCS)
aux_source_directory(./Utils                                         SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core   SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port   SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/memory SYS_SRCS)
aux_source_directory(./Fs                                            SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FatFs              SYS_SRCS)
aux_source_directory(./Crash                                         SYS_SRCS)

list(APPEND SYS_SRCS
  ${CMAKE_CURRENT_SOURCE_DIR}/Core/sys_startup.S
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcApp.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/surface/SurfaceApp.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcCatalog.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcPretty.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcNaturalEdit.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcStorage.cpp
)

# Build hot ARM-optimized LibTomMath directly from the External/LibTomMath submodule.
set(TOMMATH_DIR "${CMAKE_SOURCE_DIR}/External/LibTomMath")
set(TOMMATH_SRCS
  ${TOMMATH_DIR}/bncore.c ${TOMMATH_DIR}/bn_mp_init.c ${TOMMATH_DIR}/bn_mp_clear.c
  ${TOMMATH_DIR}/bn_mp_exch.c ${TOMMATH_DIR}/bn_mp_grow.c ${TOMMATH_DIR}/bn_mp_shrink.c
  ${TOMMATH_DIR}/bn_mp_clamp.c ${TOMMATH_DIR}/bn_mp_zero.c ${TOMMATH_DIR}/bn_mp_set.c
  ${TOMMATH_DIR}/bn_mp_set_int.c ${TOMMATH_DIR}/bn_mp_init_size.c ${TOMMATH_DIR}/bn_mp_copy.c
  ${TOMMATH_DIR}/bn_mp_init_copy.c ${TOMMATH_DIR}/bn_mp_abs.c ${TOMMATH_DIR}/bn_mp_neg.c
  ${TOMMATH_DIR}/bn_mp_cmp_mag.c ${TOMMATH_DIR}/bn_mp_cmp.c ${TOMMATH_DIR}/bn_mp_cmp_d.c
  ${TOMMATH_DIR}/bn_mp_rshd.c ${TOMMATH_DIR}/bn_mp_lshd.c ${TOMMATH_DIR}/bn_mp_mod_2d.c
  ${TOMMATH_DIR}/bn_mp_div_2d.c ${TOMMATH_DIR}/bn_mp_mul_2d.c ${TOMMATH_DIR}/bn_mp_div_2.c
  ${TOMMATH_DIR}/bn_mp_mul_2.c ${TOMMATH_DIR}/bn_s_mp_add.c ${TOMMATH_DIR}/bn_s_mp_sub.c
  ${TOMMATH_DIR}/bn_fast_s_mp_mul_digs.c ${TOMMATH_DIR}/bn_s_mp_mul_digs.c
  ${TOMMATH_DIR}/bn_fast_s_mp_mul_high_digs.c ${TOMMATH_DIR}/bn_s_mp_mul_high_digs.c
  ${TOMMATH_DIR}/bn_fast_s_mp_sqr.c ${TOMMATH_DIR}/bn_s_mp_sqr.c
  ${TOMMATH_DIR}/bn_mp_add.c ${TOMMATH_DIR}/bn_mp_sub.c ${TOMMATH_DIR}/bn_mp_karatsuba_mul.c
  ${TOMMATH_DIR}/bn_mp_mul.c ${TOMMATH_DIR}/bn_mp_karatsuba_sqr.c ${TOMMATH_DIR}/bn_mp_sqr.c
  ${TOMMATH_DIR}/bn_mp_div.c ${TOMMATH_DIR}/bn_mp_mod.c ${TOMMATH_DIR}/bn_mp_add_d.c
  ${TOMMATH_DIR}/bn_mp_sub_d.c ${TOMMATH_DIR}/bn_mp_mul_d.c ${TOMMATH_DIR}/bn_mp_div_d.c
  ${TOMMATH_DIR}/bn_mp_mod_d.c ${TOMMATH_DIR}/bn_mp_expt_d.c ${TOMMATH_DIR}/bn_mp_addmod.c
  ${TOMMATH_DIR}/bn_mp_submod.c ${TOMMATH_DIR}/bn_mp_mulmod.c ${TOMMATH_DIR}/bn_mp_sqrmod.c
  ${TOMMATH_DIR}/bn_mp_gcd.c ${TOMMATH_DIR}/bn_mp_lcm.c ${TOMMATH_DIR}/bn_fast_mp_invmod.c
  ${TOMMATH_DIR}/bn_mp_invmod.c ${TOMMATH_DIR}/bn_mp_reduce.c ${TOMMATH_DIR}/bn_mp_montgomery_setup.c
  ${TOMMATH_DIR}/bn_fast_mp_montgomery_reduce.c ${TOMMATH_DIR}/bn_mp_montgomery_reduce.c
  ${TOMMATH_DIR}/bn_mp_exptmod_fast.c ${TOMMATH_DIR}/bn_mp_exptmod.c ${TOMMATH_DIR}/bn_mp_2expt.c
  ${TOMMATH_DIR}/bn_mp_n_root.c ${TOMMATH_DIR}/bn_mp_jacobi.c ${TOMMATH_DIR}/bn_reverse.c
  ${TOMMATH_DIR}/bn_mp_count_bits.c ${TOMMATH_DIR}/bn_mp_read_unsigned_bin.c
  ${TOMMATH_DIR}/bn_mp_read_signed_bin.c ${TOMMATH_DIR}/bn_mp_to_unsigned_bin.c
  ${TOMMATH_DIR}/bn_mp_to_signed_bin.c ${TOMMATH_DIR}/bn_mp_unsigned_bin_size.c
  ${TOMMATH_DIR}/bn_mp_signed_bin_size.c ${TOMMATH_DIR}/bn_mp_xor.c ${TOMMATH_DIR}/bn_mp_and.c
  ${TOMMATH_DIR}/bn_mp_or.c ${TOMMATH_DIR}/bn_mp_rand.c
  ${TOMMATH_DIR}/bn_mp_montgomery_calc_normalization.c ${TOMMATH_DIR}/bn_mp_prime_is_divisible.c
  ${TOMMATH_DIR}/bn_prime_tab.c ${TOMMATH_DIR}/bn_mp_prime_fermat.c
  ${TOMMATH_DIR}/bn_mp_prime_miller_rabin.c ${TOMMATH_DIR}/bn_mp_prime_is_prime.c
  ${TOMMATH_DIR}/bn_mp_prime_next_prime.c ${TOMMATH_DIR}/bn_mp_dr_reduce.c
  ${TOMMATH_DIR}/bn_mp_dr_is_modulus.c ${TOMMATH_DIR}/bn_mp_dr_setup.c
  ${TOMMATH_DIR}/bn_mp_reduce_setup.c ${TOMMATH_DIR}/bn_mp_toom_mul.c ${TOMMATH_DIR}/bn_mp_toom_sqr.c
  ${TOMMATH_DIR}/bn_mp_div_3.c ${TOMMATH_DIR}/bn_s_mp_exptmod.c ${TOMMATH_DIR}/bn_mp_reduce_2k.c
  ${TOMMATH_DIR}/bn_mp_reduce_is_2k.c ${TOMMATH_DIR}/bn_mp_reduce_2k_setup.c
  ${TOMMATH_DIR}/bn_mp_reduce_2k_l.c ${TOMMATH_DIR}/bn_mp_reduce_is_2k_l.c
  ${TOMMATH_DIR}/bn_mp_reduce_2k_setup_l.c ${TOMMATH_DIR}/bn_mp_radix_smap.c
  ${TOMMATH_DIR}/bn_mp_read_radix.c ${TOMMATH_DIR}/bn_mp_toradix.c ${TOMMATH_DIR}/bn_mp_radix_size.c
  ${TOMMATH_DIR}/bn_mp_fread.c ${TOMMATH_DIR}/bn_mp_fwrite.c ${TOMMATH_DIR}/bn_mp_cnt_lsb.c
  ${TOMMATH_DIR}/bn_error.c ${TOMMATH_DIR}/bn_mp_init_multi.c ${TOMMATH_DIR}/bn_mp_clear_multi.c
  ${TOMMATH_DIR}/bn_mp_exteuclid.c ${TOMMATH_DIR}/bn_mp_toradix_n.c
  ${TOMMATH_DIR}/bn_mp_prime_random_ex.c ${TOMMATH_DIR}/bn_mp_get_int.c ${TOMMATH_DIR}/bn_mp_sqrt.c
  ${TOMMATH_DIR}/bn_mp_is_square.c ${TOMMATH_DIR}/bn_mp_init_set.c ${TOMMATH_DIR}/bn_mp_init_set_int.c
  ${TOMMATH_DIR}/bn_mp_invmod_slow.c ${TOMMATH_DIR}/bn_mp_prime_rabin_miller_trials.c
  ${TOMMATH_DIR}/bn_mp_to_signed_bin_n.c ${TOMMATH_DIR}/bn_mp_to_unsigned_bin_n.c
)
add_library(tommath_hp39 STATIC ${TOMMATH_SRCS})
target_include_directories(tommath_hp39 PRIVATE ${TOMMATH_DIR})
target_compile_options(tommath_hp39 PRIVATE
  -O2 -marm -mthumb-interwork -mtune=arm926ej-s -mcpu=arm926ej-s -mlittle-endian
  -mfloat-abi=soft --specs=nano.specs -fomit-frame-pointer -ffunction-sections -fdata-sections -w
)

# Build pruned 40-file Giac CAS core directly from the External/KhiCAS submodule.
# Excludes 9 unused heavy desktop/GUI modules (plot3d, tex, help, mathml, cocoa,
# pari, isom, quater, k_cppsdk), stubbed ABI-safely in CasStubs.cpp.
set(KHICAS_DIR "${CMAKE_SOURCE_DIR}/External/KhiCAS")
set(GIAC_CAS_SRCS
  ${KHICAS_DIR}/symbolic.cc
  ${KHICAS_DIR}/unary.cc
  ${KHICAS_DIR}/identificateur.cc
  ${KHICAS_DIR}/index.cc
  ${KHICAS_DIR}/tinymt32.cc
  ${KHICAS_DIR}/gen.cc
  ${KHICAS_DIR}/vecteur.cc
  ${KHICAS_DIR}/gausspol.cc
  ${KHICAS_DIR}/sym2poly.cc
  ${KHICAS_DIR}/modpoly.cc
  ${KHICAS_DIR}/subst.cc
  ${KHICAS_DIR}/global.cc
  ${KHICAS_DIR}/input_lexer.cc
  ${KHICAS_DIR}/input_parser.cc
  ${KHICAS_DIR}/threaded.cc
  ${KHICAS_DIR}/maple.cc
  ${KHICAS_DIR}/ti89.cc
  ${KHICAS_DIR}/moyal.cc
  ${KHICAS_DIR}/misc.cc
  ${KHICAS_DIR}/permu.cc
  ${KHICAS_DIR}/desolve.cc
  ${KHICAS_DIR}/modfactor.cc
  ${KHICAS_DIR}/ezgcd.cc
  ${KHICAS_DIR}/derive.cc
  ${KHICAS_DIR}/solve.cc
  ${KHICAS_DIR}/intg.cc
  ${KHICAS_DIR}/intgab.cc
  ${KHICAS_DIR}/risch.cc
  ${KHICAS_DIR}/lin.cc
  ${KHICAS_DIR}/series.cc
  ${KHICAS_DIR}/sparse.cc
  ${KHICAS_DIR}/csturm.cc
  ${KHICAS_DIR}/ifactor.cc
  ${KHICAS_DIR}/alg_ext.cc
  ${KHICAS_DIR}/gauss.cc
  ${KHICAS_DIR}/plot.cc
  ${KHICAS_DIR}/rpn.cc
  ${KHICAS_DIR}/prog.cc
  ${KHICAS_DIR}/usual.cc
  ${KHICAS_DIR}/first.cc
)
add_library(giac_cas STATIC ${GIAC_CAS_SRCS})
target_include_directories(giac_cas SYSTEM PRIVATE ${TOMMATH_DIR} ${KHICAS_DIR})
target_compile_options(giac_cas PRIVATE
  -Os
  -mtune=arm926ej-s
  -mcpu=arm926ej-s
  -mlittle-endian
  -mfloat-abi=soft
  -mthumb
  -mthumb-interwork
  --specs=nano.specs
  -std=c++11
  -fpermissive
  -fno-use-cxa-atexit
  -fno-strict-aliasing
  -fno-rtti
  -fno-exceptions
  -DHP39
  -DKHICAS
  -DHAVE_CONFIG_H
  -ffunction-sections
  -fdata-sections
  -Wno-psabi
  -w
)

# Native Calc CAS & 2D RPN plotter engine + Giac stubs (compiled with exact Giac C++11/KHICAS ABI)
add_library(calc_engine OBJECT
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcEngine.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CasStubs.cpp
)
target_include_directories(calc_engine PRIVATE
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/Include
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/Core
  ${CMAKE_CURRENT_SOURCE_DIR}/Drivers
  ${CMAKE_CURRENT_SOURCE_DIR}/UI
  ${CMAKE_CURRENT_SOURCE_DIR}/UI/Core
  ${CMAKE_CURRENT_SOURCE_DIR}/UI/Screens
  ${CMAKE_CURRENT_SOURCE_DIR}/UI/Lang
  ${CMAKE_CURRENT_SOURCE_DIR}/Utils
  ${CMAKE_CURRENT_SOURCE_DIR}/Fs
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc
  ${CMAKE_SOURCE_DIR}/External/FatFs
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/include
)
target_include_directories(calc_engine SYSTEM PRIVATE
  ${TOMMATH_DIR}
  ${KHICAS_DIR}
)
target_compile_options(calc_engine PRIVATE
  -Os
  -mtune=arm926ej-s
  -mcpu=arm926ej-s
  -mlittle-endian
  -mfloat-abi=soft
  -mthumb
  -mthumb-interwork
  --specs=nano.specs
  -std=c++11
  -fpermissive
  -fno-use-cxa-atexit
  -fno-strict-aliasing
  -fno-rtti
  -fno-exceptions
  -ffunction-sections
  -fdata-sections
  -DHP39
  -DKHICAS
  -DHAVE_CONFIG_H
)

add_executable(sys.elf ${SYS_SRCS} $<TARGET_OBJECTS:calc_engine>)

set(BUILD_STAMP "Development build" CACHE STRING "Build stamp shown in the system UI")

# Generate the CJK glyph table (16x16 1bpp + 12x12 4bpp AA) from UTF-8 UI strings at build time.
find_program(UV uv)
if(NOT UV)
  message(FATAL_ERROR "uv not found: it is required to generate the CJK glyph table from UI_Chinese.h. Install uv or add it to PATH.")
endif()

set(CJK_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/cjk_gen)
add_custom_command(
  OUTPUT ${CJK_GEN_DIR}/cjk_font_data.h
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CJK_GEN_DIR}
  COMMAND ${UV} run -q --project ${CMAKE_SOURCE_DIR}/Scripts python
          ${CMAKE_SOURCE_DIR}/Scripts/gen_cjk_font.py
          --source ${CMAKE_CURRENT_SOURCE_DIR}/UI/Lang/UI_Chinese.h
          --write ${CJK_GEN_DIR}/cjk_font_data.h
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/UI/Lang/UI_Chinese.h
          ${CMAKE_SOURCE_DIR}/Scripts/gen_cjk_font.py
  COMMENT "Generating CJK glyph table cjk_font_data.h from UI_Chinese.h (UTF-8)"
  VERBATIM
)
add_custom_target(gen_cjk DEPENDS ${CJK_GEN_DIR}/cjk_font_data.h)
add_dependencies(sys.elf gen_cjk)
include_directories(${CJK_GEN_DIR})

configure_file(
  ${CMAKE_SOURCE_DIR}/Script/sys_ld.script.in
  ${CMAKE_CURRENT_BINARY_DIR}/sys_ld.script
  @ONLY
)

set(LINKER_SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/sys_ld.script)
target_link_options(sys.elf PRIVATE
  --specs=nano.specs
  -nostartfiles
  -mthumb
  -mthumb-interwork
  "LINKER:-T,${LINKER_SCRIPT}"
  "LINKER:--gc-sections"
  "LINKER:--stub-group-size=65536"
  "LINKER:-Map=${CMAKE_CURRENT_BINARY_DIR}/sys.map"
  "LINKER:-u,_printf_float"
  "LINKER:-u,_scanf_float"
)
set_property(TARGET sys.elf APPEND PROPERTY LINK_DEPENDS ${LINKER_SCRIPT})

target_compile_options(sys.elf PRIVATE
  -mtune=arm926ej-s
  -mcpu=arm926ej-s
  -mlittle-endian
  -mfloat-abi=soft
  -mthumb
  -mthumb-interwork
  --specs=nano.specs
  -Os
  -pipe
  -ffunction-sections
  -fdata-sections
  -DHP39
  -Wno-deprecated-declarations
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-register>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-template-id-cdtor>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-enum-enum-conversion>
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-use-cxa-atexit;-fno-threadsafe-statics>
)

# Keep ARM-mode assembly / 16-bit SWI / CPSR-access files in ARM mode
set_source_files_properties(
  ${CMAKE_CURRENT_SOURCE_DIR}/Core/sys_startup.S
  ${CMAKE_CURRENT_SOURCE_DIR}/Core/init.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Utils/sys_llapi.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Crash/CrashLog.cpp
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port/port.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port/portISR.c
  PROPERTIES COMPILE_OPTIONS "-marm;-mthumb-interwork"
)

# Compile ultra-hot System kernel, allocator lock, and 2D math typesetter in ARM -O2
set_source_files_properties(
  ${CMAKE_CURRENT_SOURCE_DIR}/Core/SysIRQ.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Utils/newlib_stub.cpp
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/tasks.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/queue.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/list.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/memory/memMang.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcPretty.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/calc/CalcNaturalEdit.cpp
  PROPERTIES COMPILE_OPTIONS "-marm;-mthumb-interwork;-O2"
)

set_property(TARGET sys.elf PROPERTY CXX_STANDARD 20)
set_property(TARGET sys.elf PROPERTY CXX_STANDARD_REQUIRED ON)

target_link_libraries(sys.elf
  -Wl,--start-group
  giac_cas
  tommath_hp39
  -lstdc++_nano
  -lc_nano
  -lm
  -lgcc
  -Wl,--end-group
)

# build time in UTC ISO 8601
string(REPLACE "\\" "\\\\" BUILD_STAMP_ESCAPED "${BUILD_STAMP}")
string(REPLACE "\"" "\\\"" BUILD_STAMP_ESCAPED "${BUILD_STAMP_ESCAPED}")
FILE (WRITE ${CMAKE_BINARY_DIR}/timestamp.cmake "STRING(TIMESTAMP TIMEZ UTC)\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(WRITE timestamp.h \"#ifndef TIMESTAMP_H\\n\")\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(APPEND timestamp.h \"#define TIMESTAMP_H\\n\\n\")\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(APPEND timestamp.h \"#define _TIMEZ_ \\\"\${TIMEZ}\\\"\\n\\n\")\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(APPEND timestamp.h \"#endif // TIMESTAMP_H\\n\")\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(WRITE UI_build_stamp.h \"#pragma once\\n\")\n")
FILE (APPEND ${CMAKE_BINARY_DIR}/timestamp.cmake "FILE(APPEND UI_build_stamp.h \"#define BUILD_STAMP \\\"${BUILD_STAMP_ESCAPED}\\\"\\n\")\n")

ADD_CUSTOM_TARGET (
    timestamp
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/timestamp.cmake
    DEPENDS ${CMAKE_BINARY_DIR}/timestamp.cmake)

include_directories(${CMAKE_CURRENT_BINARY_DIR})
add_dependencies(sys.elf timestamp)

add_custom_command(TARGET sys.elf POST_BUILD
    COMMAND arm-none-eabi-size ${CMAKE_CURRENT_BINARY_DIR}/sys.elf
)

add_custom_target(
  ExistOS.sys ALL
  COMMAND ${CMAKE_OBJCOPY} -I elf32-little -O binary -R .note -R .comment -S ${CMAKE_CURRENT_BINARY_DIR}/sys.elf ${CMAKE_CURRENT_BINARY_DIR}/ExistOS.sys
  DEPENDS sys.elf
)

if(PYTHON3_EXECUTABLE)
  add_custom_target(
    check-memory-layout
    COMMAND ${PYTHON3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/Scripts/check_memory_layout.py ${CMAKE_CURRENT_BINARY_DIR}/sys.elf
    DEPENDS sys.elf
  )
endif()

add_custom_target(
  edb_flash_sys
  COMMAND ${EDB_EXECUTABLE} -r -s -f ${CMAKE_CURRENT_BINARY_DIR}/ExistOS.sys 1984
  DEPENDS ExistOS.sys ${EDB_HOST_DEP}
)

add_dependencies(edb_flash_sys timestamp)
