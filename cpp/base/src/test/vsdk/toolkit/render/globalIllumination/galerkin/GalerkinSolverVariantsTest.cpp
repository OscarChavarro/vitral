#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinClusteringStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinErrorNorm.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinShaftCullMode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftCullStrategy.h"

/**
Every way to solve the same scenes must find the same light: the closed room
converges to the geometric series of its reflectance, shaft culling and the
number of threads do not change the solution, and clusters approximate it.
*/
namespace {

const double EPSILON = 1.0e-6;

/** The options that the tests vary from the defaults: coarse links, so that the solves stay small */
void
coarse(GalerkinState *state, double linkError, double minimumArea) {
    state->setRelLinkErrorThreshold(linkError);
    state->setRelMinElemArea(minimumArea);
    state->setBasisType(GalerkinBasisType::GALERKIN_CONSTANT);
    state->setClustered(0);
    state->setLazyLinking(0);
    state->setScratchFrameBufferSize(32);
}

/** A closed room where every face emits radiance 1 and reflects a half: the solution is 1 / (1 - 1/2) = 2 */
void
furnace(GalerkinTestScene *scene, GalerkinSolver *solver) {
    scene->addRoom(0.5, M_PI);
    scene->groupFaces(3);
    scene->bind(solver);
    coarse(solver->getState(), 0.01, 0.01);
}

/** A room with a light under its ceiling and a small table of four sides and a top */
void
tableScene(GalerkinTestScene *scene, GalerkinSolver *solver) {
    scene->addRoom(0.5, 0);
    scene->addCeiling(0.35, 0.35, 0.95, 0.3, 0, 10.0 * M_PI);
    scene->addFloor(0.35, 0.35, 0.95, 0.3, 0.5, 0);
    const double lo = 0.3;
    const double side = 0.4;
    const double height = 0.4;
    scene->addFloor(lo, lo, height, side, 0.5, 0);
    scene->addRectangle(Vector3Dd(lo, lo, 0.1), Vector3Dd(side, 0, 0), Vector3Dd(0, 0, 0.3), 0.5, 0);
    scene->addRectangle(Vector3Dd(lo + side, lo + side, 0.1), Vector3Dd(-side, 0, 0), Vector3Dd(0, 0, 0.3), 0.5, 0);
    scene->addRectangle(Vector3Dd(lo, lo + side, 0.1), Vector3Dd(0, -side, 0), Vector3Dd(0, 0, 0.3), 0.5, 0);
    scene->addRectangle(Vector3Dd(lo + side, lo, 0.1), Vector3Dd(0, side, 0), Vector3Dd(0, 0, 0.3), 0.5, 0);
    scene->addCeiling(lo, lo, 0.1, side, 0.5, 0);
    scene->groupFaces(4);
    scene->bind(solver);
    coarse(solver->getState(), 0.02, 0.01);
}

/** The closed room of addRoom, with every wall cut into two triangles */
void
addTriangleRoom(GalerkinTestScene *scene, double reflectance, double emittance) {
    GalerkinTestScene squares;
    squares.addRoom(reflectance, emittance);
    for ( int f = 0; f < 6; f++ ) {
        const PlanarFace &wall = squares.getFaces().getFace(f);
        scene->addTriangle(wall.getPosition(0), wall.getPosition(1), wall.getPosition(2), reflectance, emittance);
        scene->addTriangle(wall.getPosition(2), wall.getPosition(3), wall.getPosition(0), reflectance, emittance);
    }
}

void
solve(GalerkinSolver *solver, int iterations) {
    solver->initialize();
    for ( int i = 0; i < iterations; i++ ) {
        solver->doStep(false, EPSILON);
    }
}

/** The largest relative difference between the radiances of the faces of two solves */
double
difference(const GalerkinSolver &a, const GalerkinSolver &b, int numberOfFaces) {
    double largest = 0.0;
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const double x = a.getFaceRadiance(i).getR();
        const double y = b.getFaceRadiance(i).getR();
        largest = std::max(largest, std::abs(x - y) / std::max(1.0e-3, std::max(x, y)));
    }
    return largest;
}

} // namespace

TEST(GalerkinSolverVariantsTest, jacobiIterationsAddOneReflectionEach) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    furnace(&scene, &solver);
    solver.initialize();

    // Act
    double expected = 1.0;
    for ( int i = 0; i < 5; i++ ) {
        solver.doStep(false, EPSILON);
        expected = 1.0 + 0.5 * expected;

        // Assert
        for ( int f = 0; f < 6; f++ ) {
            EXPECT_NEAR(expected, solver.getFaceRadiance(f).getR(), 0.04 * expected);
        }
    }
    EXPECT_GT(solver.getCpuSeconds(), 0.0);
}

TEST(GalerkinSolverVariantsTest, everyBasisAndIterationMethodConvergesInAClosedRoom) {
    // Arrange: coarse links lose a few percent along the edges of the room (see fineLinksSolveTheClosedRoomAccurately)
    const GalerkinIterationMethod methods[4] = {
        GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::GAUSS_SEIDEL,
        GalerkinIterationMethod::SOUTH_WELL, GalerkinIterationMethod::GAUSS_SEIDEL};
    const int iterations[4] = {8, 6, 60, 6};
    const GalerkinBasisType bases[4] = {
        GalerkinBasisType::GALERKIN_CONSTANT, GalerkinBasisType::GALERKIN_LINEAR,
        GalerkinBasisType::GALERKIN_QUADRATIC, GalerkinBasisType::GALERKIN_CUBIC};
    for ( int b = 0; b < 4; b++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        furnace(&scene, &solver);
        solver.getState()->setGalerkinIterationMethod(methods[b]);
        solver.getState()->setBasisType(bases[b]);
        solver.getState()->setLazyLinking(b % 2);

        // Act
        solve(&solver, iterations[b]);

        // Assert
        for ( int f = 0; f < 6; f++ ) {
            EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
            EXPECT_NEAR(2.0, solver.radianceAt(f, 0.4, 0.6).getG(), 0.3);
        }
    }
}

TEST(GalerkinSolverVariantsTest, fineLinksSolveTheClosedRoomAccurately) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    furnace(&scene, &solver);
    coarse(solver.getState(), 0.003, 0.003);

    // Act: after 3 reflections the solution is 1 + 1/2 + 1/4 + 1/8
    solve(&solver, 3);

    // Assert
    for ( int f = 0; f < 6; f++ ) {
        EXPECT_NEAR(1.875, solver.getFaceRadiance(f).getR(), 0.01);
    }
}

TEST(GalerkinSolverVariantsTest, aRoomOfTrianglesConvergesLikeOneOfSquares) {
    // Arrange: every wall cut along a diagonal; clusters with one basis function and with three
    for ( int basis = 0; basis < 2; basis++ ) {
        for ( int clustered = 0; clustered < 2; clustered++ ) {
            GalerkinTestScene scene;
            GalerkinSolver solver;
            addTriangleRoom(&scene, 0.5, M_PI);
            scene.groupFaces(4);
            scene.bind(&solver);
            coarse(solver.getState(), 0.02, 0.02);
            solver.getState()->setBasisType(basis == 0
                ? GalerkinBasisType::GALERKIN_CONSTANT : GalerkinBasisType::GALERKIN_LINEAR);
            solver.getState()->setClustered(clustered);
            solver.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::GAUSS_SEIDEL);

            // Act
            solve(&solver, 6);

            // Assert
            for ( int f = 0; f < 12; f++ ) {
                EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
                EXPECT_NEAR(2.0, solver.radianceAt(f, 0.3, 0.3).getB(), 0.3);
            }
        }
    }
}

TEST(GalerkinSolverVariantsTest, aSolverWithoutHierarchyKeepsTheInitialLinks) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    furnace(&scene, &solver);
    solver.getState()->setHierarchical(0);

    // Act
    solve(&solver, 8);

    // Assert: one link per pair of walls
    for ( int f = 0; f < 6; f++ ) {
        EXPECT_TRUE(solver.getTopLevelElement(f)->getRegularSubElements() == nullptr);
        EXPECT_EQ(5, solver.getTopLevelElement(f)->getNumberOfInteractions());
        EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
    }
}

TEST(GalerkinSolverVariantsTest, exactVisibilityOfAnEmptyRoomChangesNothing) {
    // Arrange: nothing blocks a link in the closed room
    GalerkinTestScene plainScene;
    GalerkinTestScene exactScene;
    GalerkinSolver plain;
    GalerkinSolver exact;
    furnace(&plainScene, &plain);
    furnace(&exactScene, &exact);
    exact.getState()->setExactVisibility(1);

    // Act
    solve(&plain, 3);
    solve(&exact, 3);

    // Assert
    for ( int f = 0; f < 6; f++ ) {
        EXPECT_NEAR(plain.getFaceRadiance(f).getR(), exact.getFaceRadiance(f).getR(), 1.0e-9);
    }
}

TEST(GalerkinSolverVariantsTest, clustersConvergeInAClosedRoom) {
    // Arrange
    const GalerkinIterationMethod methods[3] = {
        GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::GAUSS_SEIDEL, GalerkinIterationMethod::SOUTH_WELL};
    const int iterations[3] = {8, 6, 60};
    for ( int m = 0; m < 3; m++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        furnace(&scene, &solver);
        solver.getState()->setClustered(1);
        solver.getState()->setGalerkinIterationMethod(methods[m]);

        // Act
        solve(&solver, iterations[m]);

        // Assert
        EXPECT_TRUE(solver.getTopCluster() != nullptr);
        for ( int f = 0; f < 6; f++ ) {
            EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
        }
    }
}

TEST(GalerkinSolverVariantsTest, theOtherInitialRadiancesConvergeToTheSameSolution) {
    // Arrange: the gathering solves start without radiance, and the error norm is the one of radiance
    const GalerkinIterationMethod methods[2] = {
        GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::GAUSS_SEIDEL};
    for ( int m = 0; m < 2; m++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        furnace(&scene, &solver);
        solver.getState()->setGalerkinIterationMethod(methods[m]);
        solver.getState()->setUseConstantRadiance(1);
        coarse(solver.getState(), 0.1, 0.05);
        solver.getState()->setErrorNorm(GalerkinErrorNorm::RADIANCE_ERROR);

        // Act
        solve(&solver, 8);

        // Assert
        for ( int f = 0; f < 6; f++ ) {
            EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
        }
    }
}

TEST(GalerkinSolverVariantsTest, theAmbientRadianceIsAddedReflectedToWhatIsShown) {
    // Arrange: a trapezoid and a triangle, before any iteration: they have their emitted radiance
    GalerkinTestScene scene;
    GalerkinSolver solver;
    const Vector3Dd trapezoid[4] = {Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(3, 1, 0), Vector3Dd(1, 1, 0)};
    scene.add(PlanarFace(4, trapezoid), 0.25, 3.0 * M_PI);
    scene.addTriangle(Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 1), Vector3Dd(0, 1, 1), 0.5, 2.0 * M_PI);
    scene.groupFaces(2);
    scene.bind(&solver);
    solver.initialize();
    for ( int ambient = 0; ambient < 2; ambient++ ) {
        solver.getState()->setUseAmbientRadiance(ambient);
        solver.getState()->setAmbientRadiance(ColorRgb(4, 8, 12));

        // Act
        ColorRgb quadRadiances[4];
        ColorRgb triangleRadiances[4];
        const int quadVertices = solver.getTopLevelElement(0)->vertexRadiances(quadRadiances);
        const int triangleVertices = solver.getTopLevelElement(1)->vertexRadiances(triangleRadiances);

        // Assert: radiance + reflectance * ambient
        ASSERT_EQ(4, quadVertices);
        ASSERT_EQ(3, triangleVertices);
        for ( int i = 0; i < 4; i++ ) {
            EXPECT_NEAR(3.0 + ambient * 1.0, quadRadiances[i].getR(), 1.0e-12);
            EXPECT_NEAR(3.0 + ambient * 2.0, quadRadiances[i].getG(), 1.0e-12);
            EXPECT_NEAR(3.0 + ambient * 3.0, quadRadiances[i].getB(), 1.0e-12);
        }
        for ( int i = 0; i < 3; i++ ) {
            EXPECT_NEAR(2.0 + ambient * 4.0, triangleRadiances[i].getG(), 1.0e-12);
        }
        EXPECT_NEAR(3.0 + ambient * 3.0, solver.radianceAt(0, 0.3, 0.9).getB(), 1.0e-12);
        EXPECT_NEAR(2.0 + ambient * 6.0, solver.radianceAt(1, 0.3, 0.2).getB(), 1.0e-12);
        EXPECT_NEAR(3.0 + ambient * 1.0, solver.getDisplayRadiance(0).getR(), 1.0e-12);
        EXPECT_NEAR(3.0, solver.getFaceRadiance(0).getR(), 1.0e-12);
    }
}

TEST(GalerkinSolverVariantsTest, theImportanceIsTransportedAsTheRadiance) {
    // Arrange: every face is seen directly with potential 1: in the closed room, the total potential is 2
    const GalerkinIterationMethod methods[5] = {
        GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::GAUSS_SEIDEL,
        GalerkinIterationMethod::GAUSS_SEIDEL, GalerkinIterationMethod::SOUTH_WELL,
        GalerkinIterationMethod::SOUTH_WELL};
    for ( int m = 0; m < 5; m++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        GalerkinDirectPotentials potentials;
        furnace(&scene, &solver);
        potentials.setNumberOfFaces(6);
        solver.setDirectPotentials(&potentials);
        solver.getState()->setImportanceDriven(1);
        solver.getState()->setGalerkinIterationMethod(methods[m]);
        coarse(solver.getState(), m == 4 ? 0.02 : 0.05, 0.05);
        solver.getState()->setClustered(m < 2 || m == 4 ? 1 : 0);
        solver.getState()->setErrorNorm(m % 3 == 1 ? GalerkinErrorNorm::RADIANCE_ERROR : GalerkinErrorNorm::POWER_ERROR);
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
        EXPECT_EQ(6, potentials.getNumberOfFaces());
        for ( int f = 0; f < 6; f++ ) {
            EXPECT_NEAR(2.0, solver.getFaceRadiance(f).getR(), 0.1);
            EXPECT_NEAR(2.0, solver.getTopLevelElement(f)->getPotential(), 0.1);
        }
    }
}

TEST(GalerkinSolverVariantsTest, shaftCullingDoesNotChangeTheSolution) {
    // Arrange: a shaft only drops the occluders that cannot block a link
    const GalerkinShaftCullMode modes[2] = {
        GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING, GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT};
    const ShaftCullStrategy strategies[2] = {ShaftCullStrategy::OVERLAP_OPEN, ShaftCullStrategy::ALWAYS_OPEN};
    for ( int clustered = 0; clustered < 2; clustered++ ) {
        GalerkinTestScene plainScene;
        GalerkinSolver plain;
        tableScene(&plainScene, &plain);
        plain.getState()->setClustered(clustered);
        solve(&plain, 3);
        for ( int m = 0; m < 2; m++ ) {
            for ( int s = 0; s < 2; s++ ) {
                GalerkinTestScene scene;
                GalerkinSolver solver;
                tableScene(&scene, &solver);
                solver.getState()->setClustered(clustered);
                solver.getState()->setShaftCullMode(modes[m]);
                solver.getState()->setShaftCullStrategy(strategies[s]);

                // Act
                solve(&solver, 3);

                // Assert
                EXPECT_LT(difference(plain, solver, 14), 1.0e-9);
            }
        }
    }
}

TEST(GalerkinSolverVariantsTest, theParallelIterationsGiveTheBitsOfTheSerialOnes) {
    // Arrange
    const GalerkinClusteringStrategy strategies[3] = {
        GalerkinClusteringStrategy::ISOTROPIC, GalerkinClusteringStrategy::Z_VISIBILITY, GalerkinClusteringStrategy::ORIENTED};
    for ( int s = 0; s < 3; s++ ) {
        GalerkinTestScene serialScene;
        GalerkinTestScene parallelScene;
        GalerkinSolver serial;
        GalerkinSolver parallel;
        tableScene(&serialScene, &serial);
        tableScene(&parallelScene, &parallel);
        serial.getState()->setClustered(1);
        parallel.getState()->setClustered(1);
        serial.getState()->setClusteringStrategy(strategies[s]);
        parallel.getState()->setClusteringStrategy(strategies[s]);
        parallel.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
        parallel.getState()->setNumberOfThreads(4);

        // Act
        solve(&serial, 3);
        solve(&parallel, 3);

        // Assert
        for ( int f = 0; f < 14; f++ ) {
            EXPECT_TRUE(serial.getFaceRadiance(f).getR() == parallel.getFaceRadiance(f).getR());
        }
    }
}

TEST(GalerkinSolverVariantsTest, clustersApproximateTheSolutionWithoutThem) {
    // Arrange
    GalerkinTestScene plainScene;
    GalerkinSolver plain;
    tableScene(&plainScene, &plain);
    solve(&plain, 4);
    const GalerkinClusteringStrategy strategies[2] = {
        GalerkinClusteringStrategy::ISOTROPIC, GalerkinClusteringStrategy::Z_VISIBILITY};
    for ( int s = 0; s < 2; s++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        tableScene(&scene, &solver);
        solver.getState()->setClustered(1);
        solver.getState()->setClusteringStrategy(strategies[s]);

        // Act
        solve(&solver, 4);

        // Assert: the power that leaves the walls of the room (unit squares); a
        // cluster spreads light evenly over its faces, so single faces of the table differ
        double expected = 0.0;
        double power = 0.0;
        for ( int f = 0; f < 6; f++ ) {
            expected += plain.getFaceRadiance(f).getR();
            power += solver.getFaceRadiance(f).getR();
        }
        EXPECT_NEAR(expected, power, 0.25 * expected);
        solver.terminate();
        EXPECT_TRUE(solver.getTopCluster() == nullptr);
    }
}

TEST(GalerkinSolverVariantsTest, aClusterWithHiddenSamplesKeepsTheLightOfItsFaces) {
    const GalerkinIterationMethod methods[] = {GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::PARALLEL_JACOBI};
    for ( GalerkinIterationMethod method : methods ) {
        // Arrange: two walls hide from the light the corners and the center of the
        // box of three floors, but not the floor between the walls
        GalerkinSolver solvers[2];
        GalerkinTestScene scenes[2];
        for ( int i = 0; i < 2; i++ ) {
            scenes[i].addCeiling(0, 0, 2, 0.5, 0, 10.0 * M_PI);
            scenes[i].addFloor(0, 0, 2, 0.5, 0.5, 0);
            scenes[i].addFloor(0, 0, 2.1, 0.5, 0.5, 0);
            scenes[i].addFloor(-5, 0, 0, 1, 0.5, 0);
            scenes[i].addFloor(0, 0, 0, 1, 0.5, 0);
            scenes[i].addFloor(8, 0, 0, 1, 0.5, 0);
            scenes[i].addRectangle(Vector3Dd(-1, -1, 0), Vector3Dd(0, 3, 0), Vector3Dd(0, 0, 1.9), 0.5, 0);
            scenes[i].addRectangle(Vector3Dd(1.5, -1, 0), Vector3Dd(0, 0, 1.9), Vector3Dd(0, 3, 0), 0.5, 0);
            scenes[i].groupFaces(3);
            scenes[i].bind(&solvers[i]);
            coarse(solvers[i].getState(), 0.001, 0.01);
            solvers[i].getState()->setGalerkinIterationMethod(method);
        }
        solvers[1].getState()->setClustered(1);

        // Act
        solve(&solvers[0], 4);
        solve(&solvers[1], 4);

        // Assert
        const double expected = solvers[0].getFaceRadiance(4).getR();
        EXPECT_GT(expected, 0.0);
        EXPECT_NEAR(expected, solvers[1].getFaceRadiance(4).getR(), 0.1 * expected);
    }
}

TEST(GalerkinSolverVariantsTest, manyParallelTransportsGiveTheBitsOfTheSerialOnes) {
    // Arrange: over 4096 links, which the parallel solver shares out by the element they write
    GalerkinTestScene serialScene;
    GalerkinTestScene parallelScene;
    GalerkinSolver serial;
    GalerkinSolver parallel;
    furnace(&serialScene, &serial);
    furnace(&parallelScene, &parallel);
    coarse(serial.getState(), 0.001, 0.004);
    coarse(parallel.getState(), 0.001, 0.004);
    serial.getState()->setClustered(1); // One light transport over all the links
    parallel.getState()->setClustered(1);
    parallel.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
    parallel.getState()->setNumberOfThreads(4);
    const int before = Interaction::getNumberOfInteractions();

    // Act
    solve(&serial, 1);
    const int links = Interaction::getNumberOfInteractions() - before;
    solve(&parallel, 1);

    // Assert
    EXPECT_GT(links, 4096);
    EXPECT_EQ(2 * links, Interaction::getNumberOfInteractions() - before);
    for ( int f = 0; f < 6; f++ ) {
        EXPECT_TRUE(serial.getFaceRadiance(f).getR() == parallel.getFaceRadiance(f).getR());
    }
}

TEST(GalerkinSolverVariantsTest, crossingFacesGiveAFiniteSolutionWithAnyThreads) {
    // Arrange: two squares that cross at their centres
    GalerkinSolver solvers[2];
    GalerkinTestScene scenes[2];
    for ( int i = 0; i < 2; i++ ) {
        scenes[i].addRoom(0.5, M_PI);
        scenes[i].addFloor(0.3, 0.3, 0.5, 0.4, 0.5, M_PI);
        scenes[i].addRectangle(Vector3Dd(0.5, 0.3, 0.3), Vector3Dd(0, 0.4, 0), Vector3Dd(0, 0, 0.4), 0.5, M_PI);
        scenes[i].groupFaces(4);
        scenes[i].bind(&solvers[i]);
        coarse(solvers[i].getState(), 0.02, 0.02);
    }
    solvers[1].getState()->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
    solvers[1].getState()->setNumberOfThreads(3);

    // Act
    for ( int i = 0; i < 2; i++ ) {
        solve(&solvers[i], 3);
    }

    // Assert: between the emitted radiance and the one of the closed room
    for ( int f = 0; f < 8; f++ ) {
        EXPECT_GT(solvers[0].getFaceRadiance(f).getR(), 1.0);
        EXPECT_LT(solvers[0].getFaceRadiance(f).getR(), 2.1);
        EXPECT_TRUE(solvers[0].getFaceRadiance(f).getR() == solvers[1].getFaceRadiance(f).getR());
    }
}

TEST(GalerkinSolverVariantsTest, multiResolutionVisibilityApproximatesTheRays) {
    // Arrange
    GalerkinTestScene plainScene;
    GalerkinSolver plain;
    tableScene(&plainScene, &plain);
    plain.getState()->setClustered(1);
    solve(&plain, 4);
    for ( int exact = 0; exact < 2; exact++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        tableScene(&scene, &solver);
        solver.getState()->setClustered(1);
        solver.getState()->setMultiResolutionVisibility(1);
        solver.getState()->setExactVisibility(exact);

        // Act
        solve(&solver, 4);

        // Assert
        EXPECT_LT(difference(plain, solver, 14), 0.5);
    }
}

TEST(GalerkinSolverVariantsTest, aSolverCanBeEndedAndStartedAgain) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    furnace(&scene, &solver);
    solve(&solver, 2);
    const double first = solver.getFaceRadiance(0).getR();
    EXPECT_TRUE(solver.isRadianceChanged());
    solver.acknowledgeRadianceChange();
    EXPECT_FALSE(solver.isRadianceChanged());

    // Act: with new top-level elements, which keep the solution otherwise
    solver.terminate();
    EXPECT_TRUE(first == solver.getFaceRadiance(0).getR());
    for ( int f = 0; f < 6; f++ ) {
        solver.destroyTopLevelElement(f);
        EXPECT_TRUE(solver.getTopLevelElement(f) == nullptr);
        solver.createTopLevelElement(f);
    }
    scene.bind(&solver);
    solver.setDirectPotentials(nullptr);
    solve(&solver, 2);

    // Assert
    EXPECT_TRUE(first == solver.getFaceRadiance(0).getR());
    EXPECT_TRUE(solver.getTopLevelElement(-1) == nullptr);
    EXPECT_TRUE(solver.getTopLevelElement(6) == nullptr);
    EXPECT_TRUE(solver.getFaces() == &scene.getFaces());
}

TEST(GalerkinSolverVariantsTest, aSolverWithoutSceneCannotStart) {
    Logger::setWithSystemExit(false); // A fatal error throws
    // Arrange
    GalerkinSolver empty;
    GalerkinSolver blind;
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    blind.setFaces(&scene.getFaces());

    // Act / Assert
    EXPECT_ANY_THROW(empty.initialize());
    EXPECT_ANY_THROW(blind.initialize());
    Logger::setWithSystemExit(true);
}
