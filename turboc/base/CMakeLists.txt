# 2.4 is still the minimum (legacy toolchains); CMake 3.12 and later also
# take the policies up to 3.5 (older versions ignore the "...3.5" part)
cmake_minimum_required(VERSION 2.4...3.5)
project(vitral_base_turboc CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Legacy C++98 port: must build with old toolchains (e.g. CMake 2.4 and
# g++ 4.1 on Ubuntu 7.04), so only CMake 2.4 commands are used here.
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++98 -Wall")

set(LIBRARY_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")

# Optional image format support
option(WITH_JPEG "Enable JPEG image format support" ON)
option(WITH_PNG "Enable PNG image format support" ON)
option(WITH_ZLIB "Enable reading gzip-compressed files (GzipPersistenceElement)" ON)
option(WITH_FREETYPE "Enable TrueType font reading through FreeType 2" OFF)
option(WITH_POSIX_THREADS "Enable POSIX thread based java.util.concurrent emulation" ON)

if(WITH_JPEG)
    find_package(JPEG)
    if(NOT JPEG_FOUND)
        message("JPEG library not found. JPEG support will be disabled.")
        set(WITH_JPEG OFF)
    endif(NOT JPEG_FOUND)
endif(WITH_JPEG)

if(WITH_PNG)
    find_package(PNG)
    if(NOT PNG_FOUND)
        message("PNG library not found. PNG support will be disabled.")
        set(WITH_PNG OFF)
    endif(NOT PNG_FOUND)
endif(WITH_PNG)

if(WITH_ZLIB)
    find_package(ZLIB)
    if(NOT ZLIB_FOUND)
        message("zlib library not found. gzip support will be disabled.")
        set(WITH_ZLIB OFF)
    endif(NOT ZLIB_FOUND)
endif(WITH_ZLIB)

if(WITH_FREETYPE)
    find_path(FREETYPE_INCLUDE_DIR ft2build.h /usr/include/freetype2 /usr/local/include/freetype2)
    find_library(FREETYPE_LIBRARY freetype)
    if(FREETYPE_INCLUDE_DIR AND FREETYPE_LIBRARY)
        set(FREETYPE_FOUND ON)
    else(FREETYPE_INCLUDE_DIR AND FREETYPE_LIBRARY)
        message("FreeType 2 library not found. Font reading will be disabled.")
        set(WITH_FREETYPE OFF)
    endif(FREETYPE_INCLUDE_DIR AND FREETYPE_LIBRARY)
endif(WITH_FREETYPE)

message(STATUS "Vitral C++98 Base Configuration:")
message(STATUS "  JPEG Support: ${WITH_JPEG}")
message(STATUS "  PNG Support:  ${WITH_PNG}")
message(STATUS "  gzip Support: ${WITH_ZLIB}")
message(STATUS "  FreeType Support: ${WITH_FREETYPE}")
message(STATUS "  POSIX Threads: ${WITH_POSIX_THREADS}")

set(VITRAL_BASE_SOURCES
    src/main/vsdk/toolkit/common/VSDK.cpp
    src/main/vsdk/toolkit/common/Cpp98Support.cpp
    src/main/vsdk/toolkit/common/SystemProperties.cpp
    src/main/vsdk/toolkit/common/Entity.cpp
    src/main/vsdk/toolkit/common/EntityControlAccessor.cpp
    src/main/vsdk/toolkit/gui/editor/ControlSpecification.cpp
    src/main/vsdk/toolkit/gui/editor/GenericEditor.cpp
    src/main/vsdk/toolkit/common/logging/Logger.cpp
    src/main/vsdk/toolkit/common/statistics/RaytraceStatistics.cpp
    src/main/vsdk/toolkit/common/statistics/RaytraceCounters.cpp
    src/main/vsdk/toolkit/common/statistics/RenderRayStatistics.cpp
    src/main/vsdk/toolkit/common/memoryManagement/ArrayAllocator.cpp
    src/main/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.cpp
    src/main/vsdk/toolkit/common/statistics/SolidTextureStatistics.cpp
    src/main/vsdk/toolkit/common/statistics/GeometryStatistics.cpp
    src/main/vsdk/toolkit/common/color/ColorRgb.cpp
    src/main/vsdk/toolkit/common/color/Cie.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/ToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/ToneMappingContext.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/WardToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/LightnessToneMap.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Complex.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/MatrixNxM.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Matrix4x4d.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Matrix4x4f.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/AlgebraPrimitives.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/CoordinateSystem.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/processing/LinearAlgebraEngine.cpp
    src/main/vsdk/toolkit/processing/ComputationalGeometry.cpp
    src/main/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.cpp
    src/main/vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.cpp
    src/main/vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.cpp
    src/main/vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Faure.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Halton.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Sobol.cpp
    src/main/vsdk/toolkit/numericalAnalysis/monteCarlo/StratifiedSampling2D.cpp
    src/main/vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.cpp
    src/main/vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableChecksum16.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableSine.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/PolynomialSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/QuarticSolver.cpp
    src/main/jackson/databind/JsonNode.cpp
    src/main/jackson/databind/ObjectMapper.cpp
    src/main/java/lang/Object.cpp
    src/main/java/lang/Math.cpp
    src/main/java/lang/IntegralConstants.cpp
    src/main/java/lang/String.cpp
    src/main/java/lang/System.cpp
    src/main/java/lang/Character.cpp
    src/main/java/lang/Float.cpp
    src/main/java/lang/Double.cpp
    src/main/java/lang/StringBuilder.cpp
    src/main/java/lang/ProcessBuilder.cpp
    src/main/java/lang/Thread.cpp
    src/main/java/io/InputStream.cpp
    src/main/java/io/OutputStream.cpp
    src/main/java/io/File.cpp
    src/main/java/io/FileInputStream.cpp
    src/main/java/io/FileOutputStream.cpp
    src/main/java/io/RandomAccessFile.cpp
    src/main/java/io/ByteArrayInputStream.cpp
    src/main/java/io/ByteArrayOutputStream.cpp
    src/main/java/io/BufferedInputStream.cpp
    src/main/java/io/BufferedOutputStream.cpp
    src/main/java/io/PrintStream.cpp
    src/main/java/io/BufferedReader.cpp
    src/main/java/io/PrintWriter.cpp
    src/main/java/io/Reader.cpp
    src/main/java/io/InputStreamReader.cpp
    src/main/java/io/FileReader.cpp
    src/main/java/io/StreamTokenizer.cpp
    src/main/java/nio/file/Files.cpp
    src/main/java/nio/file/Path.cpp
    src/main/java/nio/channels/FileChannel.cpp
    src/main/java/net/DatagramPacket.cpp
    src/main/java/net/DatagramSocket.cpp
    src/main/java/net/InetAddress.cpp
    src/main/java/net/ServerSocket.cpp
    src/main/java/net/_SocketInputStream.cpp
    src/main/java/net/_SocketOutputStream.cpp
    src/main/java/net/Socket.cpp
    src/main/java/util/Formatter.cpp
    src/main/java/util/_CFormatter.cpp
    src/main/java/util/StringTokenizer.cpp
    src/main/java/util/regex/Pattern.cpp
    src/main/java/util/concurrent/Executors.cpp
    src/main/vsdk/toolkit/gui/KeyEvent.cpp
    src/main/vsdk/toolkit/gui/MouseEvent.cpp
    src/main/vsdk/toolkit/gui/framebuffer/Framebuffer.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferTheme.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferPainter.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferSnapshot.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.cpp
    src/main/vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.cpp
    src/main/vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RayGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RayGizmoInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2InfinitePlaneGizmoMapper.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.cpp
    src/main/vsdk/toolkit/io/network/WebSocketClient.cpp
    src/main/vsdk/toolkit/gui/RendererConfigurationController.cpp
    src/main/vsdk/toolkit/gui/HudIcon.cpp
    src/main/vsdk/toolkit/gui/TextVisualConfiguration.cpp
    src/main/vsdk/toolkit/gui/ViewportWindow.cpp
    src/main/vsdk/toolkit/gui/ViewportWindowSetManager.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorConsole.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorInRam.cpp
    src/main/vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.cpp
    src/main/vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorConsumer.cpp
    src/main/vsdk/toolkit/environment/camera/Camera.cpp
    src/main/vsdk/toolkit/environment/camera/CameraRaySampler.cpp
    src/main/vsdk/toolkit/environment/background/SimpleBackground.cpp
    src/main/vsdk/toolkit/environment/light/Light.cpp
    src/main/vsdk/toolkit/environment/light/AmbientLight.cpp
    src/main/vsdk/toolkit/environment/light/DirectionalLight.cpp
    src/main/vsdk/toolkit/environment/light/PointLight.cpp
    src/main/vsdk/toolkit/environment/light/SpotLight.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleScene.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleSceneSnapshot.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleBodyGroup.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleBody.cpp
    src/main/vsdk/toolkit/processing/StopWatch.cpp
    src/main/vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpression.cpp
    src/main/vsdk/toolkit/environment/geometry/element/_RayPickIntervals.cpp
    src/main/vsdk/toolkit/environment/geometry/element/_RayPickVolumes.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Ray.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayHit.cpp
    src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Triangle.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Vertex.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Vertex2D.cpp
    src/main/vsdk/toolkit/environment/geometry/curve/Curve.cpp
    src/main/vsdk/toolkit/environment/geometry/curve/ParametricCurve.cpp
    src/main/vsdk/toolkit/environment/geometry/curve/PolylineSet.cpp
    src/main/vsdk/toolkit/environment/geometry/Geometry.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/Surface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/HalfSpace.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/InfinitePlane.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/_ParametricBiCubicPatchIntersector.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/PolygonalSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/PolygonMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/QuadMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshGroupVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/FunctionalExplicitSurfaceVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/SurfaceRayIntersection.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/ConvexWindowClipper.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulation2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/internal/_TriangulationLineFaceCirculator2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/holeFilling/_DelaunayHoleFiller.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/pointLocation/_PointLocator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDataStructure2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsCirculators2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsFaceBase2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsIterators2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_CentroidRelocation.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydMethod.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_MeshSizingField.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/_CircleTestCriterion.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTrianglesLevel.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_EncroachedSubsegmentsLevelVisitor.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_InsertionBatchSchedule.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoid.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/PolygonTopologicalMerger.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Volume.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Solid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Sphere.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Box.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Cone.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Arrow.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Torus.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Tube.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Prism.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/VoxelVolume.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidBooleanTopologyPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidValidationStrategies.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidNodesToString.cpp
    src/main/vsdk/toolkit/gui/CameraControllerAquynza.cpp
    src/main/vsdk/toolkit/gui/CameraControllerOrbiter.cpp
    src/main/vsdk/toolkit/gui/CameraControllerBlender.cpp
    src/main/vsdk/toolkit/gui/CameraControllerGoogleEarth.cpp
    src/main/vsdk/toolkit/render/TraceWorkspace.cpp
    src/main/vsdk/toolkit/render/SpherePolyhedralCache.cpp
    src/main/vsdk/toolkit/render/framebuffer/FramebufferGizmo2DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo2DDrawList.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo2DProjector.cpp
    src/main/vsdk/toolkit/render/HomogeneousClipper.cpp
    src/main/vsdk/toolkit/render/ThickLineTessellator.cpp
    src/main/vsdk/toolkit/render/ClipSpaceLineProjector.cpp
    src/main/vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.cpp
    src/main/vsdk/toolkit/render/LabelImageCache.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo3DDrawList.cpp
    src/main/vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/LightGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/InputGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ScaleGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/viewport/ViewportDecorationPainter.cpp
    src/main/vsdk/toolkit/render/feedback/ProgressMonitorPainter.cpp
    src/main/vsdk/toolkit/render/TriangleArrayBuilder.cpp
    src/main/vsdk/toolkit/render/CameraVolumePainter.cpp
    src/main/vsdk/toolkit/render/BoundingBoxPainter.cpp
    src/main/vsdk/toolkit/render/MatrixAxesPainter.cpp
    src/main/vsdk/toolkit/render/SelectionCorners.cpp
    src/main/vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainter.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.cpp
    src/main/vsdk/toolkit/render/MeshNormalLines.cpp
    src/main/vsdk/toolkit/render/TorusPainter.cpp
    src/main/vsdk/toolkit/render/ParametricCurvePainter.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidShading.cpp
    src/main/vsdk/toolkit/render/LabelImageComposer.cpp
    src/main/vsdk/toolkit/render/stereo/StereoChannel.cpp
    src/main/vsdk/toolkit/render/stereo/StereoAnaglyphModel.cpp
    src/main/vsdk/toolkit/render/stereo/StereoWiggleSchedule.cpp
    src/main/vsdk/toolkit/render/stereo/AutoStereogramParameters.cpp
    src/main/vsdk/toolkit/render/GeometryTessellator.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.cpp
    src/main/vsdk/toolkit/render/Polygon2DPainter.cpp
    src/main/vsdk/toolkit/render/Md2FrameBuilder.cpp
    src/main/vsdk/toolkit/fixtures/SimpleCorridorSample.cpp
    src/main/vsdk/toolkit/render/raytracing/DepthBufferEncoder.cpp
    src/main/vsdk/toolkit/render/raytracing/ParallelRaytracer.cpp
    src/main/vsdk/toolkit/render/raytracing/RasterTileArea.cpp
    src/main/vsdk/toolkit/render/raytracing/RasterTileGenerator.cpp
    src/main/vsdk/toolkit/render/raytracing/SimpleRaytracer.cpp
    src/main/vsdk/toolkit/render/AutoStereogramGenerator.cpp
    src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.cpp
    src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/dithering/ColorCube.cpp
    src/main/vsdk/toolkit/render/dithering/Dithering.cpp
    src/main/vsdk/toolkit/render/raster/Rasterizer2D.cpp
    src/main/vsdk/toolkit/render/raster/polygonScanConverter/PolygonBoxClipper.cpp
    src/main/vsdk/toolkit/render/raster/polygonScanConverter/PolygonRasterContext.cpp
    src/main/vsdk/toolkit/render/raster/polygonScanConverter/PolygonScanConverter.cpp
    src/main/vsdk/toolkit/render/hiddenLine/WireframeRenderer.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugger.cpp
    src/main/vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.cpp
    src/main/vsdk/toolkit/render/shaders/LightingShader.cpp
    src/main/vsdk/toolkit/render/shaders/ConstantShader.cpp
    src/main/vsdk/toolkit/render/shaders/ConstantTextureShader.cpp
    src/main/vsdk/toolkit/render/shaders/CookTorranceShader.cpp
    src/main/vsdk/toolkit/render/shaders/ShaderSelector.cpp
    src/main/vsdk/toolkit/io/FilePersistenceElement.cpp
    src/main/vsdk/toolkit/io/PersistenceElement.cpp
    src/main/vsdk/toolkit/io/PersistenceLabel.cpp
    src/main/vsdk/toolkit/io/PersistenceEvent.cpp
    src/main/vsdk/toolkit/io/PersistenceEventSink.cpp
    src/main/vsdk/toolkit/io/MonitoredPersistenceElement.cpp
    src/main/vsdk/toolkit/io/RingBufferPersistenceEventSink.cpp
    src/main/vsdk/toolkit/io/FileLocator.cpp
    src/main/vsdk/toolkit/io/GzipPersistenceElement.cpp
    src/main/vsdk/toolkit/io/wrapper/FileUncompressWrapper.cpp
    src/main/vsdk/toolkit/io/wrapper/PipeInputStream.cpp
    src/main/vsdk/toolkit/io/wrapper/PipeOutputStream.cpp
    src/main/vsdk/toolkit/io/wrapper/Matrix2x2Printer.cpp
    src/main/vsdk/toolkit/io/wrapper/Vector3DPrinter.cpp
    src/main/vsdk/toolkit/io/gui/DialogPersistence.cpp
    src/main/vsdk/toolkit/io/gui/GuiPersistence.cpp
    src/main/vsdk/toolkit/io/geometry/EnvironmentPersistence.cpp
    src/main/vsdk/toolkit/io/geometry/obj/WriterObj.cpp
    src/main/vsdk/toolkit/io/geometry/gts/WriterGts.cpp
    src/main/vsdk/toolkit/io/geometry/vtk/WriterVtk.cpp
    src/main/vsdk/toolkit/io/geometry/obj/ReaderObj.cpp
    src/main/vsdk/toolkit/io/geometry/ply/ReaderPly.cpp
    src/main/vsdk/toolkit/io/geometry/ply/ReaderPlyResult.cpp
    src/main/vsdk/toolkit/io/geometry/obj/_ReaderObjLines.cpp
    src/main/vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.cpp
    src/main/vsdk/toolkit/io/geometry/obj/_ReaderObjMeshBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.cpp
    src/main/vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.cpp
    src/main/vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.cpp
    src/main/vsdk/toolkit/io/geometry/Md2Persistence.cpp
    src/main/vsdk/toolkit/io/geometry/max3ds/Reader3ds.cpp
    src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.cpp
    src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.cpp
    src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.cpp
    src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/mit/ReaderMitScene.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistence.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistenceRgbe.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistenceTarga.cpp
    src/main/vsdk/toolkit/media/solidTexture/TextureUtils.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/ImageTexture.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixture.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.cpp
    src/main/vsdk/toolkit/media/RGBPixel.cpp
    src/main/vsdk/toolkit/media/RGBAPixel.cpp
    src/main/vsdk/toolkit/media/ShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/RGBColorPalette.cpp
    src/main/vsdk/toolkit/media/RGBAColorPalette.cpp
    src/main/vsdk/toolkit/media/RGBProceduralColorPalette.cpp
    src/main/vsdk/toolkit/media/GrayScalePalette.cpp
    src/main/vsdk/toolkit/media/Image.cpp
    src/main/vsdk/toolkit/media/RGBImageUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBImageFloatUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/IndexedColorImageUncompressed.cpp
    src/main/vsdk/toolkit/media/IndexedColorImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageCompressed.cpp
    src/main/vsdk/toolkit/media/ZBuffer.cpp
    src/main/vsdk/toolkit/media/NormalMap.cpp
    src/main/vsdk/toolkit/media/Calligraphic2DBuffer.cpp
    src/main/vsdk/toolkit/media/Calligraphic3DBuffer.cpp
    src/main/vsdk/toolkit/media/PrimitiveCountShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/FourierShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/GeometryMetadata.cpp
    src/main/vsdk/toolkit/environment/material/SimpleMaterial.cpp
    src/main/vsdk/toolkit/environment/material/MicroFacetedMaterial.cpp
    src/main/vsdk/toolkit/environment/material/ShadingType.cpp
    src/main/vsdk/toolkit/environment/material/RendererConfiguration.cpp
    src/main/vsdk/toolkit/environment/material/PhongLobe.cpp
    src/main/vsdk/toolkit/environment/material/PhongMaterial.cpp
    src/main/vsdk/toolkit/environment/material/ScatteringFrame.cpp
    src/main/vsdk/toolkit/environment/material/Texture.cpp
    src/main/vsdk/toolkit/processing/CurveModeler.cpp
    src/main/vsdk/toolkit/processing/ImageProcessing.cpp
    src/main/vsdk/toolkit/environment/background/CubemapBackground.cpp
    src/main/vsdk/toolkit/environment/background/FixedBackground.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidVertexNeighborhood.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.cpp
    src/main/vsdk/toolkit/common/statistics/PolyhedralBoundedSolidStatistics.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.cpp
    src/main/vsdk/toolkit/io/geometry/ParametricCurvePersistence.cpp
    src/main/vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.cpp
    src/main/vsdk/toolkit/io/image/RGBColorPalettePersistence.cpp
    src/main/org/w3c/dom/Node.cpp
    src/main/javax/xml/parsers/DocumentBuilder.cpp
    src/main/javax/xml/transform/Transformer.cpp
    src/main/vsdk/toolkit/gui/widget/Widget.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetButtonGroup.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetCommand.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetDialog.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetDialogElement.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogFileFilter.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogTreeNode.cpp
    src/main/vsdk/toolkit/gui/dialog/runtime/DialogSession.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogTreeRows.cpp
    src/main/vsdk/toolkit/gui/dialog/runtime/DialogFormLayout.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenu.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenuElement.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenuItem.cpp
    src/main/vsdk/toolkit/gui/viewport/Viewport.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportElementScaler.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportSet.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.cpp
    src/main/vsdk/toolkit/gui/gizmo/GizmoVertexArrayBuilder.cpp
    src/main/vsdk/toolkit/gui/gizmo/InputGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.cpp
    src/main/vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/TranslateGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/RotateGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/ScaleGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/PresentationElement.cpp
    src/main/vsdk/toolkit/environment/background/Background.cpp
    src/main/vsdk/toolkit/media/MediaEntity.cpp
    src/main/vsdk/toolkit/gui/CameraController.cpp
    src/main/vsdk/toolkit/gui/CommandListener.cpp
    src/main/vsdk/toolkit/gui/Controller.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerController.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommand.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.cpp
    src/main/vsdk/toolkit/gui/gizmo/Gizmo.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitor.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetElement.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetStringVariable.cpp
    src/main/vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.cpp
    src/main/vsdk/toolkit/common/numerics/FloatingInterval.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossing.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossingQuery.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossingSink.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayBoundary.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RaySolidBoundary.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RaySolidClassification.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayInstancePath.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayInstanceStep.cpp
    src/main/vsdk/toolkit/environment/geometry/element/GeometryBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDualBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/OrthogonalEllipsoidDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadraticInteriorBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFieldConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.cpp
    src/main/vsdk/toolkit/environment/scene/AffinePlacement.cpp
    src/main/vsdk/toolkit/environment/scene/AffineToleranceMap.cpp
    src/main/vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.cpp
    src/main/vsdk/toolkit/environment/scene/SceneSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTraversalWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/RayQueryWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolume.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BoundingVolumeHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/PreRayHitElement.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.cpp
    src/main/vsdk/toolkit/environment/geometry/point/PointCloud.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobComponent.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/ImplicitSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PolynomialSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadricSurface.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderAltimetry.cpp
    src/main/vsdk/toolkit/io/geometry/mit/ReaderMitQuadGroup.cpp
    src/main/vsdk/toolkit/io/geometry/mit/ReaderMitTriangleGroup.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeExporter.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeImporter.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/_WrlParser.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/_WrlTokenizer.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/PersistenceWrl.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/ReaderWrl.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WriterWrl.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlDocument.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlFieldType.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlFieldValue.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlNode.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlNodeField.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlNodeType.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlPrototype.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlRoute.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlStatement.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.cpp
    src/main/vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.cpp
    src/main/vsdk/toolkit/processing/BezierPatchTessellator.cpp
    src/main/vsdk/toolkit/processing/SolidBoundaryTessellationReport.cpp
    src/main/vsdk/toolkit/processing/SolidBoundaryTessellator.cpp
    src/main/vsdk/toolkit/render/raytracing/SnellRefraction.cpp
    src/main/vsdk/toolkit/render/shaders/ShadowTransmittance.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgBody.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgBodyOperand.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicSolid.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactPlane.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactQuadric.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExpression.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExpressionEquivalence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgOperandView.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointAttribution.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointCandidate.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointClassification.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointEvidence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointProof.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointWitness.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointWorkspace.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayClassification.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventBatch.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventCursor.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventGroup.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventReference.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeaf.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayPlacement.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgSolidBounds.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgTree.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgVersionStamp.cpp
)

if(WITH_FREETYPE)
    set(VITRAL_BASE_SOURCES ${VITRAL_BASE_SOURCES}
        src/main/vsdk/toolkit/io/geometry/Freetype2FontReader.cpp)
endif(WITH_FREETYPE)

include_directories(src src/main)

if(WITH_JPEG)
    include_directories(${JPEG_INCLUDE_DIR})
    add_definitions(-DVITRAL_WITH_JPEG)
endif(WITH_JPEG)

if(WITH_PNG)
    include_directories(${PNG_INCLUDE_DIR})
    add_definitions(-DVITRAL_WITH_PNG)
endif(WITH_PNG)

if(WITH_ZLIB)
    include_directories(${ZLIB_INCLUDE_DIRS})
    add_definitions(-DVITRAL_WITH_ZLIB)
endif(WITH_ZLIB)

if(WITH_FREETYPE)
    include_directories(${FREETYPE_INCLUDE_DIR})
    add_definitions(-DVITRAL_WITH_FREETYPE)
endif(WITH_FREETYPE)

if(WITH_POSIX_THREADS)
    add_definitions(-DVITRAL_WITH_POSIX_THREADS)
endif(WITH_POSIX_THREADS)

add_library(vitral_base SHARED ${VITRAL_BASE_SOURCES})

target_link_libraries(vitral_base pthread)

if(WITH_JPEG)
    target_link_libraries(vitral_base ${JPEG_LIBRARIES})
endif(WITH_JPEG)

if(WITH_PNG)
    target_link_libraries(vitral_base ${PNG_LIBRARIES})
endif(WITH_PNG)

if(WITH_ZLIB)
    target_link_libraries(vitral_base ${ZLIB_LIBRARIES})
endif(WITH_ZLIB)

if(WITH_FREETYPE)
    target_link_libraries(vitral_base ${FREETYPE_LIBRARY})
endif(WITH_FREETYPE)
