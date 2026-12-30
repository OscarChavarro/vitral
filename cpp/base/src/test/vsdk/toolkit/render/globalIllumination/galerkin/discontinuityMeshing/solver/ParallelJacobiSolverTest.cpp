#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"

/**
The solver of the discontinuity meshing on scenes of a few patches: energy
that arrives is the one of the analytic form factors, a closed room converges
to the geometric series, and the solution does not depend on the threads.
*/
namespace {

const double EPSILON = 1.0e-6;

DiscontinuityMeshingConfiguration
configuration(
    int threads, double threshold, double minimumArea, DiscontinuityMeshingConfiguration::DiscontinuityMode mode,
    int levels, DiscontinuityMeshingConfiguration::LocalPass localPass, DiscontinuityMeshingConfiguration::Shading shading) {
    return DiscontinuityMeshingConfiguration(
        threads, threshold, minimumArea, mode, levels, localPass, shading, "", "", 0.0);
}

ParallelJacobiSolver *
solverOf(GalerkinTestScene *scene, const DiscontinuityMeshingConfiguration &options) {
    return new ParallelJacobiSolver(
        options, &scene->getMeshes(), &scene->getGeometries(), scene->getGeometries().getClusterRoot(), scene->getMeshes(),
        scene->getVisibility(), GalerkinRadiometry::fromFaces(scene->getFaces()), 1000);
}

/** The area average of the radiance of a mesh */
double
averageRadiance(const PatchMesh *mesh) {
    double power = 0.0;
    double area = 0.0;
    for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
        power += mesh->getRoot(i)->getArea() * mesh->getRoot(i)->getRadiance().getR();
        area += mesh->getRoot(i)->getArea();
    }
    return power / area;
}

/** A light over a floor with a square between them, and a wall that stands on the floor */
void
shadowScene(GalerkinTestScene *scene) {
    scene->addFloor(-2, -2, 0, 5, 0.5, 0);
    scene->addCeiling(0, 0, 2, 1, 0, M_PI);
    scene->addFloor(0, 0, 1, 1, 0.5, 0);
    scene->addRectangle(Vector3Dd(2.5, -1, 0), Vector3Dd(0, 0, 1), Vector3Dd(0, 2, 0), 0.5, 0);
    scene->groupFaces(1);
    scene->buildMeshes();
}

} // namespace

TEST(ParallelJacobiSolverTest, theLightThatArrivesIsTheOneOfTheFormFactor) {
    // Arrange: a floor that reflects a half under a light of radiance 1
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, M_PI);
    scene.groupFaces(1);
    scene.buildMeshes();
    ParallelJacobiSolver *solver = solverOf(&scene, configuration(
        2, 1.0e-3, 1.0e-4, DiscontinuityMeshingConfiguration::DiscontinuityMode::NO_DISCONTINUITIES, 1,
        DiscontinuityMeshingConfiguration::LocalPass::NO_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_A));

    // Act
    solver->iterate(EPSILON);
    solver->iterate(EPSILON);
    solver->buildLocalPass();

    // Assert
    EXPECT_NEAR(0.5 * GalerkinTestScene::parallelSquares(), averageRadiance(scene.getMeshes().get(0)), 1.0e-3);
    EXPECT_NEAR(1.0, averageRadiance(scene.getMeshes().get(1)), 1.0e-12);
    EXPECT_EQ(2, solver->getIterationNumber());
    EXPECT_EQ(3, solver->getNumberOfClusters());
    EXPECT_GT(solver->getNumberOfElements(), 1000);
    EXPECT_TRUE(solver->getNumberOfLinks() >= solver->getNumberOfClusterLinks());
    EXPECT_TRUE(solver->getShadowRays() > 0);
    EXPECT_TRUE(solver->getLocalTriangles() == 0);
    EXPECT_EQ(0, solver->getSources().size());
    EXPECT_TRUE(scene.getMeshes().get(0)->getLocalMesh() == nullptr);
    delete solver;
}

TEST(ParallelJacobiSolverTest, aClosedRoomConvergesToTheGeometricSeries) {
    // Arrange: every face emits radiance 1 and reflects a half: 1 / (1 - 1/2) = 2
    GalerkinTestScene scene;
    scene.addRoom(0.5, M_PI);
    scene.groupFaces(2);
    scene.buildMeshes();
    ParallelJacobiSolver *solver = solverOf(&scene, configuration(
        2, 2.0e-2, 2.0e-3, DiscontinuityMeshingConfiguration::DiscontinuityMode::NO_DISCONTINUITIES, 1,
        DiscontinuityMeshingConfiguration::LocalPass::NO_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_A));

    // Act: 1 + 1/2 + 1/4 + ... after n iterations
    double expected = 1.0;
    double before = 1.0;
    for ( int i = 0; i < 4; i++ ) {
        solver->iterate(EPSILON);
        expected = 1.0 + 0.5 * expected;

        // Assert
        for ( int m = 0; m < 6; m++ ) {
            EXPECT_NEAR(expected, averageRadiance(scene.getMeshes().get(m)), 0.05 * expected);
        }
        EXPECT_GT(averageRadiance(scene.getMeshes().get(0)), before);
        before = averageRadiance(scene.getMeshes().get(0));
    }
    delete solver;
}

TEST(ParallelJacobiSolverTest, theSolutionDoesNotDependOnTheThreads) {
    // Arrange / Act: the whole method with 1 and 4 threads
    GalerkinTestScene one;
    GalerkinTestScene four;
    shadowScene(&one);
    shadowScene(&four);
    ParallelJacobiSolver *solverOfOne = solverOf(&one, configuration(
        1, 2.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration::DiscontinuityMode::EVENT_DISCONTINUITIES, 2,
        DiscontinuityMeshingConfiguration::LocalPass::DELAUNAY_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_D));
    ParallelJacobiSolver *solverOfFour = solverOf(&four, configuration(
        4, 2.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration::DiscontinuityMode::EVENT_DISCONTINUITIES, 2,
        DiscontinuityMeshingConfiguration::LocalPass::DELAUNAY_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_D));
    for ( int i = 0; i < 2; i++ ) {
        solverOfOne->iterate(EPSILON);
        solverOfFour->iterate(EPSILON);
    }
    solverOfOne->buildLocalPass();
    solverOfFour->buildLocalPass();

    // Assert: the same bits
    EXPECT_EQ(solverOfOne->getNumberOfElements(), solverOfFour->getNumberOfElements());
    EXPECT_TRUE(solverOfOne->getNumberOfLinks() == solverOfFour->getNumberOfLinks());
    EXPECT_TRUE(solverOfOne->getShadowRays() == solverOfFour->getShadowRays());
    EXPECT_TRUE(solverOfOne->getLocalTriangles() == solverOfFour->getLocalTriangles());
    EXPECT_TRUE(solverOfOne->getLocalTriangles() > 0);
    for ( int i = 0; i < 20; i++ ) {
        for ( int j = 0; j < 20; j++ ) {
            const Vector2Dd p = one.getMeshes().get(0)->getFrame().toPlane(Vector3Dd(-1.9 + 0.25 * i, -1.9 + 0.25 * j, 0));
            EXPECT_TRUE(one.getMeshes().get(0)->getLocalMesh()->radianceAt(p).getR()
                == four.getMeshes().get(0)->getLocalMesh()->radianceAt(p).getR());
        }
    }
    delete solverOfOne;
    delete solverOfFour;
}

TEST(ParallelJacobiSolverTest, theUmbraIsDarkAndTheLitFloorIsAnalytic) {
    // Arrange: only the light, the floor and the occluder, black behind
    const DiscontinuityMeshingConfiguration::LocalPass passes[3] = {
        DiscontinuityMeshingConfiguration::LocalPass::DELAUNAY_LOCAL_PASS,
        DiscontinuityMeshingConfiguration::LocalPass::CONFORMING_LOCAL_PASS,
        DiscontinuityMeshingConfiguration::LocalPass::REFINED_LOCAL_PASS};
    for ( int p = 0; p < 3; p++ ) {
        GalerkinTestScene scene;
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, M_PI);
        scene.addFloor(0, 0, 1, 1, 0, 0);
        scene.groupFaces(1);
        scene.buildMeshes();
        ParallelJacobiSolver *solver = solverOf(&scene, configuration(
            2, 1.0e-2, 1.0e-2, DiscontinuityMeshingConfiguration::DiscontinuityMode::EVENT_DISCONTINUITIES, 1,
            passes[p], DiscontinuityMeshingConfiguration::Shading::SHADING_D));

        // Act
        solver->iterate(EPSILON);
        solver->buildLocalPass();

        // Assert: the umbra is [0, 1] x [0, 1], the penumbra [-1, 2] x [-1, 2]
        const PatchMesh *floor = scene.getMeshes().get(0);
        const LocalMesh *mesh = floor->getLocalMesh();
        EXPECT_EQ(1, solver->getSources().size());
        EXPECT_NEAR(0.0, mesh->radianceAt(floor->getFrame().toPlane(Vector3Dd(0.5, 0.4, 0))).getR(), 1.0e-9);
        const Vector3Dd point(2.6, 2.7, 0);
        const Vector3Dd first[3] = {Vector3Dd(0, 0, 2), Vector3Dd(0, 1, 2), Vector3Dd(1, 1, 2)};
        const Vector3Dd second[3] = {Vector3Dd(0, 0, 2), Vector3Dd(1, 1, 2), Vector3Dd(1, 0, 2)};
        const double expected = 0.5 * (
            PointFormFactor::toTriangle(point, Vector3Dd(0, 0, 1), first, Vector3Dd(0, 0, -1))
            + PointFormFactor::toTriangle(point, Vector3Dd(0, 0, 1), second, Vector3Dd(0, 0, -1)));
        EXPECT_NEAR(expected, mesh->radianceAt(floor->getFrame().toPlane(point)).getR(), 0.05 * expected);
        EXPECT_TRUE(solver->getLocationSeconds() >= 0.0 && solver->getGlobalSeconds() > 0.0
            && solver->getLocalSeconds() > 0.0);
        delete solver;
    }
}

TEST(ParallelJacobiSolverTest, theFacesOfASingleSetExchangeLight) {
    // Arrange: the hierarchy is one face set, so receiver and source are in the same cluster
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, M_PI);
    scene.getGeometries().setClusterRoot(scene.addPrimitive(GalerkinGeometryNodeKind::FACE_SET, 0, 1));
    scene.buildMeshes();
    ParallelJacobiSolver *solver = solverOf(&scene, configuration(
        2, 1.0e-3, 1.0e-3, DiscontinuityMeshingConfiguration::DiscontinuityMode::NO_DISCONTINUITIES, 1,
        DiscontinuityMeshingConfiguration::LocalPass::NO_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_A));

    // Act
    solver->iterate(EPSILON);

    // Assert
    EXPECT_NEAR(0.5 * GalerkinTestScene::parallelSquares(), averageRadiance(scene.getMeshes().get(0)), 1.0e-3);
    delete solver;
}

TEST(ParallelJacobiSolverTest, aSmallClusterReceivesTheLightOfLargeTriangles) {
    // Arrange: a row of tiny squares under a light: the light, far larger, is split first
    GalerkinTestScene scene;
    for ( int i = 0; i < 4; i++ ) {
        scene.addFloor(0.4 + 0.05 * i, 0.45, 0, 0.05, 0.5, 0);
    }
    for ( int i = 0; i < 4; i++ ) {
        scene.addCeiling(i % 2, i / 2, 2, 1, 0, M_PI);
    }
    scene.groupFaces(4);
    scene.buildMeshes();
    ParallelJacobiSolver *solver = solverOf(&scene, configuration(
        2, 1.0e-5, 1.0e-4, DiscontinuityMeshingConfiguration::DiscontinuityMode::NO_DISCONTINUITIES, 1,
        DiscontinuityMeshingConfiguration::LocalPass::NO_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_A));

    // Act
    solver->iterate(EPSILON);

    // Assert: every square gets the light of its middle point
    const Vector3Dd first[3] = {Vector3Dd(0, 0, 2), Vector3Dd(0, 2, 2), Vector3Dd(2, 2, 2)};
    const Vector3Dd second[3] = {Vector3Dd(0, 0, 2), Vector3Dd(2, 2, 2), Vector3Dd(2, 0, 2)};
    for ( int m = 0; m < 4; m++ ) {
        const Vector3Dd point(0.425 + 0.05 * m, 0.475, 0);
        const double expected = 0.5 * (
            PointFormFactor::toTriangle(point, Vector3Dd(0, 0, 1), first, Vector3Dd(0, 0, -1))
            + PointFormFactor::toTriangle(point, Vector3Dd(0, 0, 1), second, Vector3Dd(0, 0, -1)));
        EXPECT_NEAR(expected, averageRadiance(scene.getMeshes().get(m)), 0.05 * expected);
    }
    delete solver;
}

TEST(ParallelJacobiSolverTest, contactLinesSplitTheFloorAlongTheWall) {
    // Arrange: only contact lines, node values by links and by elements
    const DiscontinuityMeshingConfiguration::Shading shadings[2] = {
        DiscontinuityMeshingConfiguration::Shading::SHADING_A, DiscontinuityMeshingConfiguration::Shading::SHADING_B};
    for ( int s = 0; s < 2; s++ ) {
        GalerkinTestScene scene;
        shadowScene(&scene);
        ParallelJacobiSolver *solver = solverOf(&scene, configuration(
            2, 2.0e-2, 2.0e-2, DiscontinuityMeshingConfiguration::DiscontinuityMode::CONTACT_DISCONTINUITIES, 1,
            DiscontinuityMeshingConfiguration::LocalPass::DELAUNAY_LOCAL_PASS, shadings[s]));

        // Act
        solver->iterate(EPSILON);
        solver->buildLocalPass();

        // Assert: one D0 segment, no source polygons, a lit floor
        const PatchMesh *floor = scene.getMeshes().get(0);
        ASSERT_EQ(1, floor->getDiscontinuities().getNumberOfSegments());
        EXPECT_TRUE(floor->getDiscontinuities().getSegment(0).getType() == DiscontinuitySegment::Type::D0);
        EXPECT_EQ(0, solver->getSources().size());
        EXPECT_GT(floor->getLocalMesh()->radianceAt(floor->getFrame().toPlane(Vector3Dd(2, 2, 0))).getR(), 0.0);
        EXPECT_GT(solver->getRefinementRounds(), 0);
        delete solver;
    }
}
