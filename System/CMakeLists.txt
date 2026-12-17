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

list(REMOVE_ITEM SYS_SRCS ./Utils/khicas_launch.cpp)
list(APPEND SYS_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/Core/sys_startup.S)

add_executable(sys.elf ${SYS_SRCS})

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

# Compile ultra-hot System kernel & allocator lock in ARM -O2
set_source_files_properties(
  ${CMAKE_CURRENT_SOURCE_DIR}/Core/SysIRQ.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Utils/newlib_stub.cpp
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/tasks.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/queue.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/core/list.c
  ${CMAKE_SOURCE_DIR}/External/FreeRTOS/System/memory/memMang.c
  PROPERTIES COMPILE_OPTIONS "-marm;-mthumb-interwork;-O2"
)

set_property(TARGET sys.elf PROPERTY CXX_STANDARD 20)
set_property(TARGET sys.elf PROPERTY CXX_STANDARD_REQUIRED ON)

target_link_libraries(sys.elf
  -Wl,--start-group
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
