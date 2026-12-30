package vsdk.toolkit.render.hiddenLine;

import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.SimpleTestGeometryLibrary;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.io.geometry.stepCad.reader.StepReader;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import java.text.DecimalFormatSymbols;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
The parallel Appel renderer draws exactly the lines of the serial one: the
same lines, in the same order, with the same bits, and the same diagnostics,
whatever the number of threads, the size of the blocks and the order in
which the threads take them. It also keeps the visibility-query caches of
the solids consistent through failures, interruptions, concurrent calls and
the disposal of its threads.
*/
class ParallelHiddenLineRendererTest
{
    private static final int[][] CONFIGURATIONS = {
        // threads (0: one per processor), edges per block, scheduling seed
        {1, 0, 0}, {2, 1, 0}, {4, 7, 99}, {0, 0, 0}, {0, 3, 12345}
    };

    @Test
    void given_rotatedKurlanderBowl_when_renderingInParallel_then_linesAreTheSerialOnes()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid bowl = readKurlanderBowl();
        int[][] rotations = {{0, 0, 0}, {45, 30, 10}};

        for ( int[] angles : rotations ) {
            List<SimpleBody> scene = List.of(createBody(bowl,
                rotation(angles[0], angles[1], angles[2]), new Vector3Dd(),
                null));
            Calligraphic2DBuffer[] expected = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(scene,
                createFeaturedCamera(), expected[0], expected[1], expected[2]);

            for ( int[] configuration : CONFIGURATIONS ) {
                ParallelHiddenLineRenderer renderer = createRenderer(configuration);
                Calligraphic2DBuffer[] lines = newLineSets();

                // Action
                renderer.executeAppelAlgorithm(scene, createFeaturedCamera(),
                    lines[0], lines[1], lines[2]);
                renderer.dispose();

                // Assert
                assertSameLineSets("bowl " + angles[0] + " " + angles[1] + " " +
                    angles[2] + ", configuration " + configuration[0] + " " +
                    configuration[1] + " " + configuration[2], expected, lines);
            }
        }
    }

    @Test
    void given_bodiesSharingGeometry_when_renderingInParallel_then_linesFreeLinesAndDiagnosticsAreTheSerialOnes()
    {
        // 1. Arrange
        List<SimpleBody> scene = createOccludingBodies();
        Camera[] cameras = {createFarCamera(false), createFarCamera(true)};
        List<Calligraphic3DBuffer> freeLines = createGrid();

        for ( Camera camera : cameras ) {
            Calligraphic2DBuffer[] expected = newLineSets();
            ArrayList<Calligraphic2DBuffer> expectedFreeVisible = newFreeLineSets(2);
            ArrayList<Calligraphic2DBuffer> expectedFreeHidden = newFreeLineSets(2);
            HiddenLineRenderer.executeAppelAlgorithm(scene, camera, expected[0],
                expected[1], expected[2], freeLines, expectedFreeVisible,
                expectedFreeHidden);
            HiddenLineRenderer.AppelAlgorithmDump expectedDump =
                HiddenLineRenderer.executeAppelAlgorithmWithDiagnostics(scene,
                    camera, new Calligraphic2DBuffer(),
                    new Calligraphic2DBuffer(), new Calligraphic2DBuffer());

            for ( int[] configuration : CONFIGURATIONS ) {
                ParallelHiddenLineRenderer renderer = createRenderer(configuration);
                Calligraphic2DBuffer[] lines = newLineSets();
                ArrayList<Calligraphic2DBuffer> freeVisible = newFreeLineSets(2);
                ArrayList<Calligraphic2DBuffer> freeHidden = newFreeLineSets(2);

                // Action
                renderer.executeAppelAlgorithm(scene, camera, lines[0],
                    lines[1], lines[2], freeLines, freeVisible, freeHidden);
                HiddenLineRenderer.AppelAlgorithmDump dump =
                    renderer.executeAppelAlgorithmWithDiagnostics(scene, camera,
                        new Calligraphic2DBuffer(), new Calligraphic2DBuffer(),
                        new Calligraphic2DBuffer());
                renderer.dispose();

                // Assert
                String what = "configuration " + configuration[0] + " " +
                    configuration[1] + " " + configuration[2];
                assertSameLineSets(what, expected, lines);
                for ( int i = 0; i < 2; i++ ) {
                    assertSameLines(what + ", visible free lines " + i,
                        expectedFreeVisible.get(i), freeVisible.get(i));
                    assertSameLines(what + ", hidden free lines " + i,
                        expectedFreeHidden.get(i), freeHidden.get(i));
                }
                assertSameDump(what, expectedDump, dump);
            }
        }
    }

    @Test
    void given_oneLargeSolid_when_renderingInParallel_then_itsEdgesAreDividedInBlocks()
    {
        // 1. Arrange
        PolyhedralBoundedSolid sphere =
            new Sphere(1.0).exportToPolyhedralBoundedSolid(64, 32);
        List<SimpleBody> scene = List.of(createBody(sphere,
            rotation(15, 20, 0), new Vector3Dd(), new Vector3Dd(1.0, 0.8, 1.2)));
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(scene, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(4);
        Calligraphic2DBuffer[] lines = newLineSets();

        // Action
        renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0],
            lines[1], lines[2]);
        renderer.dispose();

        // Assert
        assertSameLineSets("sphere", expected, lines);
        assertThat(renderer.getLastTimings().getNumberOfBlocks())
            .isGreaterThan(1);
        assertThat(renderer.getLastTimings().getNumberOfWorkers()).isEqualTo(4);
        assertThat(renderer.getLastTimings().getNumberOfEdges())
            .isEqualTo(sphere.getEdgesList().size());
    }

    @Test
    void given_emptySceneAndFilledBuffers_when_renderingInParallel_then_buffersKeepTheirLines()
    {
        // 1. Arrange
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(2);
        Calligraphic2DBuffer[] lines = newLineSets();
        lines[0].add2DLine(0.5, 0.25, -0.5, -0.25);

        // Action
        renderer.executeAppelAlgorithm(new ArrayList<SimpleBody>(),
            createFeaturedCamera(), lines[0], lines[1], lines[2]);
        renderer.dispose();

        // Assert
        assertThat(lines[0].getNumLines()).isEqualTo(1);
        assertThat(lines[1].getNumLines()).isZero();
        assertThat(lines[2].getNumLines()).isZero();
        assertThat(renderer.getLastTimings().getNumberOfEdges()).isZero();
    }

    @Test
    void given_bodyWithoutBoundaryRepresentation_when_renderingInParallel_then_itIsProcessedOnTheCallerThread()
    {
        // 1. Arrange
        SimpleBody box = new SimpleBody();
        box.setGeometry(new Box(new Vector3Dd(0.6, 0.4, 0.3)));
        box.setPosition(new Vector3Dd(0.2, 0.1, 0.0));
        box.setRotation(rotation(20, 0, 0));
        box.setRotationInverse(rotation(20, 0, 0).inverse());
        List<SimpleBody> scene = List.of(box, createBody(
            SimpleTestGeometryLibrary.createTestObjectAPPE1967_1(),
            new Matrix4x4d(), new Vector3Dd(-0.5, 0.3, -0.2), null));
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(scene, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(4);
        renderer.setEdgesPerBlock(1);
        Calligraphic2DBuffer[] lines = newLineSets();

        // Action
        renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0],
            lines[1], lines[2]);
        renderer.dispose();

        // Assert
        assertSameLineSets("mixed geometry", expected, lines);
        assertThat(renderer.getLastTimings().getNumberOfBlocks()).isZero();
    }

    @Test
    void given_repeatedFramesAndDisposal_when_renderingAgain_then_linesStayTheSameAndCachesAreReleased()
    {
        // 1. Arrange
        List<SimpleBody> scene = createOccludingBodies();
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(scene, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(3);
        renderer.setEdgesPerBlock(4);

        for ( int frame = 0; frame < 4; frame++ ) {
            Calligraphic2DBuffer[] lines = newLineSets();

            // Action
            renderer.executeAppelAlgorithm(scene, createFarCamera(false),
                lines[0], lines[1], lines[2]);
            if ( frame == 1 ) {
                renderer.dispose();
            }

            // Assert
            assertSameLineSets("frame " + frame, expected, lines);
            assertNoSolidIsQueried(scene);
        }
        renderer.dispose();
    }

    @Test
    void given_concurrentRequestsSharingASolid_when_rendering_then_eachOneGetsTheSerialLines()
        throws Exception
    {
        // 1. Arrange
        List<SimpleBody> scene = createOccludingBodies();
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(scene, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(4);
        renderer.setEdgesPerBlock(2);
        int numberOfRequests = 6;
        Calligraphic2DBuffer[][] lines = new Calligraphic2DBuffer[numberOfRequests][];
        AtomicReference<Throwable> failure = new AtomicReference<Throwable>();
        Thread[] threads = new Thread[numberOfRequests];

        // Action
        for ( int i = 0; i < numberOfRequests; i++ ) {
            final int request = i;
            lines[request] = newLineSets();
            threads[request] = new Thread(() -> {
                try {
                    for ( int repetition = 0; repetition < 3; repetition++ ) {
                        Calligraphic2DBuffer[] own = newLineSets();
                        if ( request % 3 == 0 ) {
                            // Serial requests share the solids too
                            HiddenLineRenderer.executeAppelAlgorithm(scene,
                                createFarCamera(false), own[0], own[1], own[2]);
                        }
                        else {
                            renderer.executeAppelAlgorithm(scene,
                                createFarCamera(false), own[0], own[1], own[2]);
                        }
                        lines[request] = own;
                    }
                }
                catch ( Throwable e ) {
                    failure.compareAndSet(null, e);
                }
            });
            threads[request].start();
        }
        for ( Thread thread : threads ) {
            thread.join();
        }
        renderer.dispose();

        // Assert
        assertThat(failure.get()).isNull();
        for ( int i = 0; i < numberOfRequests; i++ ) {
            assertSameLineSets("request " + i, expected, lines[i]);
        }
        assertNoSolidIsQueried(scene);
    }

    @Test
    void given_failingBlock_when_renderingInParallel_then_callFailsWithoutPartialLinesAndReleasesCaches()
    {
        // 1. Arrange
        List<SimpleBody> scene = new ArrayList<SimpleBody>(createOccludingBodies());
        FailingSolid failing = new FailingSolid(40);
        scene.add(createBody(failing, new Matrix4x4d(), new Vector3Dd(), null));
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(4);
        renderer.setEdgesPerBlock(2);
        Calligraphic2DBuffer[] lines = newLineSets();
        lines[1].add2DLine(0.1, 0.2, 0.3, 0.4);

        // Action and assert
        assertThatThrownBy(() -> renderer.executeAppelAlgorithm(scene,
            createFarCamera(false), lines[0], lines[1], lines[2]))
            .isInstanceOf(IllegalStateException.class);
        assertThat(lines[0].getNumLines()).isZero();
        assertThat(lines[1].getNumLines()).isEqualTo(1);
        assertThat(lines[2].getNumLines()).isZero();
        assertNoSolidIsQueried(scene);

        // The renderer keeps working after the failure
        List<SimpleBody> healthy = createOccludingBodies();
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(healthy, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        Calligraphic2DBuffer[] after = newLineSets();
        renderer.executeAppelAlgorithm(healthy, createFarCamera(false),
            after[0], after[1], after[2]);
        renderer.dispose();
        assertSameLineSets("after a failure", expected, after);
    }

    @Test
    void given_interruptedCaller_when_renderingInParallel_then_callFailsAfterTheWorkersAndReleasesCaches()
    {
        // 1. Arrange
        List<SimpleBody> scene = createOccludingBodies();
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(4);
        renderer.setEdgesPerBlock(2);
        Calligraphic2DBuffer[] lines = newLineSets();
        boolean stillInterrupted;

        // Action
        Thread.currentThread().interrupt();
        try {
            assertThatThrownBy(() -> renderer.executeAppelAlgorithm(scene,
                createFarCamera(false), lines[0], lines[1], lines[2]))
                .isInstanceOf(IllegalStateException.class);
        }
        finally {
            stillInterrupted = Thread.interrupted();
        }
        renderer.dispose();

        // Assert
        assertThat(stillInterrupted).isTrue();
        assertThat(lines[0].getNumLines()).isZero();
        assertThat(lines[1].getNumLines()).isZero();
        assertThat(lines[2].getNumLines()).isZero();
        assertNoSolidIsQueried(scene);
    }

    @Test
    void given_disposalDuringARendering_when_itEnds_then_itIsCompleteOrFailedAndCachesAreReleased()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid sphere =
            new Sphere(1.0).exportToPolyhedralBoundedSolid(48, 24);
        List<SimpleBody> scene = List.of(createBody(sphere, rotation(15, 20, 0),
            new Vector3Dd(), null));
        Calligraphic2DBuffer[] expected = newLineSets();
        HiddenLineRenderer.executeAppelAlgorithm(scene, createFarCamera(false),
            expected[0], expected[1], expected[2]);
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(2);
        renderer.setEdgesPerBlock(8);
        Calligraphic2DBuffer[] lines = newLineSets();
        AtomicReference<Throwable> failure = new AtomicReference<Throwable>();

        // Action
        Thread rendering = new Thread(() -> {
            try {
                renderer.executeAppelAlgorithm(scene, createFarCamera(false),
                    lines[0], lines[1], lines[2]);
            }
            catch ( Throwable e ) {
                failure.set(e);
            }
        });
        rendering.start();
        Thread.sleep(20);
        renderer.dispose();
        rendering.join();

        // Assert
        if ( failure.get() == null ) {
            assertSameLineSets("completed", expected, lines);
        }
        else {
            assertThat(failure.get()).isInstanceOf(IllegalStateException.class);
            assertThat(lines[0].getNumLines()).isZero();
            assertThat(lines[1].getNumLines()).isZero();
            assertThat(lines[2].getNumLines()).isZero();
        }
        assertNoSolidIsQueried(scene);
        Calligraphic2DBuffer[] again = newLineSets();
        renderer.executeAppelAlgorithm(scene, createFarCamera(false), again[0],
            again[1], again[2]);
        renderer.dispose();
        assertSameLineSets("after the disposal", expected, again);
    }

    //= Fixtures ===========================================================

    /**
    An empty solid whose quantitative invisibility fails after a number of
    queries: a body of it in a scene makes the processing of edges fail.
    */
    private static final class FailingSolid extends PolyhedralBoundedSolid
    {
        private final AtomicInteger remainingQueries;

        FailingSolid(int queries)
        {
            remainingQueries = new AtomicInteger(queries);
        }

        @Override
        public int computeQuantitativeInvisibility(Vector3Dd origin, Vector3Dd p)
        {
            if ( remainingQueries.decrementAndGet() < 0 ) {
                throw new IllegalStateException("Injected failure");
            }
            return 0;
        }
    }

    private static ParallelHiddenLineRenderer createRenderer(int[] configuration)
    {
        ParallelHiddenLineRenderer renderer = configuration[0] > 0 ?
            new ParallelHiddenLineRenderer(configuration[0]) :
            new ParallelHiddenLineRenderer();
        renderer.setEdgesPerBlock(configuration[1]);
        renderer.setSchedulingSeed(configuration[2]);
        return renderer;
    }

    /**
    Two bodies sharing one solid, with distinct rotations, positions and a
    nonuniform scale, and a third solid; they occlude each other.
    */
    private static List<SimpleBody> createOccludingBodies()
    {
        PolyhedralBoundedSolid shared =
            SimpleTestGeometryLibrary.createTestObjectMANT1986_1();
        PolyhedralBoundedSolid other =
            SimpleTestGeometryLibrary.createTestObjectAPPE1967_1();
        return List.of(
            createBody(shared, rotation(10, 5, 0), new Vector3Dd(), null),
            createBody(shared, rotation(-35, 0, 20),
                new Vector3Dd(0.4, 0.6, 0.1), new Vector3Dd(0.7, 1.3, 0.5)),
            createBody(other, new Matrix4x4d(), new Vector3Dd(-0.5, 0.3, -0.2),
                new Vector3Dd(0.5, 0.5, 0.5)));
    }

    /** A grid of free lines through the bodies, and its axes */
    private static List<Calligraphic3DBuffer> createGrid()
    {
        Calligraphic3DBuffer grid = new Calligraphic3DBuffer();
        Calligraphic3DBuffer axes = new Calligraphic3DBuffer();

        for ( int i = 0; i <= 14; i++ ) {
            double c = -1.4 + 0.2 * i;
            Calligraphic3DBuffer target = i == 7 ? axes : grid;
            target.add3DLine(new Vector3Dd(c, -1.4, 0.05),
                new Vector3Dd(c, 1.4, 0.05));
            target.add3DLine(new Vector3Dd(-1.4, c, 0.05),
                new Vector3Dd(1.4, c, 0.05));
        }
        return List.of(grid, axes);
    }

    private static SimpleBody createBody(PolyhedralBoundedSolid solid,
                                         Matrix4x4d rotation,
                                         Vector3Dd position, Vector3Dd scale)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(solid);
        body.setPosition(position);
        body.setRotation(rotation);
        body.setRotationInverse(rotation.inverse());
        if ( scale != null ) {
            body.setScale(scale);
        }
        return body;
    }

    /** The rotation Rz * Rx * Ry of the angles about z, x and y, in degrees. */
    private static Matrix4x4d rotation(double z, double x, double y)
    {
        return new Matrix4x4d().axisRotation(Math.toRadians(z), 0, 0, 1)
            .multiply(new Matrix4x4d().axisRotation(Math.toRadians(x), 1, 0, 0))
            .multiply(new Matrix4x4d().axisRotation(Math.toRadians(y), 0, 1, 0));
    }

    private static Camera createFeaturedCamera()
    {
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(2.0, -1.0, 2.0));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(135.0), Math.toRadians(-35.0), 0.0));
        camera.updateVectors();
        return camera;
    }

    /**
    A perspective camera, or an orthogonal one moved far back along its
    viewing direction, with its planes, for the lines of sight of the
    quantitative invisibility (as the scene editor does).
    */
    private static Camera createFarCamera(boolean orthogonal)
    {
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(4.0, -2.4, 3.2));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(149.0), Math.toRadians(-38.0), 0.0));
        camera.updateVectors();
        if ( !orthogonal ) {
            return camera;
        }
        double distance = 1000.0;
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        Camera eye = new Camera(camera);
        Vector3Dd front = camera.getFront().normalized();
        eye.setPosition(camera.getPosition().subtract(front.multiply(distance)));
        eye.setNearPlaneDistance(camera.getNearPlaneDistance() + distance);
        eye.setFarPlaneDistance(camera.getFarPlaneDistance() + distance);
        return eye;
    }

    private static PolyhedralBoundedSolid readKurlanderBowl() throws Exception
    {
        return StepReader.readSolid(new File(vitralRepositoryRoot() +
            "/etc/solids/kurlanderBowl.step"));
    }

    private static Calligraphic2DBuffer[] newLineSets()
    {
        return new Calligraphic2DBuffer[] {new Calligraphic2DBuffer(),
            new Calligraphic2DBuffer(), new Calligraphic2DBuffer()};
    }

    private static ArrayList<Calligraphic2DBuffer> newFreeLineSets(int n)
    {
        ArrayList<Calligraphic2DBuffer> sets = new ArrayList<Calligraphic2DBuffer>();
        for ( int i = 0; i < n; i++ ) {
            sets.add(new Calligraphic2DBuffer());
        }
        return sets;
    }

    private static void assertNoSolidIsQueried(List<SimpleBody> scene)
    {
        for ( SimpleBody body : scene ) {
            if ( body.getGeometry() instanceof PolyhedralBoundedSolid solid ) {
                assertThat(HiddenLineRenderer.isQueryingSolid(solid)).isFalse();
            }
        }
    }

    private static void assertSameLineSets(String what,
                                           Calligraphic2DBuffer[] expected,
                                           Calligraphic2DBuffer[] actual)
    {
        String[] names = {"contour", "visible", "hidden"};
        for ( int i = 0; i < 3; i++ ) {
            assertSameLines(what + ", " + names[i] + " lines", expected[i],
                actual[i]);
        }
    }

    /** Same number of lines, and the same bits in each coordinate. */
    private static void assertSameLines(String what,
                                        Calligraphic2DBuffer expected,
                                        Calligraphic2DBuffer actual)
    {
        assertThat(actual.getNumLines()).as(what)
            .isEqualTo(expected.getNumLines());
        assertThat(lineBits(actual)).as(what).isEqualTo(lineBits(expected));
    }

    /** The bits of the coordinates of the lines, in order */
    private static long[] lineBits(Calligraphic2DBuffer lines)
    {
        long[] bits = new long[4 * lines.getNumLines()];
        for ( int i = 0; i < lines.getNumLines(); i++ ) {
            Vector3Dd[] ends = lines.get2DLine(i);
            bits[4 * i] = Double.doubleToRawLongBits(ends[0].x());
            bits[4 * i + 1] = Double.doubleToRawLongBits(ends[0].y());
            bits[4 * i + 2] = Double.doubleToRawLongBits(ends[1].x());
            bits[4 * i + 3] = Double.doubleToRawLongBits(ends[1].y());
        }
        return bits;
    }

    private static void assertSameDump(String what,
                                       HiddenLineRenderer.AppelAlgorithmDump expected,
                                       HiddenLineRenderer.AppelAlgorithmDump actual)
    {
        assertThat(actual.getEdges().size()).as(what).isEqualTo(expected.getEdges().size());
        for ( int i = 0; i < expected.getEdges().size(); i++ ) {
            HiddenLineRenderer.AppelEdgeDump e = expected.getEdges().get(i);
            HiddenLineRenderer.AppelEdgeDump a = actual.getEdges().get(i);
            String edge = what + ", edge dump " + i;
            assertThat(a.getEdgeIndex()).as(edge).isEqualTo(e.getEdgeIndex());
            assertThat(a.getEdgeTypeName()).as(edge).isEqualTo(e.getEdgeTypeName());
            assertThat(a.getFace1Id()).as(edge).isEqualTo(e.getFace1Id());
            assertThat(a.getFace2Id()).as(edge).isEqualTo(e.getFace2Id());
            assertThat(a.getStart()).as(edge).isEqualTo(e.getStart());
            assertThat(a.getEnd()).as(edge).isEqualTo(e.getEnd());
            assertThat(a.getSegments().size()).as(edge).isEqualTo(e.getSegments().size());
            for ( int j = 0; j < e.getSegments().size(); j++ ) {
                HiddenLineRenderer.AppelSegmentDump es = e.getSegments().get(j);
                HiddenLineRenderer.AppelSegmentDump as = a.getSegments().get(j);
                assertThat(as.getTStart()).as(edge).isEqualTo(es.getTStart());
                assertThat(as.getTEnd()).as(edge).isEqualTo(es.getTEnd());
                assertThat(as.getMidpoint()).as(edge).isEqualTo(es.getMidpoint());
                assertThat(as.getMidpointQuantitativeInvisibility()).as(edge)
                    .isEqualTo(es.getMidpointQuantitativeInvisibility());
                assertThat(as.getClassification()).as(edge)
                    .isEqualTo(es.getClassification());
            }
        }
    }

    @Test
    void given_configuration_when_set_then_isKeptAndTheWrongOneIsRejected()
    {
        // 1. Arrange
        ParallelHiddenLineRenderer renderer = new ParallelHiddenLineRenderer(3);
        ArrayList<SimpleBody> bodies = new ArrayList<SimpleBody>();
        Calligraphic2DBuffer[] out = newLineSets();

        // Action
        renderer.setEdgesPerBlock(5);
        renderer.setSchedulingSeed(77);

        // Assert
        assertThat(renderer.getNumberOfThreads()).isEqualTo(3);
        assertThat(renderer.getEdgesPerBlock()).isEqualTo(5);
        assertThat(renderer.getSchedulingSeed()).isEqualTo(77);
        assertThatThrownBy(() -> renderer.setEdgesPerBlock(-1)).isInstanceOf(IllegalArgumentException.class);
        assertThat(renderer.getEdgesPerBlock()).isEqualTo(5);
        assertThatThrownBy(() -> new ParallelHiddenLineRenderer(0)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> renderer.executeAppelAlgorithm(bodies, null, out[0], out[1], out[2]))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> renderer.executeAppelAlgorithm(bodies, new Camera(), out[0], null, out[2]))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_timings_when_written_then_eachOneIsInMilliseconds()
    {
        // 1. Arrange
        ParallelHiddenLineTimings timings = new ParallelHiddenLineTimings();
        timings.setNumberOfEdges(7);
        timings.setNumberOfBlocks(5);
        timings.setNumberOfWorkers(3);
        timings.setPreparationNanoseconds(1500000);
        timings.setTransferNanoseconds(2000000);
        timings.setEdgeProcessingNanoseconds(30000000);
        timings.setMergeNanoseconds(4250000);
        timings.setFreeLinesNanoseconds(5000);
        timings.setTotalNanoseconds(42755000);

        // Action
        String text = timings.toString();

        // Assert: Java writes the decimal separator of the locale
        String expected = "edges 7, blocks 5, workers 3: preparation 1.500 ms, transfer 2.000 ms, " +
            "edges 30.000 ms, merge 4.250 ms, free lines 0.005 ms, total 42.755 ms";
        assertThat(text).isEqualTo(expected.replace('.', new DecimalFormatSymbols().getDecimalSeparator()));
        assertThat(timings.getPreparationNanoseconds()).isEqualTo(1500000);
        assertThat(timings.getTransferNanoseconds()).isEqualTo(2000000);
        assertThat(timings.getEdgeProcessingNanoseconds()).isEqualTo(30000000);
        assertThat(timings.getMergeNanoseconds()).isEqualTo(4250000);
        assertThat(timings.getFreeLinesNanoseconds()).isEqualTo(5000);
        assertThat(timings.getTotalNanoseconds()).isEqualTo(42755000);
        timings.clear();
        assertThat(timings.getTotalNanoseconds()).isZero();
        assertThat(timings.getNumberOfEdges()).isZero();
    }
}
