package vsdk.toolkit.render.globalIllumination.galerkin;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinBasisType;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinErrorNorm;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftCullStrategy;

import static vsdk.toolkit.GTestAssertions.expectAnyThrow;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Every way to solve the same scenes must find the same light: the closed room
converges to the geometric series of its reflectance, shaft culling and the
number of threads do not change the solution, and clusters approximate it.
*/
class GalerkinSolverVariantsTest {
    private static final double EPSILON = 1.0e-6;

    /** The options that the tests vary from the defaults: coarse links, so that the solves stay small */
    private static void coarse(GalerkinState state, double linkError, double minimumArea) {
        state.setRelLinkErrorThreshold(linkError);
        state.setRelMinElemArea(minimumArea);
        state.setBasisType(GalerkinBasisType.GALERKIN_CONSTANT);
        state.setClustered(0);
        state.setLazyLinking(0);
        state.setScratchFrameBufferSize(32);
    }

    /** A closed room where every face emits radiance 1 and reflects a half: the solution is 1 / (1 - 1/2) = 2 */
    private static void furnace(GalerkinTestScene scene, GalerkinSolver solver) {
        scene.addRoom(0.5, Math.PI);
        scene.groupFaces(3);
        scene.bind(solver);
        coarse(solver.getState(), 0.01, 0.01);
    }

    /** A room with a light under its ceiling and a small table of four sides and a top */
    private static void tableScene(GalerkinTestScene scene, GalerkinSolver solver) {
        scene.addRoom(0.5, 0);
        scene.addCeiling(0.35, 0.35, 0.95, 0.3, 0, 10.0 * Math.PI);
        scene.addFloor(0.35, 0.35, 0.95, 0.3, 0.5, 0);
        final double lo = 0.3;
        final double side = 0.4;
        final double height = 0.4;
        scene.addFloor(lo, lo, height, side, 0.5, 0);
        scene.addRectangle(new Vector3Dd(lo, lo, 0.1), new Vector3Dd(side, 0, 0), new Vector3Dd(0, 0, 0.3), 0.5, 0);
        scene.addRectangle(new Vector3Dd(lo + side, lo + side, 0.1), new Vector3Dd(-side, 0, 0), new Vector3Dd(0, 0, 0.3), 0.5, 0);
        scene.addRectangle(new Vector3Dd(lo, lo + side, 0.1), new Vector3Dd(0, -side, 0), new Vector3Dd(0, 0, 0.3), 0.5, 0);
        scene.addRectangle(new Vector3Dd(lo + side, lo, 0.1), new Vector3Dd(0, side, 0), new Vector3Dd(0, 0, 0.3), 0.5, 0);
        scene.addCeiling(lo, lo, 0.1, side, 0.5, 0);
        scene.groupFaces(4);
        scene.bind(solver);
        coarse(solver.getState(), 0.02, 0.01);
    }

    /** The closed room of addRoom, with every wall cut into two triangles */
    private static void addTriangleRoom(GalerkinTestScene scene, double reflectance, double emittance) {
        GalerkinTestScene squares = new GalerkinTestScene();
        squares.addRoom(reflectance, emittance);
        for ( int f = 0; f < 6; f++ ) {
            final PlanarFace wall = squares.getFaces().getFace(f);
            scene.addTriangle(wall.getPosition(0), wall.getPosition(1), wall.getPosition(2), reflectance, emittance);
            scene.addTriangle(wall.getPosition(2), wall.getPosition(3), wall.getPosition(0), reflectance, emittance);
        }
    }

    private static void solve(GalerkinSolver solver, int iterations) {
        solver.initialize();
        for ( int i = 0; i < iterations; i++ ) {
            solver.doStep(false, EPSILON);
        }
    }

    /** The largest relative difference between the radiances of the faces of two solves */
    private static double difference(final GalerkinSolver a, final GalerkinSolver b, int numberOfFaces) {
        double largest = 0.0;
        for ( int i = 0; i < numberOfFaces; i++ ) {
            final double x = a.getFaceRadiance(i).getR();
            final double y = b.getFaceRadiance(i).getR();
            largest = Math.max(largest, Math.abs(x - y) / Math.max(1.0e-3, Math.max(x, y)));
        }
        return largest;
    }

    @Test
    void jacobiIterationsAddOneReflectionEach() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        furnace(scene, solver);
        solver.initialize();

        // Act
        double expected = 1.0;
        for ( int i = 0; i < 5; i++ ) {
            solver.doStep(false, EPSILON);
            expected = 1.0 + 0.5 * expected;

            // Assert
            for ( int f = 0; f < 6; f++ ) {
                expectNear(expected, solver.getFaceRadiance(f).getR(), 0.04 * expected);
            }
        }
        expectGt(solver.getCpuSeconds(), 0.0);
        solver.destroy();
    }

    @Test
    void everyBasisAndIterationMethodConvergesInAClosedRoom() {
        // Arrange: coarse links lose a few percent along the edges of the room (see fineLinksSolveTheClosedRoomAccurately)
        final GalerkinIterationMethod[] methods = {
            GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.GAUSS_SEIDEL,
            GalerkinIterationMethod.SOUTH_WELL, GalerkinIterationMethod.GAUSS_SEIDEL};
        final int[] iterations = {8, 6, 60, 6};
        final GalerkinBasisType[] bases = {
            GalerkinBasisType.GALERKIN_CONSTANT, GalerkinBasisType.GALERKIN_LINEAR,
            GalerkinBasisType.GALERKIN_QUADRATIC, GalerkinBasisType.GALERKIN_CUBIC};
        for ( int b = 0; b < 4; b++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            furnace(scene, solver);
            solver.getState().setGalerkinIterationMethod(methods[b]);
            solver.getState().setBasisType(bases[b]);
            solver.getState().setLazyLinking(b % 2);

            // Act
            solve(solver, iterations[b]);

            // Assert
            for ( int f = 0; f < 6; f++ ) {
                expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
                expectNear(2.0, solver.radianceAt(f, 0.4, 0.6).getG(), 0.3);
            }
            solver.destroy();
        }
    }

    @Test
    void fineLinksSolveTheClosedRoomAccurately() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        furnace(scene, solver);
        coarse(solver.getState(), 0.003, 0.003);

        // Act: after 3 reflections the solution is 1 + 1/2 + 1/4 + 1/8
        solve(solver, 3);

        // Assert
        for ( int f = 0; f < 6; f++ ) {
            expectNear(1.875, solver.getFaceRadiance(f).getR(), 0.01);
        }
        solver.destroy();
    }

    @Test
    void aRoomOfTrianglesConvergesLikeOneOfSquares() {
        // Arrange: every wall cut along a diagonal; clusters with one basis function and with three
        for ( int basis = 0; basis < 2; basis++ ) {
            for ( int clustered = 0; clustered < 2; clustered++ ) {
                GalerkinTestScene scene = new GalerkinTestScene();
                GalerkinSolver solver = new GalerkinSolver();
                addTriangleRoom(scene, 0.5, Math.PI);
                scene.groupFaces(4);
                scene.bind(solver);
                coarse(solver.getState(), 0.02, 0.02);
                solver.getState().setBasisType(basis == 0
                    ? GalerkinBasisType.GALERKIN_CONSTANT : GalerkinBasisType.GALERKIN_LINEAR);
                solver.getState().setClustered(clustered);
                solver.getState().setGalerkinIterationMethod(GalerkinIterationMethod.GAUSS_SEIDEL);

                // Act
                solve(solver, 6);

                // Assert
                for ( int f = 0; f < 12; f++ ) {
                    expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
                    expectNear(2.0, solver.radianceAt(f, 0.3, 0.3).getB(), 0.3);
                }
                solver.destroy();
            }
        }
    }

    @Test
    void aSolverWithoutHierarchyKeepsTheInitialLinks() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        furnace(scene, solver);
        solver.getState().setHierarchical(false);

        // Act
        solve(solver, 8);

        // Assert: one link per pair of walls
        for ( int f = 0; f < 6; f++ ) {
            expectTrue(solver.getTopLevelElement(f).getRegularSubElements() == null);
            expectEq(5, solver.getTopLevelElement(f).getNumberOfInteractions());
            expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
        }
        solver.destroy();
    }

    @Test
    void exactVisibilityOfAnEmptyRoomChangesNothing() {
        // Arrange: nothing blocks a link in the closed room
        GalerkinTestScene plainScene = new GalerkinTestScene();
        GalerkinTestScene exactScene = new GalerkinTestScene();
        GalerkinSolver plain = new GalerkinSolver();
        GalerkinSolver exact = new GalerkinSolver();
        furnace(plainScene, plain);
        furnace(exactScene, exact);
        exact.getState().setExactVisibility(1);

        // Act
        solve(plain, 3);
        solve(exact, 3);

        // Assert
        for ( int f = 0; f < 6; f++ ) {
            expectNear(plain.getFaceRadiance(f).getR(), exact.getFaceRadiance(f).getR(), 1.0e-9);
        }
        plain.destroy();
        exact.destroy();
    }

    @Test
    void clustersConvergeInAClosedRoom() {
        // Arrange
        final GalerkinIterationMethod[] methods = {
            GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.GAUSS_SEIDEL, GalerkinIterationMethod.SOUTH_WELL};
        final int[] iterations = {8, 6, 60};
        for ( int m = 0; m < 3; m++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            furnace(scene, solver);
            solver.getState().setClustered(1);
            solver.getState().setGalerkinIterationMethod(methods[m]);

            // Act
            solve(solver, iterations[m]);

            // Assert
            expectTrue(solver.getTopCluster() != null);
            for ( int f = 0; f < 6; f++ ) {
                expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
            }
            solver.destroy();
        }
    }

    @Test
    void theOtherInitialRadiancesConvergeToTheSameSolution() {
        // Arrange: the gathering solves start without radiance, and the error norm is the one of radiance
        final GalerkinIterationMethod[] methods = {
            GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.GAUSS_SEIDEL};
        for ( int m = 0; m < 2; m++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            furnace(scene, solver);
            solver.getState().setGalerkinIterationMethod(methods[m]);
            solver.getState().setUseConstantRadiance(1);
            coarse(solver.getState(), 0.1, 0.05);
            solver.getState().setErrorNorm(GalerkinErrorNorm.RADIANCE_ERROR);

            // Act
            solve(solver, 8);

            // Assert
            for ( int f = 0; f < 6; f++ ) {
                expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
            }
            solver.destroy();
        }
    }

    @Test
    void theAmbientRadianceIsAddedReflectedToWhatIsShown() {
        // Arrange: a trapezoid and a triangle, before any iteration: they have their emitted radiance
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        final Vector3Dd[] trapezoid = {new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(3, 1, 0), new Vector3Dd(1, 1, 0)};
        scene.add(new PlanarFace(4, trapezoid), 0.25, 3.0 * Math.PI);
        scene.addTriangle(new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, 1), new Vector3Dd(0, 1, 1), 0.5, 2.0 * Math.PI);
        scene.groupFaces(2);
        scene.bind(solver);
        solver.initialize();
        for ( int ambient = 0; ambient < 2; ambient++ ) {
            solver.getState().setUseAmbientRadiance(ambient);
            solver.getState().setAmbientRadiance(new ColorRgb(4, 8, 12));

            // Act
            ColorRgb[] quadRadiances = new ColorRgb[4];
            ColorRgb[] triangleRadiances = new ColorRgb[4];
            final int quadVertices = solver.getTopLevelElement(0).vertexRadiances(quadRadiances);
            final int triangleVertices = solver.getTopLevelElement(1).vertexRadiances(triangleRadiances);

            // Assert: radiance + reflectance * ambient
            expectEq(4, quadVertices);
            expectEq(3, triangleVertices);
            for ( int i = 0; i < 4; i++ ) {
                expectNear(3.0 + ambient * 1.0, quadRadiances[i].getR(), 1.0e-12);
                expectNear(3.0 + ambient * 2.0, quadRadiances[i].getG(), 1.0e-12);
                expectNear(3.0 + ambient * 3.0, quadRadiances[i].getB(), 1.0e-12);
            }
            for ( int i = 0; i < 3; i++ ) {
                expectNear(2.0 + ambient * 4.0, triangleRadiances[i].getG(), 1.0e-12);
            }
            expectNear(3.0 + ambient * 3.0, solver.radianceAt(0, 0.3, 0.9).getB(), 1.0e-12);
            expectNear(2.0 + ambient * 6.0, solver.radianceAt(1, 0.3, 0.2).getB(), 1.0e-12);
            expectNear(3.0 + ambient * 1.0, solver.getDisplayRadiance(0).getR(), 1.0e-12);
            expectNear(3.0, solver.getFaceRadiance(0).getR(), 1.0e-12);
        }
        solver.destroy();
    }

    @Test
    void theImportanceIsTransportedAsTheRadiance() {
        // Arrange: every face is seen directly with potential 1: in the closed room, the total potential is 2
        final GalerkinIterationMethod[] methods = {
            GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.GAUSS_SEIDEL,
            GalerkinIterationMethod.GAUSS_SEIDEL, GalerkinIterationMethod.SOUTH_WELL,
            GalerkinIterationMethod.SOUTH_WELL};
        for ( int m = 0; m < 5; m++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            GalerkinDirectPotentials potentials = new GalerkinDirectPotentials();
            furnace(scene, solver);
            potentials.setNumberOfFaces(6);
            solver.setDirectPotentials(potentials);
            solver.getState().setImportanceDriven(1);
            solver.getState().setGalerkinIterationMethod(methods[m]);
            coarse(solver.getState(), m == 4 ? 0.02 : 0.05, 0.05);
            solver.getState().setClustered(m < 2 || m == 4 ? 1 : 0);
            solver.getState().setErrorNorm(m % 3 == 1 ? GalerkinErrorNorm.RADIANCE_ERROR : GalerkinErrorNorm.POWER_ERROR);
            solver.initialize();

            // Act: the potentials are known at the first step, as after a move of the camera
            for ( int f = 0; f < 6; f++ ) {
                potentials.set(f, 1.0);
            }
            potentials.setMaximums(1.0, 1.0);
            solver.doStep(true, EPSILON);
            for ( int i = 0; i < (m >= 3 ? 100 : 8); i++ ) {
                solver.doStep(false, EPSILON);
            }

            // Assert
            expectEq(6, potentials.getNumberOfFaces());
            for ( int f = 0; f < 6; f++ ) {
                expectNear(2.0, solver.getFaceRadiance(f).getR(), 0.1);
                expectNear(2.0, solver.getTopLevelElement(f).getPotential(), 0.1);
            }
            solver.destroy();
        }
    }

    @Test
    void shaftCullingDoesNotChangeTheSolution() {
        // Arrange: a shaft only drops the occluders that cannot block a link
        final GalerkinShaftCullMode[] modes = {
            GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING, GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT};
        final ShaftCullStrategy[] strategies = {ShaftCullStrategy.OVERLAP_OPEN, ShaftCullStrategy.ALWAYS_OPEN};
        for ( int clustered = 0; clustered < 2; clustered++ ) {
            GalerkinTestScene plainScene = new GalerkinTestScene();
            GalerkinSolver plain = new GalerkinSolver();
            tableScene(plainScene, plain);
            plain.getState().setClustered(clustered);
            solve(plain, 3);
            for ( int m = 0; m < 2; m++ ) {
                for ( int s = 0; s < 2; s++ ) {
                    GalerkinTestScene scene = new GalerkinTestScene();
                    GalerkinSolver solver = new GalerkinSolver();
                    tableScene(scene, solver);
                    solver.getState().setClustered(clustered);
                    solver.getState().setShaftCullMode(modes[m]);
                    solver.getState().setShaftCullStrategy(strategies[s]);

                    // Act
                    solve(solver, 3);

                    // Assert
                    expectLt(difference(plain, solver, 14), 1.0e-9);
                    solver.destroy();
                }
            }
            plain.destroy();
        }
    }

    @Test
    void theParallelIterationsGiveTheBitsOfTheSerialOnes() {
        // Arrange
        final GalerkinClusteringStrategy[] strategies = {
            GalerkinClusteringStrategy.ISOTROPIC, GalerkinClusteringStrategy.Z_VISIBILITY, GalerkinClusteringStrategy.ORIENTED};
        for ( int s = 0; s < 3; s++ ) {
            GalerkinTestScene serialScene = new GalerkinTestScene();
            GalerkinTestScene parallelScene = new GalerkinTestScene();
            GalerkinSolver serial = new GalerkinSolver();
            GalerkinSolver parallel = new GalerkinSolver();
            tableScene(serialScene, serial);
            tableScene(parallelScene, parallel);
            serial.getState().setClustered(1);
            parallel.getState().setClustered(1);
            serial.getState().setClusteringStrategy(strategies[s]);
            parallel.getState().setClusteringStrategy(strategies[s]);
            parallel.getState().setGalerkinIterationMethod(GalerkinIterationMethod.PARALLEL_JACOBI);
            parallel.getState().setNumberOfThreads(4);

            // Act
            solve(serial, 3);
            solve(parallel, 3);

            // Assert
            for ( int f = 0; f < 14; f++ ) {
                expectTrue(serial.getFaceRadiance(f).getR() == parallel.getFaceRadiance(f).getR());
            }
            serial.destroy();
            parallel.destroy();
        }
    }

    @Test
    void clustersApproximateTheSolutionWithoutThem() {
        // Arrange
        GalerkinTestScene plainScene = new GalerkinTestScene();
        GalerkinSolver plain = new GalerkinSolver();
        tableScene(plainScene, plain);
        solve(plain, 4);
        final GalerkinClusteringStrategy[] strategies = {
            GalerkinClusteringStrategy.ISOTROPIC, GalerkinClusteringStrategy.Z_VISIBILITY};
        for ( int s = 0; s < 2; s++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            tableScene(scene, solver);
            solver.getState().setClustered(1);
            solver.getState().setClusteringStrategy(strategies[s]);

            // Act
            solve(solver, 4);

            // Assert: the power that leaves the walls of the room (unit squares); a
            // cluster spreads light evenly over its faces, so single faces of the table differ
            double expected = 0.0;
            double power = 0.0;
            for ( int f = 0; f < 6; f++ ) {
                expected += plain.getFaceRadiance(f).getR();
                power += solver.getFaceRadiance(f).getR();
            }
            expectNear(expected, power, 0.25 * expected);
            solver.terminate();
            expectTrue(solver.getTopCluster() == null);
            solver.destroy();
        }
        plain.destroy();
    }

    @Test
    void aClusterWithHiddenSamplesKeepsTheLightOfItsFaces() {
        final GalerkinIterationMethod[] methods = {
            GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.PARALLEL_JACOBI};
        for ( GalerkinIterationMethod method : methods ) {
            // Arrange: two walls hide from the light the corners and the center of the
            // box of three floors, but not the floor between the walls
            GalerkinSolver[] solvers = {new GalerkinSolver(), new GalerkinSolver()};
            for ( int i = 0; i < 2; i++ ) {
                GalerkinTestScene scene = new GalerkinTestScene();
                scene.addCeiling(0, 0, 2, 0.5, 0, 10.0 * Math.PI);
                scene.addFloor(0, 0, 2, 0.5, 0.5, 0);
                scene.addFloor(0, 0, 2.1, 0.5, 0.5, 0);
                scene.addFloor(-5, 0, 0, 1, 0.5, 0);
                scene.addFloor(0, 0, 0, 1, 0.5, 0);
                scene.addFloor(8, 0, 0, 1, 0.5, 0);
                scene.addRectangle(
                    new Vector3Dd(-1, -1, 0), new Vector3Dd(0, 3, 0), new Vector3Dd(0, 0, 1.9), 0.5, 0);
                scene.addRectangle(
                    new Vector3Dd(1.5, -1, 0), new Vector3Dd(0, 0, 1.9), new Vector3Dd(0, 3, 0), 0.5, 0);
                scene.groupFaces(3);
                scene.bind(solvers[i]);
                coarse(solvers[i].getState(), 0.001, 0.01);
                solvers[i].getState().setGalerkinIterationMethod(method);
            }
            solvers[1].getState().setClustered(1);

            // Act
            solve(solvers[0], 4);
            solve(solvers[1], 4);

            // Assert
            final double expected = solvers[0].getFaceRadiance(4).getR();
            expectGt(expected, 0.0);
            expectNear(expected, solvers[1].getFaceRadiance(4).getR(), 0.1 * expected);
            solvers[0].destroy();
            solvers[1].destroy();
        }
    }

    @Test
    void manyParallelTransportsGiveTheBitsOfTheSerialOnes() {
        // Arrange: over 4096 links, which the parallel solver shares out by the element they write
        GalerkinTestScene serialScene = new GalerkinTestScene();
        GalerkinTestScene parallelScene = new GalerkinTestScene();
        GalerkinSolver serial = new GalerkinSolver();
        GalerkinSolver parallel = new GalerkinSolver();
        furnace(serialScene, serial);
        furnace(parallelScene, parallel);
        coarse(serial.getState(), 0.001, 0.004);
        coarse(parallel.getState(), 0.001, 0.004);
        serial.getState().setClustered(1); // One light transport over all the links
        parallel.getState().setClustered(1);
        parallel.getState().setGalerkinIterationMethod(GalerkinIterationMethod.PARALLEL_JACOBI);
        parallel.getState().setNumberOfThreads(4);
        final int before = Interaction.getNumberOfInteractions();

        // Act
        solve(serial, 1);
        final int links = Interaction.getNumberOfInteractions() - before;
        solve(parallel, 1);

        // Assert
        expectGt(links, 4096);
        expectEq(2 * links, Interaction.getNumberOfInteractions() - before);
        for ( int f = 0; f < 6; f++ ) {
            expectTrue(serial.getFaceRadiance(f).getR() == parallel.getFaceRadiance(f).getR());
        }
        serial.destroy();
        parallel.destroy();
    }

    @Test
    void crossingFacesGiveAFiniteSolutionWithAnyThreads() {
        // Arrange: two squares that cross at their centres
        GalerkinSolver[] solvers = {new GalerkinSolver(), new GalerkinSolver()};
        GalerkinTestScene[] scenes = {new GalerkinTestScene(), new GalerkinTestScene()};
        for ( int i = 0; i < 2; i++ ) {
            scenes[i].addRoom(0.5, Math.PI);
            scenes[i].addFloor(0.3, 0.3, 0.5, 0.4, 0.5, Math.PI);
            scenes[i].addRectangle(new Vector3Dd(0.5, 0.3, 0.3), new Vector3Dd(0, 0.4, 0), new Vector3Dd(0, 0, 0.4), 0.5, Math.PI);
            scenes[i].groupFaces(4);
            scenes[i].bind(solvers[i]);
            coarse(solvers[i].getState(), 0.02, 0.02);
        }
        solvers[1].getState().setGalerkinIterationMethod(GalerkinIterationMethod.PARALLEL_JACOBI);
        solvers[1].getState().setNumberOfThreads(3);

        // Act
        for ( int i = 0; i < 2; i++ ) {
            solve(solvers[i], 3);
        }

        // Assert: between the emitted radiance and the one of the closed room
        for ( int f = 0; f < 8; f++ ) {
            expectGt(solvers[0].getFaceRadiance(f).getR(), 1.0);
            expectLt(solvers[0].getFaceRadiance(f).getR(), 2.1);
            expectTrue(solvers[0].getFaceRadiance(f).getR() == solvers[1].getFaceRadiance(f).getR());
        }
        solvers[0].destroy();
        solvers[1].destroy();
    }

    @Test
    void multiResolutionVisibilityApproximatesTheRays() {
        // Arrange
        GalerkinTestScene plainScene = new GalerkinTestScene();
        GalerkinSolver plain = new GalerkinSolver();
        tableScene(plainScene, plain);
        plain.getState().setClustered(1);
        solve(plain, 4);
        for ( int exact = 0; exact < 2; exact++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            tableScene(scene, solver);
            solver.getState().setClustered(1);
            solver.getState().setMultiResolutionVisibility(1);
            solver.getState().setExactVisibility(exact);

            // Act
            solve(solver, 4);

            // Assert
            expectLt(difference(plain, solver, 14), 0.5);
            solver.destroy();
        }
        plain.destroy();
    }

    @Test
    void aSolverCanBeEndedAndStartedAgain() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        GalerkinSolver solver = new GalerkinSolver();
        furnace(scene, solver);
        solve(solver, 2);
        final double first = solver.getFaceRadiance(0).getR();
        expectTrue(solver.isRadianceChanged());
        solver.acknowledgeRadianceChange();
        expectFalse(solver.isRadianceChanged());

        // Act: with new top-level elements, which keep the solution otherwise
        solver.terminate();
        expectTrue(first == solver.getFaceRadiance(0).getR());
        for ( int f = 0; f < 6; f++ ) {
            solver.destroyTopLevelElement(f);
            expectTrue(solver.getTopLevelElement(f) == null);
            solver.createTopLevelElement(f);
        }
        scene.bind(solver);
        solver.setDirectPotentials(null);
        solve(solver, 2);

        // Assert
        expectTrue(first == solver.getFaceRadiance(0).getR());
        expectTrue(solver.getTopLevelElement(-1) == null);
        expectTrue(solver.getTopLevelElement(6) == null);
        expectTrue(solver.getFaces() == scene.getFaces());
        solver.destroy();
    }

    @Test
    void aSolverWithoutSceneCannotStart() {
        // Arrange
        GalerkinSolver empty = new GalerkinSolver();
        GalerkinSolver blind = new GalerkinSolver();
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        blind.setFaces(scene.getFaces());

        // Act / Assert
        expectAnyThrow(() -> empty.initialize());
        expectAnyThrow(() -> blind.initialize());
    }
}
