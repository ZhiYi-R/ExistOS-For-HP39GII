# KhiCAS application CMakeLists.txt

# 添加源文件
aux_source_directory(. KHICAS_SRCS)

# 创建静态库
add_library(khicas_lib STATIC ${KHICAS_SRCS})

# 设置库属性
target_include_directories(khicas_lib PUBLIC
    .
    ${CMAKE_SOURCE_DIR}/External/KhiCAS/khicas/
)

# khicas_repl.cpp includes giac headers directly, so it needs the same defines
# and include paths as the prebuilt libcas/libgmp/libtommath archives. Key on the
# absolute path because aux_source_directory() populates "./name".
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/khicas_repl.cpp PROPERTIES
    COMPILE_DEFINITIONS "KHICAS;HAVE_CONFIG_H")
target_include_directories(khicas_lib PRIVATE
    ${CMAKE_SOURCE_DIR}/External/LibTomMath/libtommath-0.39)

# Compile the KhiCAS GUI sources with the same ABI flags as the prebuilt CAS libraries.
set(KHICAS_GUI_SRCS
    ${CMAKE_SOURCE_DIR}/External/KhiCAS/khicas/kdisplay.cc
    ${CMAKE_SOURCE_DIR}/External/KhiCAS/khicas/kadd.cc
    ${CMAKE_SOURCE_DIR}/External/KhiCAS/khicas/file.cc
)
target_sources(khicas_lib PRIVATE ${KHICAS_GUI_SRCS})
set_source_files_properties(${KHICAS_GUI_SRCS} PROPERTIES
    COMPILE_DEFINITIONS "KHICAS;HAVE_CONFIG_H"
    COMPILE_OPTIONS "-std=gnu++11;-fpermissive;-fno-rtti;-fno-exceptions;-fno-use-cxa-atexit;-fno-strict-aliasing;-Wno-narrowing")

# khicas_cjk.cpp needs System/UI/Core (cjk_font.h) and the generated cjk_font_data.h directory.
target_include_directories(khicas_lib PRIVATE
    ${CMAKE_SOURCE_DIR}/System/UI/Core
    ${CMAKE_BINARY_DIR}/System/cjk_gen)

# 编译选项
target_compile_options(khicas_lib PRIVATE
    -mtune=arm926ej-s
    -mcpu=arm926ej-s
    -mlittle-endian
    -mfloat-abi=soft
    -marm
    -Os
    -pipe
    -DHP39
)

# 屏蔽 KhiCAS 头文件引发的废弃 API 警告（C++20 下旧代码常见）
target_compile_options(khicas_lib PRIVATE
    -Wno-deprecated-declarations
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-register>
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-template-id-cdtor>
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-enum-enum-conversion>
)