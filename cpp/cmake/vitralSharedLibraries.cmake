# Gives a program built outside the shared tree cpp/build the libraries of
# that tree: the one file of each library, in the build folder of its module
# (cpp/base/build/libvitral_base.so, cpp/opengl4/build/...), which every
# program uses. A program never compiles a copy of a library.
#
#   include(".../cpp/cmake/vitralSharedLibraries.cmake")
#   vitral_use_shared_libraries(base glfw opengl4)
#
# Each name is a module (base, glfw, glut, opengl1, opengl4, vulkan14, xlib, cocoa,
# alsa, oss, coreaudio, mpg123, vorbis, avcodec), or audio or window, the sound and the
# window libraries of the platform; it gives the target vitral_<name> (and, for the
# library of the platform, vitral_audio or vitral_window, as add_subdirectory
# of its module does). Inside the
# shared tree the targets exist and nothing is imported. Outside it:
#
# - The shared tree is configured when it has not been yet, with
#   VITRAL_SHARED_CONFIGURE_ARGUMENTS (by default -DWITH_JPEG=ON, as
#   cpp/scripts/compile.sh does).
# - Building the program builds first (incrementally, with one job per CPU)
#   the libraries it imports in the shared tree, so a change in Vitral
#   reaches it.
#
# VITRAL_CPP_BUILD_DIR (environment) names another shared tree.

if(DEFINED ENV{VITRAL_CPP_BUILD_DIR})
    set(_VITRAL_SHARED_BUILD_DIR "$ENV{VITRAL_CPP_BUILD_DIR}")
else()
    set(_VITRAL_SHARED_BUILD_DIR "${CMAKE_CURRENT_LIST_DIR}/../build")
endif()
get_filename_component(_VITRAL_SHARED_BUILD_DIR "${_VITRAL_SHARED_BUILD_DIR}" ABSOLUTE)
set(VITRAL_SHARED_BUILD_DIR "${_VITRAL_SHARED_BUILD_DIR}" CACHE PATH
    "Build tree of cpp/ whose libraries the program uses")
set(VITRAL_SHARED_CONFIGURE_ARGUMENTS "-DWITH_JPEG=ON" CACHE STRING
    "Options of the configuration of the shared tree, when the program configures it")
get_filename_component(_VITRAL_SHARED_CPP_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(VITRAL_SHARED_CPP_DIR "${_VITRAL_SHARED_CPP_DIR}" CACHE INTERNAL "The cpp/ folder of Vitral")

# Configures the shared tree when it has no configuration
function(_vitral_configure_shared_tree)
    if(EXISTS "${VITRAL_SHARED_BUILD_DIR}/CMakeCache.txt")
        # Another process may be configuring it: wait until it ends (the
        # lock of cpp/CMakeLists.txt, which the configuration below takes)
        file(LOCK "${VITRAL_SHARED_BUILD_DIR}/vitralConfigure.lock" GUARD FUNCTION TIMEOUT 900)
        return()
    endif()
    message(STATUS "Vitral: configuring the shared tree ${VITRAL_SHARED_BUILD_DIR}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${VITRAL_SHARED_CPP_DIR}" -B "${VITRAL_SHARED_BUILD_DIR}"
                ${VITRAL_SHARED_CONFIGURE_ARGUMENTS}
        RESULT_VARIABLE _result
        OUTPUT_VARIABLE _output
        ERROR_VARIABLE _output)
    if(NOT _result EQUAL 0)
        message(FATAL_ERROR "Vitral: the shared tree ${VITRAL_SHARED_BUILD_DIR} could not be configured:\n${_output}")
    endif()
endfunction()

# The target that builds, in the shared tree, the libraries the program imports
function(_vitral_build_in_shared_tree library)
    if(NOT TARGET vitral_shared_libraries)
        cmake_host_system_information(RESULT _jobs QUERY NUMBER_OF_LOGICAL_CORES)
        if(NOT _jobs GREATER 0)
            set(_jobs 1)
        endif()
        # The build of the shared tree is a build of its own: it does not
        # take part in the job server of the build that runs it
        add_custom_target(vitral_shared_libraries
            COMMAND "${CMAKE_COMMAND}" -E env --unset=MAKEFLAGS --unset=MFLAGS --unset=MAKELEVEL
                    "${CMAKE_COMMAND}" --build "${VITRAL_SHARED_BUILD_DIR}" --parallel ${_jobs}
                    --target "$<TARGET_PROPERTY:vitral_shared_libraries,VITRAL_LIBRARIES>"
            COMMAND_EXPAND_LISTS
            COMMENT "Building the Vitral libraries in ${VITRAL_SHARED_BUILD_DIR}"
            VERBATIM)
    endif()
    set_property(TARGET vitral_shared_libraries APPEND PROPERTY VITRAL_LIBRARIES ${library})
    add_dependencies(${library} vitral_shared_libraries)
endfunction()

function(vitral_use_shared_libraries)
    foreach(_name ${ARGN})
        if(TARGET vitral_${_name})
            continue()
        endif()
        _vitral_configure_shared_tree()
        set(_file "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_${_name}.cmake")
        if(NOT EXISTS "${_file}")
            message(FATAL_ERROR
                "Vitral: the shared tree ${VITRAL_SHARED_BUILD_DIR} has no vitral_${_name} on this machine "
                "(see the configure output of ${VITRAL_SHARED_CPP_DIR})")
        endif()
        # The imported targets that the interface of each library names
        if(_name STREQUAL "base")
            find_package(Threads REQUIRED)
        elseif(_name STREQUAL "glfw")
            find_package(glfw3 REQUIRED)
        elseif(_name MATCHES "^opengl[14]$" OR _name STREQUAL "glut")
            # The OpenGL of libglvnd, as the shared tree uses (cpp/CMakeLists.txt)
            if(UNIX AND NOT APPLE AND NOT DEFINED OpenGL_GL_PREFERENCE)
                set(OpenGL_GL_PREFERENCE GLVND)
            endif()
            find_package(OpenGL REQUIRED)
        endif()
        if(_name STREQUAL "vulkan14")
            find_package(Vulkan REQUIRED)
        endif()
        if(_name STREQUAL "glut")
            find_package(GLUT REQUIRED)
        endif()
        include("${_file}")
        # The library itself, behind the aliases audio and window
        set(_library vitral_${_name})
        get_target_property(_aliased ${_library} ALIASED_TARGET)
        if(_aliased)
            set(_library ${_aliased})
        else()
            set_target_properties(${_library} PROPERTIES IMPORTED_GLOBAL TRUE)
        endif()
        _vitral_build_in_shared_tree(${_library})
        # As add_subdirectory of the module does, the library of the platform
        # (vitral_audio or vitral_window) when the module is that library
        foreach(_alias audio window)
            set(_aliasFile "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_${_alias}.cmake")
            if(NOT TARGET vitral_${_alias} AND EXISTS "${_aliasFile}")
                file(STRINGS "${_aliasFile}" _aliasLine REGEX "ALIAS ${_library}\\)")
                if(_aliasLine)
                    include("${_aliasFile}")
                endif()
            endif()
        endforeach()
    endforeach()
endfunction()
