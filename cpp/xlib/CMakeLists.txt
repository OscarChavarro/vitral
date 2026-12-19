cmake_minimum_required(VERSION 3.10)
project(vitral_xlib CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()


# Xlib backend of the framebuffer GUI of the base library
# (vsdk/toolkit/gui/framebuffer): one top-level window drawn with Xlib
# primitives and core fonts, and its keyboard and pointer input; and the keys of
# the keyboard by their positions (vsdk/toolkit/gui/xlib/XlibKeyboard), for the
# programs that have a window of their own. It depends
# only on libX11, as the svgalib backend depends only on svgalib: no Xt, no
# widget set, no OpenGL. Where libXext has the MIT-SHM extension it is also
# linked, so that images go through shared memory on local displays; without
# it the library is built with Xlib images only.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(X11 REQUIRED)

add_library(vitral_xlib SHARED
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibFramebuffer.cpp
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibInput.cpp
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibSharedImage.cpp
    src/main/vsdk/toolkit/gui/xlib/XlibKeyboard.cpp
)

target_include_directories(vitral_xlib PUBLIC src/main ${X11_INCLUDE_DIR})
target_include_directories(vitral_xlib PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_libraries(vitral_xlib PUBLIC ${X11_LIBRARIES})
target_link_libraries(vitral_xlib PRIVATE vitral_base)
if(X11_XShm_INCLUDE_PATH AND X11_Xext_LIB)
    target_compile_definitions(vitral_xlib PRIVATE VITRAL_XLIB_WITH_MIT_SHM)
    target_include_directories(vitral_xlib PRIVATE ${X11_XShm_INCLUDE_PATH})
    target_link_libraries(vitral_xlib PRIVATE ${X11_Xext_LIB})
else()
    message(STATUS "vitral_xlib: MIT-SHM (libXext) not found, images go through the X connection")
endif()
if(NOT APPLE)
    target_link_options(vitral_xlib PRIVATE "-Wl,--no-undefined")
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_xlib_tests src/test/XlibFramebufferTest.cpp src/test/XlibKeyboardTest.cpp)
    target_link_libraries(vitral_xlib_tests PRIVATE vitral_xlib vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_xlib_tests PROPERTIES LABELS graphics)
endif()
