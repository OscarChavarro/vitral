# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Part of testsuite/OfflineExamples/CMakeLists.txt (CMake 2.4 syntax)
set(EXECUTABLE_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(triangulatePolygon2D
    src/triangulatePolygon2D.cpp
    src/ErrorReporter.cpp
    src/io/ImageExporter.cpp
    src/io/PolygonReader.cpp
    src/io/TriangulationPrinter.cpp
    src/model/PolygonModel.cpp
    src/model/PolygonTriangulationQuality.cpp
    src/model/RenderTransform.cpp
    src/options/CommandLineOptions.cpp
    src/options/PolygonTriangulationOptions.cpp
    src/options/TriangulatorFactory.cpp
    src/render/ConstraintRasterizer.cpp
    src/render/PolygonRasterizer.cpp
    src/render/TriangleRasterizer.cpp
    src/render/TriangulationImageRenderer.cpp
)

target_link_libraries(triangulatePolygon2D ${VITRAL_OFFLINE_EXAMPLES_LIBRARIES})
