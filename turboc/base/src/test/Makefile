# Makefile of the test programs of the base library, for the legacy
# toolchains without CMake (e.g. GNU make 3.75 and gcc 2.7.2 on Debian 1.1).
# The cpp port runs its GoogleTest cases in one program; the turboc port has
# no GoogleTest, so each test class (XTest.cpp, in the folder that mirrors the
# one of the class under test in src/main) is a program of its own (see
# vsdk/toolkit/VitralTest.h) that returns non-zero when a case fails.
#
#   make          builds the programs in build/
#   make list     prints the tests
# scripts/runTests.sh of the port builds the base library and the programs,
# and runs them.

VITRAL_DIR = ../../..
include $(VITRAL_DIR)/legacy.mk

LIBS = $(BASE_LINK) $(SYSTEM_LIBS)

CXXFLAGS = $(OPTIMIZATION) $(WARNINGS) $(LEGACY_CXXFLAGS) $(EXTRA_CXXFLAGS) \
    $(BASE_INCLUDES) -I. $(DEFINES)

# Helpers shared by the test programs (as the test sources of the
# vitral_base_tests target of cpp/base/CMakeLists.txt)
HELPER_SOURCES = \
    vsdk/toolkit/common/commandLineOptions/CommandLineSampleOptions.cpp \
    vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.cpp \
    vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.cpp \
    vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.cpp \
    vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzz.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzz.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeIdentityFuzz.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CompositeShapeOracle.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NearDegenerateBooleanFuzz.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PrismFixtures.cpp \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/SplitterOracleFuzz.cpp \
    vsdk/toolkit/environment/geometry/volume/HeightFieldTestFactory.cpp \
    vsdk/toolkit/environment/geometry/volume/ImplicitSolidTestFactory.cpp \
    vsdk/toolkit/environment/scene/csg/CsgCycleTestOperand.cpp \
    vsdk/toolkit/environment/scene/csg/CsgOpaqueTestExpression.cpp \
    vsdk/toolkit/environment/scene/csg/CsgPolicyTestOperand.cpp \
    vsdk/toolkit/environment/scene/csg/CsgPolicyTestTree.cpp \
    vsdk/toolkit/environment/scene/csg/CsgTestOperand.cpp \
    vsdk/toolkit/environment/scene/csg/UncertifiedTestBody.cpp \
    vsdk/toolkit/environment/scene/doom/DoomMapTestScene.cpp \
    vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.cpp \
    vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.cpp \
    vsdk/toolkit/processing/TessellationMeshCheck.cpp

TESTS = \
    java/io/BufferedReaderTest \
    java/io/ByteArrayStreamsTest \
    java/io/RandomAccessFileTest \
    java/lang/JavaEmulationTest \
    java/lang/ProcessBuilderTest \
    java/lang/RuntimeTest \
    java/lang/StringBuilderTest \
    java/lang/StringTest \
    java/lang/ThreadTest \
    java/net/DatagramSocketTest \
    java/nio/ByteBufferTest \
    java/nio/channels/DatagramChannelTest \
    java/nio/file/FilesTest \
    java/security/MessageDigestTest \
    java/util/ArrayListTest \
    java/util/ArraysTest \
    java/util/FormatterTest \
    java/util/HashMapTest \
    java/util/JdkCollectionsApiTest \
    java/util/JdkQueuesApiTest \
    java/util/LinkedHashMapTest \
    java/util/LinkedHashSetTest \
    java/util/ObjectsTest \
    java/util/OptionalTest \
    java/util/TreeMapTest \
    java/util/TreeSetTest \
    java/util/concurrent/ExecutorsTest \
    java/util/concurrent/atomic/AtomicsTest \
    java/util/concurrent/locks/ReentrantLockTest \
    java/util/concurrent/locks/ReentrantReadWriteLockTest \
    vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatterTest \
    vsdk/toolkit/common/commandLineOptions/CommandLineParserTest \
    vsdk/toolkit/common/logging/LogFileTest \
    vsdk/toolkit/common/logging/LoggerTest \
    vsdk/toolkit/gui/WindowGeometryTest \
    vsdk/toolkit/gui/WindowSystemOptionsTest \
    vsdk/toolkit/common/color/toneMapping/ToneMapTest \
    vsdk/toolkit/common/dataStructures/CircularArrayListTest \
    vsdk/toolkit/common/dataStructures/KDTreeTest \
    vsdk/toolkit/common/linealAlgebra/Bounds2DiTest \
    vsdk/toolkit/common/linealAlgebra/Matrix4x4dTest \
    vsdk/toolkit/common/linealAlgebra/Matrix4x4fTest \
    vsdk/toolkit/common/linealAlgebra/Vector2DdTest \
    vsdk/toolkit/common/linealAlgebra/Vector2DiTest \
    vsdk/toolkit/common/linealAlgebra/Vector3DdTest \
    vsdk/toolkit/common/linealAlgebra/processing/LinearAlgebraEngineTest \
    vsdk/toolkit/common/memoryManagement/HeapArrayAllocatorTest \
    vsdk/toolkit/common/numerics/FloatingIntervalTest \
    vsdk/toolkit/common/statistics/RaytraceStatisticsTest \
    vsdk/toolkit/common/statistics/RenderRayStatisticsTest \
    vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpressionTest \
    vsdk/toolkit/environment/background/FixedBackgroundTest \
    vsdk/toolkit/environment/camera/CameraProjectionTest \
    vsdk/toolkit/environment/camera/CameraRaySamplerTest \
    vsdk/toolkit/environment/camera/CameraTest \
    vsdk/toolkit/environment/geometry/curve/ParametricCurveTest \
    vsdk/toolkit/environment/geometry/curve/PolylineSetTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipperTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulatorTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulatorTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/VoxelizationTest \
    vsdk/toolkit/environment/geometry/GeometryTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchyTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolumeTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBoxTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchyTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchyTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchyTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchyTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocalsTest \
    vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethodTest \
    vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundaryTest \
    vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygonsTest \
    vsdk/toolkit/environment/geometry/doom/DoomBspNodeTest \
    vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLineTest \
    vsdk/toolkit/environment/geometry/doom/DoomBspTreeTest \
    vsdk/toolkit/environment/geometry/doom/DoomLineBlockGridTest \
    vsdk/toolkit/environment/geometry/doom/DoomLineTest \
    vsdk/toolkit/environment/geometry/doom/DoomMapLineFrameTest \
    vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrameTest \
    vsdk/toolkit/environment/geometry/doom/DoomMapTest \
    vsdk/toolkit/environment/geometry/doom/DoomMapThingTypeTest \
    vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumnTest \
    vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometryTest \
    vsdk/toolkit/environment/geometry/doom/DoomSectorReachPairTest \
    vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTableTest \
    vsdk/toolkit/environment/geometry/element/GeometryBoundsTest \
    vsdk/toolkit/environment/geometry/element/PlanarFaceTest \
    vsdk/toolkit/environment/geometry/element/RayCrossingTest \
    vsdk/toolkit/environment/geometry/element/RayHitTest \
    vsdk/toolkit/environment/geometry/element/RaySolidClassificationTest \
    vsdk/toolkit/environment/geometry/element/RayTest \
    vsdk/toolkit/environment/geometry/element/TriangleTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulatorTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/PlanarGeometryTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/TreapTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCellSolidsTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzzGateTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairsOracleTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzzGateTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeIdentityFuzzGateTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgKurlanderBowlFullModelTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/LaminaPolicyTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NearDegenerateBooleanFuzzGateTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/RigidMotionInvarianceGateTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModelerTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpContractTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpDeterminismTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpReentrancyTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpResultPathTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpWholeShellTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/PolyhedralBoundedSolidSetOperandAlignerTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/SetOperationTraceTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/NeighborhoodClassifierCoplanarContactTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/PolyhedralBoundedSolidInteriorOverlapTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/SetIntersectorContactsTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/FaceTriangulatorTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpConnectNoLooseInvariantTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpConnectRingInvariantTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpFinishInvariantsTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/PolyhedralBoundedSolidIdNamespaceTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/PolyhedralBoundedSolidSplitterDegeneratePlaneTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/SplitterGeneralPlaneOracleFuzzTest \
    vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/SplitterOracleFuzzTest \
    vsdk/toolkit/environment/geometry/point/PointCloudTest \
    vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndexTest \
    vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTest \
    vsdk/toolkit/environment/geometry/surface/InfinitePlaneEquationTest \
    vsdk/toolkit/environment/geometry/surface/InfinitePlaneTest \
    vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatchTest \
    vsdk/toolkit/environment/geometry/surface/TriangleMeshEditionTest \
    vsdk/toolkit/environment/geometry/surface/TriangleMeshGroupTest \
    vsdk/toolkit/environment/geometry/surface/TriangleMeshSurfaceDataTest \
    vsdk/toolkit/environment/geometry/surface/TriangleMeshTest \
    vsdk/toolkit/environment/geometry/surface/ElevationGridSurfaceTest \
    vsdk/toolkit/environment/geometry/surface/ExtrusionSurfaceTest \
    vsdk/toolkit/environment/geometry/surface/PolygonMeshTest \
    vsdk/toolkit/environment/geometry/surface/TriangleStripMeshTest \
    vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBoundsTest \
    vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceTest \
    vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistanceTest \
    vsdk/toolkit/environment/geometry/volume/ArrowTest \
    vsdk/toolkit/environment/geometry/volume/BlobSolidTest \
    vsdk/toolkit/environment/geometry/volume/BoxTest \
    vsdk/toolkit/environment/geometry/volume/ConePartsTest \
    vsdk/toolkit/environment/geometry/volume/ConeTest \
    vsdk/toolkit/environment/geometry/volume/HeightFieldSolidTest \
    vsdk/toolkit/environment/geometry/volume/PlanarHalfSpaceTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperatorsRejectionTest \
    vsdk/toolkit/environment/geometry/volume/PolynomialSurfaceTest \
    vsdk/toolkit/environment/geometry/volume/QuadricRayExpansionTest \
    vsdk/toolkit/environment/geometry/volume/QuadricSurfaceTest \
    vsdk/toolkit/environment/geometry/volume/SphereTest \
    vsdk/toolkit/environment/geometry/volume/TubeTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/EulerOperatorSequenceFuzzTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperatorsTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometryTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStrictContactsTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopyTest \
    vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/ValidationDoesNotModifyTest \
    vsdk/toolkit/environment/geometry/volume/VoxelVolumePositionTest \
    vsdk/toolkit/environment/material/IndirectIlluminationModelTest \
    vsdk/toolkit/environment/material/MicroFacetedMaterialTest \
    vsdk/toolkit/environment/material/PhongLobeTest \
    vsdk/toolkit/environment/material/PhongMaterialTest \
    vsdk/toolkit/environment/material/RendererConfigurationTest \
    vsdk/toolkit/environment/material/ScatteringComponentTest \
    vsdk/toolkit/environment/material/ScatteringFrameTest \
    vsdk/toolkit/environment/material/TextureTest \
    vsdk/toolkit/environment/scene/AffinePlacementTest \
    vsdk/toolkit/environment/scene/AffineToleranceMapTest \
    vsdk/toolkit/environment/scene/SimpleBodyGroupTest \
    vsdk/toolkit/environment/scene/PreparedSimpleSceneTest \
    vsdk/toolkit/render/sampling/SamplingTest \
    vsdk/toolkit/environment/scene/SimpleSceneTest \
    vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest \
    vsdk/toolkit/environment/scene/csg/ConservativeBoundsTest \
    vsdk/toolkit/environment/scene/csg/CsgBodyOperandTest \
    vsdk/toolkit/environment/scene/csg/CsgBodyTest \
    vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilterTest \
    vsdk/toolkit/environment/scene/csg/CsgDyadicTest \
    vsdk/toolkit/environment/scene/csg/CsgExactArithmeticTest \
    vsdk/toolkit/environment/scene/csg/CsgExactQuadricTest \
    vsdk/toolkit/environment/scene/csg/CsgMembershipRuleTest \
    vsdk/toolkit/environment/scene/csg/CsgPlacedExpressionTest \
    vsdk/toolkit/environment/scene/csg/CsgPointAttributionTest \
    vsdk/toolkit/environment/scene/csg/CsgPointClassificationTest \
    vsdk/toolkit/environment/scene/csg/CsgPointProofTest \
    vsdk/toolkit/environment/scene/csg/CsgPointWitnessTest \
    vsdk/toolkit/environment/scene/csg/CsgPointWorkspaceTest \
    vsdk/toolkit/environment/scene/csg/CsgRayEventQueryTest \
    vsdk/toolkit/environment/scene/csg/CsgRayLeafQueryTest \
    vsdk/toolkit/environment/scene/csg/CsgRayWorkspaceTest \
    vsdk/toolkit/environment/scene/csg/CsgRothRayClassifierTest \
    vsdk/toolkit/environment/scene/csg/CsgSegmentClassificationTest \
    vsdk/toolkit/environment/scene/csg/CsgSolidEquivalenceTest \
    vsdk/toolkit/environment/scene/csg/CsgStructureTest \
    vsdk/toolkit/environment/scene/csg/CsgTreeTest \
    vsdk/toolkit/environment/scene/csg/CsgVersionStampTest \
    vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevationTest \
    vsdk/toolkit/environment/scene/doom/DoomLineSideElevationTest \
    vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTest \
    vsdk/toolkit/gui/viewer/doom/DoomMapWallPickerTest \
    vsdk/toolkit/gui/gizmo/RayGizmoPresentationTest \
    vsdk/toolkit/gui/gizmo/RayGizmoRollIndicatorTest \
    vsdk/toolkit/gui/gizmo/RayGizmoViewThicknessTest \
    vsdk/toolkit/gui/dialog/components/DialogFileFilterTest \
    vsdk/toolkit/gui/dialog/components/DialogTreeNodeTest \
    vsdk/toolkit/gui/dialog/runtime/DialogSessionTest \
    vsdk/toolkit/gui/dialog/components/DialogTreeRowsTest \
    vsdk/toolkit/gui/dialog/runtime/DialogFormLayoutTest \
    vsdk/toolkit/gui/gizmo/CameraControlGizmoTest \
    vsdk/toolkit/gui/CameraControllerAquynzaTest \
    vsdk/toolkit/gui/CameraControllerBlenderTest \
    vsdk/toolkit/gui/CameraControllerGoogleEarthTest \
    vsdk/toolkit/gui/CameraControllerInteractionTest \
    vsdk/toolkit/gui/CameraControllerOrbiterTest \
    vsdk/toolkit/gui/KeyEventTest \
    vsdk/toolkit/gui/controllers/GuiViewerCommandFilePollerTest \
    vsdk/toolkit/gui/controllers/GuiViewerCommandQueueTest \
    vsdk/toolkit/gui/controllers/GuiViewerCommandTest \
    vsdk/toolkit/gui/controllers/GuiViewerControllerTest \
    vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriterTest \
    vsdk/toolkit/gui/controllers/GuiViewerRequestTest \
    vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPathTest \
    vsdk/toolkit/gui/viewer/doom/DoomViewerElementPathTest \
    vsdk/toolkit/gui/viewer/gus/GusPatchElementPathTest \
    vsdk/toolkit/gui/viewer/doom/DoomMapLinePickerTest \
    vsdk/toolkit/gui/viewer/doom/DoomMapVertexPickerTest \
    vsdk/toolkit/gui/viewer/doom/DoomViewerPlanViewTest \
    vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometryTest \
    vsdk/toolkit/gui/RendererConfigurationControllerTest \
    vsdk/toolkit/gui/HudIconTest \
    vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewTest \
    vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentViewTest \
    vsdk/toolkit/gui/music/pianoroll/PianoRollTest \
    vsdk/toolkit/gui/TextVisualConfigurationTest \
    vsdk/toolkit/gui/ViewportWindowTest \
    vsdk/toolkit/gui/ViewportWindowSetManagerTest \
    vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetTest \
    vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetControllerTest \
    vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariableTest \
    vsdk/toolkit/gui/visualAnalytics/VisualVariableSetTest \
    vsdk/toolkit/gui/editor/GenericEditorTest \
    vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEventTest \
    vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceGizmoMapperTest \
    vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClientTest \
    vsdk/toolkit/gui/widget/WidgetCommandTest \
    vsdk/toolkit/gui/widget/WidgetDialogTest \
    vsdk/toolkit/gui/widget/WidgetMenuTest \
    vsdk/toolkit/gui/widget/WidgetTest \
    vsdk/toolkit/gui/widget/variable/WidgetVariableTest \
    vsdk/toolkit/io/FileLocatorTest \
    vsdk/toolkit/io/FilePersistenceElementTest \
    vsdk/toolkit/io/GzipPersistenceElementTest \
    vsdk/toolkit/io/PersistenceElementContractTest \
    vsdk/toolkit/io/MonitoredPersistenceElementTest \
    vsdk/toolkit/io/geometry/Md2PersistenceTest \
    vsdk/toolkit/io/geometry/mgf/MgfReaderSpecificationTest \
    vsdk/toolkit/io/geometry/max3ds/Reader3dsTest \
    vsdk/toolkit/io/geometry/ReaderAltimetryTest \
    vsdk/toolkit/io/image/ImagePersistenceTest \
    vsdk/toolkit/io/image/RGBColorPalettePersistenceTest \
    vsdk/toolkit/io/geometry/EnvironmentPersistenceTest \
    vsdk/toolkit/io/gui/DialogPersistenceTest \
    vsdk/toolkit/io/gui/GuiPersistenceTest \
    vsdk/toolkit/io/geometry/mit/ReaderMitSceneTest \
    vsdk/toolkit/io/geometry/obj/ReaderObjTest \
    vsdk/toolkit/io/geometry/obj/WriterObjTest \
    vsdk/toolkit/io/geometry/ParametricCurvePersistenceTest \
    vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistenceTest \
    vsdk/toolkit/io/geometry/ply/ReaderPlyTest \
    vsdk/toolkit/io/geometry/vrml/PersistenceWrlTest \
    vsdk/toolkit/io/geometry/vrml/ReaderWrlTest \
    vsdk/toolkit/io/geometry/vrml/WrlCameraMappingTest \
    vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpanderTest \
    vsdk/toolkit/io/geometry/vrml/WrlSceneExporterTest \
    vsdk/toolkit/io/geometry/vrml/WrlSceneImporterTest \
    vsdk/toolkit/io/geometry/vrml/WrlTransformDecompositionTest \
    vsdk/toolkit/io/wrapper/FileUncompressWrapperTest \
    vsdk/toolkit/io/wrapper/Matrix2x2PrinterTest \
    vsdk/toolkit/media/palette/GrayScalePaletteTest \
    vsdk/toolkit/media/image/ImageTest \
    vsdk/toolkit/media/image/IndexedColorImageUncompressedTest \
    vsdk/toolkit/media/image/NormalMapTest \
    vsdk/toolkit/media/image/RGBAImageCompressedTest \
    vsdk/toolkit/media/palette/RGBColorPaletteTest \
    vsdk/toolkit/media/image/ZBufferTest \
    vsdk/toolkit/media/solidTexture/TextureUtilsTest \
    vsdk/toolkit/media/solidTexture/from2d/ImageTextureTest \
    vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapperTest \
    vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRuleTest \
    vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTest \
    vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRuleTest \
    vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRuleTest \
    vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/FaureTest \
    vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/HaltonTest \
    vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31Test \
    vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHaltonTest \
    vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/SobolTest \
    vsdk/toolkit/numericalAnalysis/monteCarlo/StratifiedSampling2DTest \
    vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48Test \
    vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64SequenceTest \
    vsdk/toolkit/numericalAnalysis/polynomial/CubicSolverTest \
    vsdk/toolkit/numericalAnalysis/polynomial/PolynomialSolverTest \
    vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolverTest \
    vsdk/toolkit/numericalAnalysis/polynomial/QuarticSolverTest \
    vsdk/toolkit/processing/BezierPatchTessellatorTest \
    vsdk/toolkit/processing/ComputationalGeometryTest \
    vsdk/toolkit/processing/ImageProcessingTest \
    vsdk/toolkit/processing/SolidBoundaryTessellatorTest \
    vsdk/toolkit/render/dithering/DitheringTest \
    vsdk/toolkit/render/ClipSpaceLineProjectorTest \
    vsdk/toolkit/render/CurvedArrowOverPlaneBuilderTest \
    vsdk/toolkit/render/HomogeneousClipperTest \
    vsdk/toolkit/render/LabelImageCacheTest \
    vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainterTest \
    vsdk/toolkit/render/MeshNormalLinesTest \
    vsdk/toolkit/render/TorusPainterTest \
    vsdk/toolkit/render/ParametricCurvePainterTest \
    vsdk/toolkit/render/PolyhedralBoundedSolidShadingTest \
    vsdk/toolkit/render/LabelImageComposerTest \
    vsdk/toolkit/render/stereo/StereoChannelTest \
    vsdk/toolkit/render/stereo/StereoAnaglyphModelTest \
    vsdk/toolkit/render/stereo/StereoWiggleScheduleTest \
    vsdk/toolkit/render/stereo/AutoStereogramParametersTest \
    vsdk/toolkit/render/GeometryTessellatorTest \
    vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainterTest \
    vsdk/toolkit/render/Polygon2DPainterTest \
    vsdk/toolkit/render/RGBColorPalettePainterTest \
    vsdk/toolkit/render/MediaPlayerBarPainterTest \
    vsdk/toolkit/gui/media/MediaPlayerBarControllerTest \
    vsdk/toolkit/gui/media/MediaPlayerBarTest \
    vsdk/toolkit/render/raster/VgaTextScreenDumpTest \
    vsdk/toolkit/render/Md2FrameBuilderTest \
    vsdk/toolkit/fixtures/SimpleCorridorSampleTest \
    vsdk/toolkit/gui/CameraControllerWalkerTest \
    vsdk/toolkit/io/geometry/doom/DoomDemoPersistenceTest \
    vsdk/toolkit/io/geometry/doom/DoomMapPersistenceTest \
    vsdk/toolkit/io/geometry/doom/DoomWadPersistenceTest \
    vsdk/toolkit/io/geometry/doom/wad/DoomLumpKindsTest \
    vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistenceTest \
    vsdk/toolkit/io/image/ImagePersistencePcxTest \
    vsdk/toolkit/io/image/VgaFontPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomColorMapPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomMapMediaPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomPalettePersistenceTest \
    vsdk/toolkit/io/image/doom/DoomPicturePersistenceTest \
    vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomTextScreenPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistenceTest \
    vsdk/toolkit/io/image/doom/DoomTextureLumpPersistenceTest \
    vsdk/toolkit/io/music/GusPatchPersistenceTest \
    vsdk/toolkit/io/music/MidiPersistenceTest \
    vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistenceTest \
    vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistenceTest \
    vsdk/toolkit/io/music/doom/MusPersistenceTest \
    vsdk/toolkit/io/sound/DmxPcSpeakerPersistenceTest \
    vsdk/toolkit/io/sound/DmxSoundPersistenceTest \
    vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistenceTest \
    vsdk/toolkit/media/doom/DoomPictureAnimationTest \
    vsdk/toolkit/media/doom/DoomPictureTest \
    vsdk/toolkit/media/doom/DoomSkyFacesTest \
    vsdk/toolkit/media/doom/DoomTextureDefinitionTest \
    vsdk/toolkit/media/doom/DoomTextureLumpTest \
    vsdk/toolkit/media/doom/DoomMapSongTest \
    vsdk/toolkit/media/music/MidiAccompanimentTest \
    vsdk/toolkit/media/music/MidiLiveSynthesizerTest \
    vsdk/toolkit/media/music/MidiPlayerTest \
    vsdk/toolkit/media/music/MidiPortSynthesizerTest \
    vsdk/toolkit/media/music/MidiSequenceTest \
    vsdk/toolkit/media/music/synthesis/FmSynthesizerTest \
    vsdk/toolkit/media/music/synthesis/FmVoiceWaveTest \
    vsdk/toolkit/media/music/synthesis/OplChipTest \
    vsdk/toolkit/media/music/synthesis/OplSynthesizerTest \
    vsdk/toolkit/media/music/synthesis/SampledInstrumentTest \
    vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizerTest \
    vsdk/toolkit/media/sound/PcmSoundConverterTest \
    vsdk/toolkit/media/sound/PcmSoundPlayerTest \
    vsdk/toolkit/media/sound/PcmSoundTest \
    vsdk/toolkit/media/sound/SilentPcmSoundOutputTest \
    vsdk/toolkit/media/sound/SoundMixerTest \
    vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometricTest \
    vsdk/toolkit/physics/doom/DoomDemoPlaybackTest \
    vsdk/toolkit/physics/doom/DoomPlayerMotionTest \
    vsdk/toolkit/physics/doom/DoomSceneWalkerTest \
    vsdk/toolkit/render/ThickLineTessellatorTest \
    vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainterTest \
    vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainterTest \
    vsdk/toolkit/render/gizmo/LightGizmo3DPainterTest \
    vsdk/toolkit/render/gizmo/Gizmo3DDrawListTest \
    vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainterTest \
    vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainterTest \
    vsdk/toolkit/render/gizmo/RotateGizmo3DPainterTest \
    vsdk/toolkit/render/gizmo/ScaleGizmo3DPainterTest \
    vsdk/toolkit/render/gizmo/TranslateGizmo3DPainterTest \
    vsdk/toolkit/render/viewport/ViewportDecorationPainterTest \
    vsdk/toolkit/render/feedback/ProgressMonitorPainterTest \
    vsdk/toolkit/render/TriangleArrayBuilderTest \
    vsdk/toolkit/render/CameraVolumePainterTest \
    vsdk/toolkit/render/BoundingBoxPainterTest \
    vsdk/toolkit/render/MatrixAxesPainterTest \
    vsdk/toolkit/render/SelectionCornersTest \
    vsdk/toolkit/render/doom/DoomBspLeafPainterTest \
    vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainterTest \
    vsdk/toolkit/render/doom/DoomBspNodePainterTest \
    vsdk/toolkit/render/doom/DoomBspTreeLayoutTest \
    vsdk/toolkit/render/doom/DoomBspTreePainterTest \
    vsdk/toolkit/render/doom/DoomColorMapPainterTest \
    vsdk/toolkit/render/doom/DoomLineBlockGridPainterTest \
    vsdk/toolkit/render/doom/DoomLineSideElevationPainterTest \
    vsdk/toolkit/render/doom/DoomMapLinePainterTest \
    vsdk/toolkit/render/doom/DoomMapThingPainterTest \
    vsdk/toolkit/render/doom/DoomMapVertexPainterTest \
    vsdk/toolkit/render/doom/DoomSectorFlatsPainterTest \
    vsdk/toolkit/render/doom/DoomSectorMeshGroupsTest \
    vsdk/toolkit/render/doom/DoomSectorReachPairPainterTest \
    vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainterTest \
    vsdk/toolkit/render/doom/DoomTextureCompositionPainterTest \
    vsdk/toolkit/render/doom/DoomTextureLumpPainterTest \
    vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainterTest \
    vsdk/toolkit/render/hiddenLine/WireframeRendererTest \
    vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRendererTest \
    vsdk/toolkit/render/illumination/ConstantAmbientProviderTest \
    vsdk/toolkit/render/illumination/IndirectIlluminationCompositionTest \
    vsdk/toolkit/render/illumination/IndirectIlluminationSelectorTest \
    vsdk/toolkit/render/illumination/NoIndirectIlluminationProviderTest \
    vsdk/toolkit/render/raytracing/ParallelRaytracerStressTest \
    vsdk/toolkit/render/raytracing/ParallelRaytracerTest \
    vsdk/toolkit/render/raytracing/RefractionRenderTest \
    vsdk/toolkit/render/raytracing/SnellRefractionTest \
    vsdk/toolkit/render/shaders/LightingShaderIndirectIlluminationTest \
    vsdk/toolkit/render/shaders/ShadowTransmittanceTest

HELPER_OBJECTS = $(patsubst %.cpp,buildmk/%.o,$(HELPER_SOURCES))
PROGRAMS = $(patsubst %,build/%,$(TESTS))

all: $(PROGRAMS)

build/%: buildmk/%.o $(HELPER_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $< $(HELPER_OBJECTS) $(LIBS) $(EXTRA_LIBS)

buildmk/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

list:
	@echo $(TESTS)

clean:
	rm -rf buildmk build

# The objects are kept (not removed as intermediate files of the programs):
# GNU make 3.75 (Debian 1.1) ignores ".SECONDARY:" without prerequisites and
# would compile the helpers again for every program, so they are listed in
# .PRECIOUS too
.SECONDARY:
.PRECIOUS: $(HELPER_OBJECTS) $(patsubst %,buildmk/%.o,$(TESTS))

.PHONY: all list clean
