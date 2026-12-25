# Compiles GLSL shaders to SPIR-V at build time, with glslc. No SPIR-V is
# ever committed.
#
#   vitral_compile_vulkan_shaders(<target> SRC <dir> DST <dir>
#       [INCLUDES <dir>...])
#
# Every shader stage file (*.comp, *.rgen, *.frag, ...) under SRC, in any
# subdirectory, gives DST/<file name>.spv: names must be unique. SRC is the
# include path of the headers (*.glsl), followed by INCLUDES: another project
# gives there the etc/vulkanShaders of Vitral, to use its modules. A stage file may ask for variants with
# lines like
#
#   // variant: <suffix> <macro definitions...>
#
# and gives, besides <name>.spv, one <name>.<suffix>.spv per line, compiled
# with those macros (each as -DNAME or -DNAME=VALUE).

function(vitral_compile_vulkan_shaders target)
    cmake_parse_arguments(SHADERS "" "SRC;DST" "INCLUDES" ${ARGN})
    set(_patterns)
    foreach(_stage comp frag geom mesh rahit rcall rchit rgen rint rmiss task tesc tese vert)
        list(APPEND _patterns "${SHADERS_SRC}/*.${_stage}")
    endforeach()
    file(GLOB_RECURSE _sources CONFIGURE_DEPENDS ${_patterns})
    set(_header_patterns)
    set(_include_flags)
    foreach(_include "${SHADERS_SRC}" ${SHADERS_INCLUDES})
        list(APPEND _header_patterns "${_include}/*.glsl")
        list(APPEND _include_flags -I "${_include}")
    endforeach()
    file(GLOB_RECURSE _headers CONFIGURE_DEPENDS ${_header_patterns})

    set(_outputs)
    set(_names)
    foreach(_source ${_sources})
        get_filename_component(_name "${_source}" NAME)
        if(_name IN_LIST _names)
            message(FATAL_ERROR "Two shaders named ${_name} under ${SHADERS_SRC}")
        endif()
        list(APPEND _names "${_name}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_source}")

        file(STRINGS "${_source}" _variants REGEX "^// variant: ")
        foreach(_variant "" ${_variants})
            set(_output "${SHADERS_DST}/${_name}.spv")
            set(_definitions)
            if(NOT _variant STREQUAL "")
                string(REPLACE "// variant: " "" _variant "${_variant}")
                separate_arguments(_words UNIX_COMMAND "${_variant}")
                list(GET _words 0 _suffix)
                list(REMOVE_AT _words 0)
                set(_output "${SHADERS_DST}/${_name}.${_suffix}.spv")
                foreach(_word ${_words})
                    list(APPEND _definitions "-D${_word}")
                endforeach()
            endif()
            add_custom_command(
                OUTPUT "${_output}"
                COMMAND ${CMAKE_COMMAND} -E make_directory "${SHADERS_DST}"
                COMMAND "${Vulkan_GLSLC_EXECUTABLE}" -g -Werror --target-env=vulkan1.4
                        ${_definitions} ${_include_flags} -o "${_output}" "${_source}"
                MAIN_DEPENDENCY "${_source}"
                DEPENDS ${_headers}
                VERBATIM)
            list(APPEND _outputs "${_output}")
        endforeach()
    endforeach()
    add_custom_target(${target} DEPENDS ${_outputs})
endfunction()
