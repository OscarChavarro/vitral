cmake_minimum_required(VERSION 3.16)
project(polygon_triangulation_offline LANGUAGES CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

set(BUILD_POLYGON_TRIANGULATION TRUE)

if(NOT TARGET vitral_base)
    get_filename_component(VITRAL_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../base" ABSOLUTE)
    if(EXISTS "${VITRAL_BASE_DIR}/CMakeLists.txt")
        set(VITRAL_BUILD_TESTS OFF CACHE BOOL "Build tests" FORCE)
        add_subdirectory("${VITRAL_BASE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_base")
    else()
        message(WARNING "vitral_base not found at ${VITRAL_BASE_DIR}. triangulatePolygon2D will be skipped.")
        set(BUILD_POLYGON_TRIANGULATION FALSE)
    endif()
endif()

if(BUILD_POLYGON_TRIANGULATION)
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

    target_include_directories(triangulatePolygon2D PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/src"
        "${CMAKE_CURRENT_LIST_DIR}/../../../base/src"
        "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
    )

    target_link_libraries(triangulatePolygon2D PRIVATE vitral_base)

    target_compile_options(triangulatePolygon2D PRIVATE
        -Wall
        -pedantic
        -Wextra
        -Werror
    )
else()
    message(STATUS "triangulatePolygon2D skipped due to missing dependencies")
endif()
