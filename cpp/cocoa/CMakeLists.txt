cmake_minimum_required(VERSION 3.16)
project(vitral_cocoa CXX OBJCXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# macOS for the base library, as vitral_xlib is the X Window System:
#
#   vsdk/toolkit/gui/cocoa         the events of the keyboard and the mouse as the
#                                  ones of Vitral (CocoaSystem), and the keys by
#                                  their positions (CocoaKeyboard), and the
#                                  shortcuts of the system (CocoaSystemShortcuts)
#   vsdk/toolkit/gui/window/cocoa  the video driver and the message box of
#                                  vsdk/toolkit/gui/window: the native window of the
#                                  programs that draw their own pixels, such as a game
#
# It depends only on the frameworks Cocoa, QuartzCore and IOSurface, which every
# macOS has. The only Objective-C++ is CocoaWindowBridge.mm, compiled with ARC.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 11)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

add_library(vitral_cocoa SHARED
    src/main/vsdk/toolkit/gui/cocoa/CocoaKeyboard.cpp
    src/main/vsdk/toolkit/gui/cocoa/CocoaSystem.cpp
    src/main/vsdk/toolkit/gui/cocoa/CocoaSystemShortcuts.cpp
    src/main/vsdk/toolkit/gui/window/cocoa/CocoaMessageBox.cpp
    src/main/vsdk/toolkit/gui/window/cocoa/CocoaVideoDriver.cpp
    src/main/vsdk/toolkit/gui/window/cocoa/CocoaWindowBridge.mm
    src/main/vsdk/toolkit/gui/window/cocoa/CocoaWindowSurface.cpp
)
set_source_files_properties(src/main/vsdk/toolkit/gui/window/cocoa/CocoaWindowBridge.mm PROPERTIES
    COMPILE_OPTIONS -fobjc-arc)

target_include_directories(vitral_cocoa PUBLIC src/main)
target_include_directories(vitral_cocoa PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_libraries(vitral_cocoa PUBLIC "-framework Cocoa" "-framework QuartzCore" "-framework IOSurface")
target_link_libraries(vitral_cocoa PRIVATE vitral_base)

# The window library of the platform, for the programs that name none
if(NOT TARGET vitral_window)
    add_library(vitral_window ALIAS vitral_cocoa)
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_cocoa_tests src/test/CocoaKeyboardTest.cpp src/test/CocoaSystemTest.cpp)
    target_link_libraries(vitral_cocoa_tests PRIVATE vitral_cocoa vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_cocoa_tests)
endif()
