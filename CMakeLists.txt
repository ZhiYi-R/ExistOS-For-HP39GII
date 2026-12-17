cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE toolchain.cmake)
project(ExistOS-for-HP39gii VERSION 0.1.0)

option(EXISTOS_ENABLE_USB_CHARGING "Enable experimental USB NiMH battery charging (do NOT enable with alkaline cells)" OFF)
if(EXISTOS_ENABLE_USB_CHARGING)
    add_compile_definitions(CONFIG_ENABLE_USB_CHARGING=1)
else()
    add_compile_definitions(CONFIG_ENABLE_USB_CHARGING=0)
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_SHARED_LIBRARY_LINK_C_FLAGS "")
set(CMAKE_SHARED_LIBRARY_LINK_CXX_FLAGS "")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 11)


SET(BUILD_SHARED_LIBRARIES OFF)


include_directories(./)
include_directories(./Include)

find_program(PYTHON3_EXECUTABLE NAMES python3 python)

# Host-side flashing/packing tools. The firmware itself is cross-compiled, but
# elftosb/sbloader/edb must be native executables. Keep their build products in
# the CMake build tree instead of writing objects into tools/.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(ELFTOSB_EXECUTABLE ${CMAKE_SOURCE_DIR}/tools/sbtools_win/elftosb.exe)
    set(SBLOADER_EXECUTABLE ${CMAKE_SOURCE_DIR}/tools/sbtools_win/sb_loader.exe)
    set(EDB_EXECUTABLE ${CMAKE_SOURCE_DIR}/tools/edb.exe)
    set(SBTOOLS_HOST_DEP)
    set(EDB_HOST_DEP)
else()
    find_program(HOST_MAKE_PROGRAM NAMES make gmake REQUIRED)

    set(SBTOOLS_HOST_DEP sbtools-host)
    set(EDB_HOST_DEP edb-host)
    set(SBTOOLS_HOST_DIR ${CMAKE_BINARY_DIR}/host-tools/sbtools)
    add_custom_target(sbtools-host
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/tools/sbtools ${SBTOOLS_HOST_DIR}
        COMMAND ${HOST_MAKE_PROGRAM} -C ${SBTOOLS_HOST_DIR} elftosb sbloader
        COMMENT "Building native sbtools (elftosb/sbloader) in the build tree"
        VERBATIM)
    set(ELFTOSB_EXECUTABLE ${SBTOOLS_HOST_DIR}/elftosb)
    set(SBLOADER_EXECUTABLE ${SBTOOLS_HOST_DIR}/sbloader)

    set(EDB_HOST_DIR ${CMAKE_BINARY_DIR}/host-tools/edb-unix)
    add_custom_target(edb-host
        COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR}/tools/edb-unix -B ${EDB_HOST_DIR}
        COMMAND ${CMAKE_COMMAND} --build ${EDB_HOST_DIR} --target edb
        COMMENT "Building native edb in the build tree"
        VERBATIM)
    set(EDB_EXECUTABLE ${EDB_HOST_DIR}/edb)
endif()

add_subdirectory(System)
add_subdirectory(Bootloader)

option(EXISTOS_BUILD_HOST_TESTS "Build host-side regression tests" ON)
if(EXISTOS_BUILD_HOST_TESTS)
    find_program(HOST_CXX_COMPILER NAMES c++ g++ REQUIRED)
    add_custom_target(host-tests
        COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR}/Tests/host
                -B ${CMAKE_BINARY_DIR}/host-tests -G ${CMAKE_GENERATOR}
                -DCMAKE_CXX_COMPILER=${HOST_CXX_COMPILER}
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}/host-tests --parallel
        COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR}/host-tests --output-on-failure
        COMMENT "Building and running host-side regression tests"
        USES_TERMINAL
        VERBATIM)
endif()

