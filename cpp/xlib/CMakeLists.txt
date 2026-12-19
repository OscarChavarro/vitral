cmake_minimum_required(VERSION 3.10)
project(vitral_xlib CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()


# The X Window System for the base library, without Xt, widget sets nor OpenGL:
#
#   vsdk/toolkit/gui/xlib         its input events as the ones of Vitral
#                                 (XlibSystem), also for the Xt layer, and the keys
#                                 of the keyboard by their positions (XlibKeyboard)
#   vsdk/toolkit/gui/framebuffer/xlib  the Xlib backend of the framebuffer GUI: one
#                                 window drawn with Xlib primitives and core fonts
#   vsdk/toolkit/gui/window/xlib  the video driver and the message box of
#                                 vsdk/toolkit/gui/window: the native window of the
#                                 programs that draw their own pixels, such as a game
#
# The first two depend only on libX11, and on libXext where it has the MIT-SHM
# extension, so that images go through shared memory on local displays. The window
# also needs XRandR (the displays), XInput 2 (the relative motion of the mouse) and
# XCB with MIT-SHM (its pixels): without them the library is built without it.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(X11 REQUIRED)

add_library(vitral_xlib SHARED
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibFramebuffer.cpp
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibInput.cpp
    src/main/vsdk/toolkit/gui/framebuffer/xlib/XlibSharedImage.cpp
    src/main/vsdk/toolkit/gui/xlib/XlibKeyboard.cpp
    src/main/vsdk/toolkit/gui/xlib/XlibSystem.cpp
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

# The window
find_path(XCB_SHM_INCLUDE_PATH xcb/shm.h HINTS ${X11_INCLUDE_DIR})
find_library(XCB_LIBRARY xcb HINTS /opt/X11/lib)
find_library(XCB_SHM_LIBRARY xcb-shm HINTS /opt/X11/lib)
if(X11_Xrandr_FOUND AND X11_Xi_FOUND AND XCB_LIBRARY AND XCB_SHM_LIBRARY AND XCB_SHM_INCLUDE_PATH)
    set(VITRAL_XLIB_HAS_WINDOW TRUE)
    target_sources(vitral_xlib PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XcbWindowImage.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XcbWindowSurface.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibDisplays.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibMessageBox.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibVideoDriver.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibWindowEvents.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibWindowState.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/gui/window/xlib/XlibWindowTitle.cpp
    )
    target_include_directories(vitral_xlib PRIVATE
        ${X11_Xrandr_INCLUDE_PATH} ${X11_Xi_INCLUDE_PATH} ${XCB_SHM_INCLUDE_PATH})
    target_link_libraries(vitral_xlib PRIVATE
        ${X11_Xrandr_LIB} ${X11_Xi_LIB} ${XCB_SHM_LIBRARY} ${XCB_LIBRARY})
    # The window library of the platform, for the programs that name none
    if(NOT TARGET vitral_window)
        add_library(vitral_window ALIAS vitral_xlib)
    endif()
else()
    set(VITRAL_XLIB_HAS_WINDOW FALSE)
    message(STATUS "vitral_xlib: built without its window: install XRandR, XInput 2 and XCB with MIT-SHM "
        "(libxrandr-dev, libxi-dev, libxcb-shm0-dev)")
endif()

if(NOT APPLE)
    target_link_options(vitral_xlib PRIVATE "-Wl,--no-undefined")
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_xlib_tests src/test/XlibFramebufferTest.cpp src/test/XlibKeyboardTest.cpp
        src/test/XlibSystemTest.cpp)
    if(VITRAL_XLIB_HAS_WINDOW)
        target_sources(vitral_xlib_tests PRIVATE src/test/XlibVideoDriverTest.cpp)
    endif()
    target_link_libraries(vitral_xlib_tests PRIVATE vitral_xlib vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_xlib_tests PROPERTIES LABELS graphics)
endif()
