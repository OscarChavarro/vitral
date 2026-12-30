package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.DiscontinuityMeshingConfiguration;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction.LocalMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.PointFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryNodeKind;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The solver of the discontinuity meshing on scenes of a few patches: energy
that arrives is the one of the analytic form factors, a closed room converges
to the geometric series, and the solution does not depend on the threads.
*/
class ParallelJacobiSolverTest {
    private static final double EPSILON = 1.0e-6;

    private static DiscontinuityMeshingConfiguration configuration(
        int threads, double threshold, double minimumArea, DiscontinuityMeshingConfiguration.DiscontinuityMode mode,
        int levels, DiscontinuityMeshingConfiguration.LocalPass localPass, DiscontinuityMeshingConfiguration.Shading shading) {
        return new DiscontinuityMeshingConfiguration(
            threads, threshold, minimumArea, mode, levels, localPass, shading, "", "", 0.0);
    }

    private static ParallelJacobiSolver solverOf(GalerkinTestScene scene, final DiscontinuityMeshingConfiguration options) {
        return new ParallelJacobiSolver(
            options, scene.getMeshes(), scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes(),
            scene.getVisibility(), GalerkinRadiometry.fromFaces(scene.getFaces()), 1000);
    }

    /** The area average of the radiance of a mesh */
    private static double averageRadiance(final PatchMesh mesh) {
        double power = 0.0;
        double area = 0.0;
        for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
            power += mesh.getRoot(i).getArea() * mesh.getRoot(i).getRadiance().getR();
            area += mesh.getRoot(i).getArea();
        }
        return power / area;
    }

    /** A light over a floor with a square between them, and a wall that stands on the floor */
    private static void shadowScene(GalerkinTestScene scene) {
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, Math.PI);
        scene.addFloor(0, 0, 1, 1, 0.5, 0);
        scene.addRectangle(new Vector3Dd(2.5, -1, 0), new Vector3Dd(0, 0, 1), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.groupFaces(1);
        scene.buildMeshes();
    }

    @Test
    void theLightThatArrivesIsTheOneOfTheFormFactor() {
        // Arrange: a floor that reflects a half under a light of radiance 1
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, Math.PI);
        scene.groupFaces(1);
        scene.buildMeshes();
        ParallelJacobiSolver solver = solverOf(scene, configuration(
            2, 1.0e-3, 1.0e-4, DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES, 1,
            DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_A));

        // Act
        solver.iterate(EPSILON);
        solver.iterate(EPSILON);
        solver.buildLocalPass();

        // Assert
        expectNear(0.5 * GalerkinTestScene.parallelSquares(), averageRadiance(scene.getMeshes().get(0)), 1.0e-3);
        expectNear(1.0, averageRadiance(scene.getMeshes().get(1)), 1.0e-12);
        expectEq(2, solver.getIterationNumber());
        expectEq(3, solver.getNumberOfClusters());
        expectGt(solver.getNumberOfElements(), 1000);
        expectTrue(solver.getNumberOfLinks() >= solver.getNumberOfClusterLinks());
        expectTrue(solver.getShadowRays() > 0);
        expectTrue(solver.getLocalTriangles() == 0);
        expectEq(0, solver.getSources().size());
        expectTrue(scene.getMeshes().get(0).getLocalMesh() == null);
        solver.destroy();
    }

    @Test
    void aClosedRoomConvergesToTheGeometricSeries() {
        // Arrange: every face emits radiance 1 and reflects a half: 1 / (1 - 1/2) = 2
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addRoom(0.5, Math.PI);
        scene.groupFaces(2);
        scene.buildMeshes();
        ParallelJacobiSolver solver = solverOf(scene, configuration(
            2, 2.0e-2, 2.0e-3, DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES, 1,
            DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_A));

        // Act: 1 + 1/2 + 1/4 + ... after n iterations
        double expected = 1.0;
        double before = 1.0;
        for ( int i = 0; i < 4; i++ ) {
            solver.iterate(EPSILON);
            expected = 1.0 + 0.5 * expected;

            // Assert
            for ( int m = 0; m < 6; m++ ) {
                expectNear(expected, averageRadiance(scene.getMeshes().get(m)), 0.05 * expected);
            }
            expectGt(averageRadiance(scene.getMeshes().get(0)), before);
            before = averageRadiance(scene.getMeshes().get(0));
        }
        solver.destroy();
    }

    @Test
    void theSolutionDoesNotDependOnTheThreads() {
        // Arrange / Act: the whole method with 1 and 4 threads
        GalerkinTestScene one = new GalerkinTestScene();
        GalerkinTestScene four = new GalerkinTestScene();
        shadowScene(one);
        shadowScene(four);
        ParallelJacobiSolver solverOfOne = solverOf(one, configuration(
            1, 2.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES, 2,
            DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_D));
        ParallelJacobiSolver solverOfFour = solverOf(four, configuration(
            4, 2.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES, 2,
            DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_D));
        for ( int i = 0; i < 2; i++ ) {
            solverOfOne.iterate(EPSILON);
            solverOfFour.iterate(EPSILON);
        }
        solverOfOne.buildLocalPass();
        solverOfFour.buildLocalPass();

        // Assert: the same bits
        expectEq(solverOfOne.getNumberOfElements(), solverOfFour.getNumberOfElements());
        expectTrue(solverOfOne.getNumberOfLinks() == solverOfFour.getNumberOfLinks());
        expectTrue(solverOfOne.getShadowRays() == solverOfFour.getShadowRays());
        expectTrue(solverOfOne.getLocalTriangles() == solverOfFour.getLocalTriangles());
        expectTrue(solverOfOne.getLocalTriangles() > 0);
        for ( int i = 0; i < 20; i++ ) {
            for ( int j = 0; j < 20; j++ ) {
                final Vector2Dd p = one.getMeshes().get(0).getFrame().toPlane(new Vector3Dd(-1.9 + 0.25 * i, -1.9 + 0.25 * j, 0));
                expectTrue(one.getMeshes().get(0).getLocalMesh().radianceAt(p).getR()
                    == four.getMeshes().get(0).getLocalMesh().radianceAt(p).getR());
            }
        }
        solverOfOne.destroy();
        solverOfFour.destroy();
    }

    @Test
    void theUmbraIsDarkAndTheLitFloorIsAnalytic() {
        // Arrange: only the light, the floor and the occluder, black behind
        final DiscontinuityMeshingConfiguration.LocalPass[] passes = {
            DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS,
            DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS,
            DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS};
        for ( int p = 0; p < 3; p++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            scene.addFloor(-2, -2, 0, 5, 0.5, 0);
            scene.addCeiling(0, 0, 2, 1, 0, Math.PI);
            scene.addFloor(0, 0, 1, 1, 0, 0);
            scene.groupFaces(1);
            scene.buildMeshes();
            ParallelJacobiSolver solver = solverOf(scene, configuration(
                2, 1.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES, 1,
                passes[p], DiscontinuityMeshingConfiguration.Shading.SHADING_D));

            // Act
            solver.iterate(EPSILON);
            solver.buildLocalPass();

            // Assert: the umbra is [0, 1] x [0, 1], the penumbra [-1, 2] x [-1, 2]
            final PatchMesh floor = scene.getMeshes().get(0);
            final LocalMesh mesh = floor.getLocalMesh();
            expectEq(1, solver.getSources().size());
            expectNear(0.0, mesh.radianceAt(floor.getFrame().toPlane(new Vector3Dd(0.5, 0.4, 0))).getR(), 1.0e-9);
            final Vector3Dd point = new Vector3Dd(2.6, 2.7, 0);
            final Vector3Dd[] first = {new Vector3Dd(0, 0, 2), new Vector3Dd(0, 1, 2), new Vector3Dd(1, 1, 2)};
            final Vector3Dd[] second = {new Vector3Dd(0, 0, 2), new Vector3Dd(1, 1, 2), new Vector3Dd(1, 0, 2)};
            final double expected = 0.5 * (
                PointFormFactor.toTriangle(point, new Vector3Dd(0, 0, 1), first, new Vector3Dd(0, 0, -1))
                + PointFormFactor.toTriangle(point, new Vector3Dd(0, 0, 1), second, new Vector3Dd(0, 0, -1)));
            expectNear(expected, mesh.radianceAt(floor.getFrame().toPlane(point)).getR(), 0.05 * expected);
            expectTrue(solver.getLocationSeconds() >= 0.0 && solver.getGlobalSeconds() > 0.0
                && solver.getLocalSeconds() > 0.0);
            solver.destroy();
        }
    }

    @Test
    void theFacesOfASingleSetExchangeLight() {
        // Arrange: the hierarchy is one face set, so receiver and source are in the same cluster
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, Math.PI);
        scene.getGeometries().setClusterRoot(scene.addPrimitive(GalerkinGeometryNodeKind.FACE_SET, 0, 1));
        scene.buildMeshes();
        ParallelJacobiSolver solver = solverOf(scene, configuration(
            2, 1.0e-3, 1.0e-3, DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES, 1,
            DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_A));

        // Act
        solver.iterate(EPSILON);

        // Assert
        expectNear(0.5 * GalerkinTestScene.parallelSquares(), averageRadiance(scene.getMeshes().get(0)), 1.0e-3);
        solver.destroy();
    }

    @Test
    void aSmallClusterReceivesTheLightOfLargeTriangles() {
        // Arrange: a row of tiny squares under a light: the light, far larger, is split first
        GalerkinTestScene scene = new GalerkinTestScene();
        for ( int i = 0; i < 4; i++ ) {
            scene.addFloor(0.4 + 0.05 * i, 0.45, 0, 0.05, 0.5, 0);
        }
        for ( int i = 0; i < 4; i++ ) {
            scene.addCeiling(i % 2, i / 2, 2, 1, 0, Math.PI);
        }
        scene.groupFaces(4);
        scene.buildMeshes();
        ParallelJacobiSolver solver = solverOf(scene, configuration(
            2, 1.0e-5, 1.0e-4, DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES, 1,
            DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_A));

        // Act
        solver.iterate(EPSILON);

        // Assert: every square gets the light of its middle point
        final Vector3Dd[] first = {new Vector3Dd(0, 0, 2), new Vector3Dd(0, 2, 2), new Vector3Dd(2, 2, 2)};
        final Vector3Dd[] second = {new Vector3Dd(0, 0, 2), new Vector3Dd(2, 2, 2), new Vector3Dd(2, 0, 2)};
        for ( int m = 0; m < 4; m++ ) {
            final Vector3Dd point = new Vector3Dd(0.425 + 0.05 * m, 0.475, 0);
            final double expected = 0.5 * (
                PointFormFactor.toTriangle(point, new Vector3Dd(0, 0, 1), first, new Vector3Dd(0, 0, -1))
                + PointFormFactor.toTriangle(point, new Vector3Dd(0, 0, 1), second, new Vector3Dd(0, 0, -1)));
            expectNear(expected, averageRadiance(scene.getMeshes().get(m)), 0.05 * expected);
        }
        solver.destroy();
    }

    @Test
    void contactLinesSplitTheFloorAlongTheWall() {
        // Arrange: only contact lines, node values by links and by elements
        final DiscontinuityMeshingConfiguration.Shading[] shadings = {
            DiscontinuityMeshingConfiguration.Shading.SHADING_A, DiscontinuityMeshingConfiguration.Shading.SHADING_B};
        for ( int s = 0; s < 2; s++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            shadowScene(scene);
            ParallelJacobiSolver solver = solverOf(scene, configuration(
                2, 2.0e-2, 2.0e-2, DiscontinuityMeshingConfiguration.DiscontinuityMode.CONTACT_DISCONTINUITIES, 1,
                DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS, shadings[s]));

            // Act
            solver.iterate(EPSILON);
            solver.buildLocalPass();

            // Assert: one D0 segment, no source polygons, a lit floor
            final PatchMesh floor = scene.getMeshes().get(0);
            expectEq(1, floor.getDiscontinuities().getNumberOfSegments());
            expectTrue(floor.getDiscontinuities().getSegment(0).getType() == DiscontinuitySegment.Type.D0);
            expectEq(0, solver.getSources().size());
            expectGt(floor.getLocalMesh().radianceAt(floor.getFrame().toPlane(new Vector3Dd(2, 2, 0))).getR(), 0.0);
            expectGt(solver.getRefinementRounds(), 0);
            solver.destroy();
        }
    }
}
