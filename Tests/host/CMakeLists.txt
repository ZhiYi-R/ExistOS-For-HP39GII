cmake_minimum_required(VERSION 3.16)
project(ExistOSHostTests LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

set(REPOSITORY_ROOT ${CMAKE_CURRENT_LIST_DIR}/../..)
set(HOST_STUBS ${CMAKE_CURRENT_LIST_DIR}/stubs)

find_program(HOST_UV uv REQUIRED)
set(CJK_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/cjk_gen)
add_custom_command(
    OUTPUT ${CJK_GEN_DIR}/cjk_font_data.h
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CJK_GEN_DIR}
    COMMAND ${HOST_UV} run -q --project ${REPOSITORY_ROOT}/Scripts python
        ${REPOSITORY_ROOT}/Scripts/gen_cjk_font.py
        --source ${REPOSITORY_ROOT}/System/UI/Lang/UI_Chinese.h
        --write ${CJK_GEN_DIR}/cjk_font_data.h
    DEPENDS ${REPOSITORY_ROOT}/System/UI/Lang/UI_Chinese.h
        ${REPOSITORY_ROOT}/Scripts/gen_cjk_font.py
    VERBATIM)
add_custom_target(host_test_cjk_data DEPENDS ${CJK_GEN_DIR}/cjk_font_data.h)

add_executable(test_flash_range test_flash_range.cpp)
target_include_directories(test_flash_range PRIVATE ${REPOSITORY_ROOT})
add_test(NAME flash_range COMMAND test_flash_range)

add_executable(test_systemfs test_systemfs.cpp
    ${REPOSITORY_ROOT}/System/Drivers/SystemFs.cpp)
target_include_directories(test_systemfs PRIVATE
    ${HOST_STUBS}
    ${REPOSITORY_ROOT}/External/FreeRTOS/System/include
    ${REPOSITORY_ROOT}/System/Fs)
add_test(NAME systemfs COMMAND test_systemfs)

add_executable(test_vromloader test_vromloader.cpp)
target_include_directories(test_vromloader PRIVATE
    ${HOST_STUBS}
    ${REPOSITORY_ROOT}/External/FreeRTOS/System/include
    ${REPOSITORY_ROOT}/System/Core)
add_test(NAME vromloader COMMAND test_vromloader)

add_executable(test_uicore test_uicore.cpp
    ${REPOSITORY_ROOT}/fonts/vgafont.c)
add_dependencies(test_uicore host_test_cjk_data)
target_include_directories(test_uicore PRIVATE
    ${HOST_STUBS}
    ${REPOSITORY_ROOT}/External/FreeRTOS/System/include
    ${REPOSITORY_ROOT}/System/Drivers
    ${REPOSITORY_ROOT}/System/UI/Core
    ${REPOSITORY_ROOT}/System/UI/Screens
    ${REPOSITORY_ROOT}/System/UI/Lang
    ${REPOSITORY_ROOT}/fonts
    ${CMAKE_CURRENT_BINARY_DIR}/cjk_gen)
add_test(NAME uicore COMMAND test_uicore)

add_executable(test_natural_edit test_natural_edit.cpp
    ${REPOSITORY_ROOT}/System/Apps/user/calc/CalcNaturalEdit.cpp
    ${REPOSITORY_ROOT}/fonts/vgafont.c)
add_dependencies(test_natural_edit host_test_cjk_data)
target_include_directories(test_natural_edit PRIVATE
    ${HOST_STUBS}
    ${REPOSITORY_ROOT}/External/FreeRTOS/System/include
    ${REPOSITORY_ROOT}/System/Drivers
    ${REPOSITORY_ROOT}/System/UI/Core
    ${REPOSITORY_ROOT}/System/UI/Screens
    ${REPOSITORY_ROOT}/System/UI/Lang
    ${REPOSITORY_ROOT}/System/Apps/user/calc
    ${REPOSITORY_ROOT}/fonts
    ${CMAKE_CURRENT_BINARY_DIR}/cjk_gen)
add_test(NAME natural_edit COMMAND test_natural_edit)
