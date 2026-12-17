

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

set(TOMMATH_SRC_DIR ${CMAKE_SOURCE_DIR}/External/LibTomMath)
set(KHICAS_SRC_DIR  ${CMAKE_SOURCE_DIR}/External/KhiCAS)

include_directories(${CMAKE_SOURCE_DIR}/External/FatFs)
include_directories(${TOMMATH_SRC_DIR})
include_directories(${KHICAS_SRC_DIR})
include_directories(./Apps/user/khicas)


aux_source_directory(./Core                                          SYS_SRCS)
aux_source_directory(./Drivers                                       SYS_SRCS)
aux_source_directory(./UI                                            SYS_SRCS)
aux_source_directory(./UI/Core                                       SYS_SRCS)
aux_source_directory(./UI/Screens                                    SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/fonts                                      SYS_SRCS)
aux_source_directory(./UI/Lang                                       SYS_SRCS)
aux_source_directory(./Utils                                         SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core                SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port                SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/memory              SYS_SRCS)
aux_source_directory(./Fs                                           SYS_SRCS)
aux_source_directory(${CMAKE_SOURCE_DIR}/External/FatFs                              SYS_SRCS)
aux_source_directory(./Crash                                         SYS_SRCS)

list(APPEND SYS_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/Core/getentropy.cpp)

add_subdirectory(${CMAKE_SOURCE_DIR}/External/TJpgDec tjpgd)
add_subdirectory(Apps/user/khicas)

add_executable(sys.elf ${SYS_SRCS})

set(BUILD_STAMP "Development build" CACHE STRING "Build stamp shown in the system UI")

# Generate the CJK glyph table from UTF-8 UI and KhiCAS strings at build time.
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
          --source ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/khicas/khicas_zh.h
          --source ${KHICAS_SRC_DIR}/kdisplay.cc
          --write ${CJK_GEN_DIR}/cjk_font_data.h
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/UI/Lang/UI_Chinese.h
          ${CMAKE_CURRENT_SOURCE_DIR}/Apps/user/khicas/khicas_zh.h
          ${KHICAS_SRC_DIR}/kdisplay.cc
          ${CMAKE_SOURCE_DIR}/Scripts/gen_cjk_font.py
  COMMENT "Generating CJK glyph table cjk_font_data.h from UI_Chinese.h (UTF-8)"
  VERBATIM
)
add_custom_target(gen_cjk DEPENDS ${CJK_GEN_DIR}/cjk_font_data.h)
add_dependencies(sys.elf gen_cjk)
# khicas_lib compiles khicas_cjk.cpp, which includes the generated table; make it
# wait for gen_cjk (the target is defined here, not in the khicas subdirectory).
add_dependencies(khicas_lib gen_cjk)
include_directories(${CJK_GEN_DIR})
# -----------------------------------------------------------------------------

configure_file(
  ${CMAKE_SOURCE_DIR}/Script/sys_ld.script.in
  ${CMAKE_CURRENT_BINARY_DIR}/sys_ld.script
  @ONLY
)

set(LINKER_SCRIPT 
${CMAKE_CURRENT_BINARY_DIR}/sys_ld.script
)
set(LINKER_FLAGS "SHELL:-mthumb -mthumb-interwork -T${LINKER_SCRIPT} -Wl,--gc-sections -Wl,--wrap=malloc -Wl,--wrap=free")
target_link_options(sys.elf PRIVATE ${LINKER_FLAGS})
set_property(TARGET sys.elf APPEND PROPERTY LINK_DEPENDS ${LINKER_SCRIPT})


target_compile_options(tjpgd PRIVATE -mtune=arm926ej-s -mcpu=arm926ej-s -mlittle-endian -mfloat-abi=soft -mthumb-interwork -mthumb -Os -ffunction-sections -fdata-sections)


target_compile_options(sys.elf PRIVATE -mtune=arm926ej-s -mcpu=arm926ej-s -mlittle-endian -mfloat-abi=soft -mthumb -mthumb-interwork
-Os -pipe
-ffunction-sections -fdata-sections
-DHP39
-Wno-deprecated-declarations
$<$<COMPILE_LANGUAGE:CXX>:-Wno-register>
$<$<COMPILE_LANGUAGE:CXX>:-Wno-template-id-cdtor>
$<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-enum-enum-conversion>
# Build first-party System C++ sources without exceptions, RTTI, atexit hooks,
# or thread-safe static guards (init.c walks __ctors and runs no dtors).
$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-use-cxa-atexit;-fno-threadsafe-statics>
)

# Keep low-level entry, IRQ/SWI vectors, 24-bit LLAPI SWI stubs, and FreeRTOS
# core/port (which expands ARM-mode SWI 0 portYIELD) in ARM mode with interwork.
file(GLOB SYS_ARM_FREERTOS_SRCS
    "${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/*.c"
    "${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/port/*.c"
)
set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/SysIRQ.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Utils/sys_llapi.c
    ${SYS_ARM_FREERTOS_SRCS}
    PROPERTIES COMPILE_OPTIONS "-marm"
)

set_property(TARGET sys.elf PROPERTY CXX_STANDARD 20)
set_property(TARGET sys.elf PROPERTY CXX_STANDARD_REQUIRED ON)

target_link_libraries(sys.elf -lm -lc -lrdimon -lgcc -lstdc++ -nostartfiles
tjpgd
# KhiCAS CAS core, LibTomMath, and khicas_lib have cyclic symbol references.
-Wl,--start-group
cas_lib
tommath_lib
khicas_lib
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
    ADD_DEPENDENCIES ${CMAKE_BINARY_DIR}/timestamp.cmake)

include_directories(${CMAKE_CURRENT_BINARY_DIR})
add_dependencies(sys.elf timestamp)

add_custom_command(TARGET sys.elf  POST_BUILD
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
