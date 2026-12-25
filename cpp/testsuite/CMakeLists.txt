# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

add_subdirectory(_APITests)
add_subdirectory(OpenGL4Examples)
if(TARGET vitral_vulkan14)
  add_subdirectory(Vulkan14Examples)
endif()
add_subdirectory(OfflineExamples)
add_subdirectory(Tools)
add_subdirectory(ApplicationCases)
add_subdirectory(VGAExamples)
