package vsdk.toolkit.render.globalIllumination.galerkin;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryNodeKind;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolverTest.cpp`;
each test method has the name of its cpp test.
*/
class GalerkinSolverTest
{
    /** The form factor between two parallel, facing unit squares at distance 1 */
    private static final double PARALLEL_SQUARES_FORM_FACTOR = 0.1998244;

    private static final class EmptyWorkspace extends GalerkinVisibilityWorkspace {
        EmptyWorkspace() {
        }
    }

    /** Nothing blocks any ray: a scene without occluders */
    private static final class OpenVisibility extends GalerkinVisibilityQuery {
        @Override
        public GalerkinVisibilityWorkspace newWorkspace() {
            return new EmptyWorkspace();
        }

        @Override
        public int anyFrontFaceHit(
            Ray ray,
            double minimumDistance,
            double[] maximumDistance,
            GalerkinRayExclusions exclusions,
            GalerkinVisibilityWorkspace workspace)
        {
            return -1;
        }
    }

    /**
    An application of the facade without any scene model of its own: face 0 is a
    unit square on z = 0 facing up, with the given reflectance; face 1 a unit
    square on z = 1 facing down that emits pi (radiance 1) and reflects nothing.
    One face set node holds both: the cluster root and the scene hierarchy
    */
    private static final class ParallelSquares {
        private final GalerkinFaceTable faces;
        private final GalerkinGeometryTable geometries;
        private final OpenVisibility visibility;
        private final GalerkinSolver solver;

        ParallelSquares(double reflectance, boolean clustered) {
            faces = new GalerkinFaceTable();
            geometries = new GalerkinGeometryTable();
            visibility = new OpenVisibility();
            solver = new GalerkinSolver();
            final Vector3Dd[] receiver = {
                new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(0, 1, 0)
            };
            final Vector3Dd[] emitter = {
                new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 1), new Vector3Dd(1, 1, 1), new Vector3Dd(1, 0, 1)
            };
            final ColorRgb black = new ColorRgb(0.0, 0.0, 0.0);
            faces.addFace(0, new PlanarFace(4, receiver), new ColorRgb(reflectance, reflectance, reflectance), black, false, -1);
            faces.addFace(1, new PlanarFace(4, emitter), black, new ColorRgb(Math.PI, Math.PI, Math.PI), true, -1);

            final int node = geometries.addNode(
                GalerkinGeometryNodeKind.FACE_SET, true,
                new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1)), 0, 1);
            ArrayList<Integer> items = new ArrayList<>();
            items.add(0);
            items.add(1);
            geometries.setItems(node, items);
            geometries.setClusterRoot(node);
            geometries.addToSceneWorld(node);

            solver.getState().setClustered(clustered ? 1 : 0);
            solver.setFaces(faces);
            solver.setGeometries(geometries);
            solver.setRadiometry(GalerkinRadiometry.fromFaces(faces));
            solver.setVisibility(visibility, null);
        }

        GalerkinSolver getSolver() {
            return solver;
        }

        GalerkinFaceTable getFaces() {
            return faces;
        }

        /** Iterates until the solve converges, at most the given number of iterations */
        void solve(int maximumIterations) {
            for ( int i = 0; i < maximumIterations && !solver.doStep(false, 1e-6); i++ ) {
                // Nothing more to do per iteration
            }
        }
    }

    @Test
    void given_facesOnly_when_summarizing_then_radiometryFollowsTheFaces()
    {
        // 1. Arrange
        ParallelSquares scene = new ParallelSquares(0.5, false);

        // Action
        final GalerkinRadiometry radiometry = GalerkinRadiometry.fromFaces(scene.getFaces());

        // Assert: (pi / (pi 2)) / (1 - 0.5 / 2) = 2 / 3
        expectNear(2.0, radiometry.getTotalArea(), 1e-12);
        expectNear(1.0, radiometry.getMaxSelfEmittedRadiance().getR(), 1e-12);
        expectNear(Math.PI, radiometry.getMaxSelfEmittedPower().getG(), 1e-12);
        expectNear(2.0 / 3.0, radiometry.getEstimatedAverageRadiance().getB(), 1e-12);
    }

    @Test
    void given_parallelSquares_when_solving_then_receiverReflectsFormFactorTimesEmission()
    {
        // 1. Arrange
        ParallelSquares scene = new ParallelSquares(0.5, false);
        GalerkinSolver solver = scene.getSolver();

        // Action
        solver.initialize();
        scene.solve(20);

        // Assert: L = rho F Le on the receiver; the emitter keeps its own radiance
        final double expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
        expectGt(solver.getIterationNumber(), 0);
        expectNear(expected, solver.getFaceRadiance(0).getR(), 0.02 * expected);
        expectNear(1.0, solver.getFaceRadiance(1).getR(), 1e-12);
        // The center of the receiver sees more of the emitter than its average point
        expectGt(solver.radianceAt(0, 0.5, 0.5).getR(), solver.getFaceRadiance(0).getR());
        solver.destroy();
    }

    @Test
    void given_clusters_when_solving_then_resultMatchesTheAnalyticValue()
    {
        // 1. Arrange
        ParallelSquares scene = new ParallelSquares(0.5, true);
        GalerkinSolver solver = scene.getSolver();

        // Action
        solver.initialize();
        scene.solve(20);

        // Assert
        final double expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
        expectNe(null, solver.getTopCluster());
        expectNear(expected, solver.getFaceRadiance(0).getG(), 0.02 * expected);
        solver.destroy();
    }

    @Test
    void given_twoSolvers_when_interleavingIterations_then_eachKeepsItsOwnState()
    {
        // 1. Arrange: a solve alone, and the same solve interleaved with another one
        ParallelSquares alone = new ParallelSquares(0.25, false);
        ParallelSquares brighter = new ParallelSquares(0.5, false);
        ParallelSquares darker = new ParallelSquares(0.25, false);
        alone.getSolver().initialize();
        for ( int i = 0; i < 10; i++ ) {
            alone.getSolver().doStep(false, 1e-6);
        }
        brighter.getSolver().initialize();
        darker.getSolver().initialize();

        // Action
        for ( int i = 0; i < 10; i++ ) {
            brighter.getSolver().doStep(false, 1e-6);
            darker.getSolver().doStep(false, 1e-6);
        }

        // Assert: the interleaved solve gives exactly the result of the solve alone
        expectEq(alone.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
        expectEq(alone.getSolver().radianceAt(0, 0.25, 0.75).getG(), darker.getSolver().radianceAt(0, 0.25, 0.75).getG());
        expectGt(brighter.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
        expectEq(10, brighter.getSolver().getIterationNumber());
        expectEq(10, darker.getSolver().getIterationNumber());
        alone.getSolver().destroy();
        brighter.getSolver().destroy();
        darker.getSolver().destroy();
    }

    @Test
    void given_uninitializedSolver_when_stepping_then_reportsDone()
    {
        // 1. Arrange
        GalerkinSolver solver = new GalerkinSolver();

        // Action
        final boolean done = solver.doStep(false, 1e-6);

        // Assert
        expectTrue(done);
        expectLt(solver.getIterationNumber(), 0);
    }
}
