#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTestScenes.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.h"

// C++ port note: the messages streamed into the failed expectations of the
// cpp port ("ray " << i) are not printed.

TEST(GridSpatialIndexTest, BuildsTheGridsAsRenderPark)
{
    // 1. Arrange
    const ClusteredScene clustered(31U);
    const int count = clustered.getScene().size();

    // Action
    const GridSpatialIndex grid(clustered.getTree());

    // Assert
    // floor(count^(1/3) + 1) cells along each axis at the top level
    EXPECT_EQ((int)(Math::floor(Math::pow((double)count, 0.33333) + 1.0)), grid.getResolution(0));
    // The clusters of 15 triangles fit in a top level cell: sub grids
    EXPECT_GT(grid.getNumberOfGrids(), 1);
    for ( int g = 1; g < grid.getNumberOfGrids(); g++ ) {
        EXPECT_EQ((int)(Math::floor(Math::pow(15.0, 0.33333) + 1.0)), grid.getResolution(g));
    }
    // One mailbox entry per item, fewer items than primitives (group items)
    EXPECT_EQ(grid.getNumberOfItems(), grid.getWorkspaceSize());
    EXPECT_EQ(count, grid.getNumberOfPrimitives());
}

TEST(GridSpatialIndexTest, ClosestHitAgreesWithTheLinearReference)
{
    // 1. Arrange
    const ClusteredScene clustered(37U);
    const Scene &scene = clustered.getScene();
    const LinearSpatialIndex linear(scene.size());
    const GridSpatialIndex grid(clustered.getTree());
    SpatialIndexWorkspace linearWorkspace(linear.getWorkspaceSize());
    SpatialIndexWorkspace gridWorkspace(grid.getWorkspaceSize());
    Sequence s(41U);
    int hits = 0;
    for ( int i = 0; i < 3000; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);

        // Action
        const Answer a = ask(linear, scene, origin, direction, 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, linearWorkspace);
        const Answer b = ask(grid, scene, origin, direction, 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, gridWorkspace);

        // Assert
        ASSERT_EQ(a.hit, b.hit);
        if ( a.hit ) {
            hits++;
            EXPECT_EQ(a.primitive, b.primitive);
            EXPECT_EQ(a.parameter, b.parameter);
        }
    }
    EXPECT_GT(hits, 300);
    EXPECT_LT(gridWorkspace.getPrimitiveTests(), linearWorkspace.getPrimitiveTests() / 4);
    EXPECT_GT(gridWorkspace.getNodeVisits(), 0);
}

TEST(GridSpatialIndexTest, AnyHitAgreesOnVisibility)
{
    // 1. Arrange
    const ClusteredScene clustered(43U);
    const Scene &scene = clustered.getScene();
    const LinearSpatialIndex linear(scene.size());
    const GridSpatialIndex grid(clustered.getTree());
    SpatialIndexWorkspace linearWorkspace;
    SpatialIndexWorkspace gridWorkspace(grid.getWorkspaceSize());
    Sequence s(47U);
    int blocked = 0;
    for ( int i = 0; i < 3000; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);

        // Action
        const Answer a = ask(linear, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode::ANY_HIT, linearWorkspace);
        const Answer b = ask(grid, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode::ANY_HIT, gridWorkspace);

        // Assert
        ASSERT_EQ(a.hit, b.hit);
        if ( b.hit ) {
            blocked++;
            EXPECT_GE(b.parameter, 1e-3);
            EXPECT_LE(b.parameter, 1.0);
        }
    }
    EXPECT_GT(blocked, 100);
}

TEST(GridSpatialIndexTest, IntervalEndsAndExclusionsAreTheTestsOnes)
{
    // 1. Arrange
    // Two parallel triangles crossing the whole scene, in one group that does
    // not fit in a cell, so that they are items of their own
    Scene scene;
    scene.add(Vector3Dd(-1, -1, 1), Vector3Dd(1, -1, 1), Vector3Dd(0, 1, 1)); // t = 1
    scene.add(Vector3Dd(-1, -1, 3), Vector3Dd(1, -1, 3), Vector3Dd(0, 1, 3)); // t = 3
    double box[6];
    unionBox(scene, 0, 1, box);
    SpatialGroupTree tree(scene.getBoxes(), box);
    tree.addPrimitive(0, 0);
    tree.addPrimitive(0, 1);
    const GridSpatialIndex grid(tree);
    SpatialIndexWorkspace workspace(grid.getWorkspaceSize());
    const Vector3Dd origin(0, 0, 0);
    const Vector3Dd up(0, 0, 1);

    // Action
    Answer a = ask(grid, scene, origin, up, 1.5, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    ASSERT_TRUE(a.hit);
    EXPECT_EQ(1, a.primitive);

    // Action
    a = ask(grid, scene, origin, up, 1.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    EXPECT_EQ(0, a.primitive);

    // Action
    a = ask(grid, scene, origin, up, 1.5, 3.0, SpatialQueryMode::ANY_HIT, workspace);

    // Assert
    EXPECT_EQ(1, a.primitive);

    // Action
    a = ask(grid, scene, origin, up, 1.5, 2.999, SpatialQueryMode::ANY_HIT, workspace);

    // Assert
    EXPECT_FALSE(a.hit);

    // Action
    // An excluded face does not hide the one behind
    a = ask(grid, scene, origin, up, 0.0, 10.0, SpatialQueryMode::ANY_HIT, workspace, 0);

    // Assert
    EXPECT_EQ(1, a.primitive);

    // Action
    // A ray starting inside the scene box, along an axis
    a = ask(grid, scene, Vector3Dd(0.1, 0.0, 2.0), Vector3Dd(0, 0, -1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    ASSERT_TRUE(a.hit);
    EXPECT_EQ(0, a.primitive);
}

TEST(GridSpatialIndexTest, EmptyTree)
{
    // 1. Arrange
    const Scene scene;
    const double box[6] = {0, 0, 0, 1, 1, 1};
    const SpatialGroupTree tree(scene.getBoxes(), box);
    const GridSpatialIndex grid(tree);
    SpatialIndexWorkspace workspace(grid.getWorkspaceSize());

    // Action
    const Answer answer = ask(grid, scene, Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    EXPECT_FALSE(answer.hit);
    EXPECT_EQ(0, workspace.getPrimitiveTests());
}

TEST(GridSpatialIndexTest, ConcurrentQueriesEqualSequentialOnes)
{
    // 1. Arrange
    const ClusteredScene clustered(53U);
    const Scene &scene = clustered.getScene();
    const GridSpatialIndex grid(clustered.getTree());
    const int numberOfRays = 4000;
    ArrayList<Vector3Dd> origins;
    ArrayList<Vector3Dd> directions;
    Sequence s(59U);
    int i;
    for ( i = 0; i < numberOfRays; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);
        origins.add(origin);
        directions.add(direction);
    }
    ArrayList<Answer> sequential;
    SpatialIndexWorkspace sequentialWorkspace(grid.getWorkspaceSize());
    for ( i = 0; i < numberOfRays; i++ ) {
        const SpatialQueryMode::Value mode = i % 2 == 0 ? SpatialQueryMode::CLOSEST_HIT : SpatialQueryMode::ANY_HIT;
        sequential.add(ask(grid, scene, origins.get(i), directions.get(i), 0.0, i % 2 == 0 ? 1e30 : 1.0, mode, sequentialWorkspace));
    }
    enum { NUMBER_OF_WORKERS = 4 };
    ArrayList<Answer> concurrent;
    for ( i = 0; i < numberOfRays; i++ ) {
        concurrent.add(Answer());
    }
    SpatialIndexTestWorker workers[NUMBER_OF_WORKERS];
    for ( int w = 0; w < NUMBER_OF_WORKERS; w++ ) {
        workers[w].setIndex(&grid);
        workers[w].setScene(&scene);
        workers[w].setOrigins(&origins);
        workers[w].setDirections(&directions);
        workers[w].setAnswers(&concurrent);
        workers[w].setWorker(w);
        workers[w].setNumberOfWorkers(NUMBER_OF_WORKERS);
        workers[w].setAlternate(TRUE);
    }

    // Action
    runWorkers(workers, NUMBER_OF_WORKERS);

    // Assert
    for ( i = 0; i < numberOfRays; i++ ) {
        ASSERT_EQ(sequential.get(i).hit, concurrent.get(i).hit);
        ASSERT_EQ(sequential.get(i).primitive, concurrent.get(i).primitive);
        ASSERT_EQ(sequential.get(i).parameter, concurrent.get(i).parameter);
    }
}

VITRAL_TEST_MAIN()
