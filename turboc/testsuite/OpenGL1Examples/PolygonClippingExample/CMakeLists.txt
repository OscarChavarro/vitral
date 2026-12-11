# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Part of testsuite/OpenGL1Examples/CMakeLists.txt (CMake 2.4 syntax)
set(EXECUTABLE_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(PolygonClippingExample
    src/PolygonClippingExample.cpp
    src/model/PolygonClippingFixtures.cpp
    src/options/PolygonClippingExampleOptions.cpp
    src/render/PolygonClippingHudRenderer.cpp
    src/render/PolygonTriangularRenderer.cpp
)

target_link_libraries(PolygonClippingExample ${VITRAL_OPENGL1_EXAMPLES_LIBRARIES})
