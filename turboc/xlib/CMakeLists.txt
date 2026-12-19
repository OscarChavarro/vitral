# 2.4 is still the minimum (legacy toolchains); CMake 3.12 and later also
# take the policies up to 3.5 (older versions ignore the "...3.5" part)
cmake_minimum_required(VERSION 2.4...3.5)
# C is enabled because FindX11 runs C checks in CMake 2.4
project(vitral_xlib_turboc C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Xlib layer of the toolkit: the input events of the X Window System as the
# vitral ones (vsdk/toolkit/gui/xlib/XlibSystem), for the programs that have
# their own window and for the Xt layer (vitral_xt) with any of its widget sets.
# It depends only on libX11.

# Legacy C++98 port: must build with old toolchains (e.g. CMake 2.4 and
# g++ 4.1 on Ubuntu 7.04), so only CMake 2.4 commands are used here.
# Requires base/build/libvitral_base (see scripts/compile.sh).
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++98 -Wall")

set(LIBRARY_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
set(VITRAL_BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../base")

find_package(X11)
if(NOT X11_FOUND)
    message(FATAL_ERROR "X11 development files not found")
endif(NOT X11_FOUND)
set(VITRAL_XLIB_SOURCES
    src/main/vsdk/toolkit/gui/xlib/XlibSystem.cpp
)

include_directories(src/main ${VITRAL_BASE_DIR}/src ${VITRAL_BASE_DIR}/src/main
    ${X11_INCLUDE_DIR})
link_directories(${VITRAL_BASE_DIR}/build)

add_library(vitral_xlib SHARED ${VITRAL_XLIB_SOURCES})

target_link_libraries(vitral_xlib vitral_base ${X11_LIBRARIES})

# Any symbol missing from the libraries given is a link error
if(NOT APPLE)
    set_target_properties(vitral_xlib PROPERTIES LINK_FLAGS "-Wl,--no-undefined")
endif(NOT APPLE)
