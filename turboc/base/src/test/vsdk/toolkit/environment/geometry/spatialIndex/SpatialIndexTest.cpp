#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTestScenes.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.h"

// C++ port note: ArrayList instead of std::vector; the messages streamed into
// the failed expectations of the cpp port ("ray " << i) are not printed.

TEST(SpatialIndexTest, ClosestHitAgreesWithTheLinearReference)
{
    // 1. Arrange
    const Scene scene = randomTriangles(400, 7U);
    const LinearSpatialIndex linear(scene.size());
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace linearWorkspace(linear.getWorkspaceSize());
    SpatialIndexWorkspace binnedWorkspace(binned.getWorkspaceSize());
    Sequence s(11U);
    int hits = 0;
    for ( int i = 0; i < 2000; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);

        // Action
        const Answer a = ask(linear, scene, origin, direction, 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, linearWorkspace);
        const Answer b = ask(binned, scene, origin, direction, 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, binnedWorkspace);

        // Assert
        ASSERT_EQ(a.hit, b.hit);
        if ( a.hit ) {
            hits++;
            EXPECT_EQ(a.primitive, b.primitive);
            EXPECT_EQ(a.parameter, b.parameter);
        }
    }
    EXPECT_GT(hits, 100);
    // The hierarchy pruned: far fewer exact tests than brute force
    EXPECT_LT(binnedWorkspace.getPrimitiveTests(), linearWorkspace.getPrimitiveTests() / 4);
    EXPECT_GT(binnedWorkspace.getNodeVisits(), 0);
    EXPECT_EQ(0, linearWorkspace.getNodeVisits());
}

TEST(SpatialIndexTest, AnyHitAgreesOnVisibility)
{
    // 1. Arrange
    const Scene scene = randomTriangles(400, 3U);
    const LinearSpatialIndex linear(scene.size());
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace workspace;
    Sequence s(5U);
    for ( int i = 0; i < 2000; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);

        // Action
        // A segment: visibility between two points, as a shadow ray
        const Answer a = ask(linear, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode::ANY_HIT, workspace);
        const Answer b = ask(binned, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode::ANY_HIT, workspace);

        // Assert
        ASSERT_EQ(a.hit, b.hit);
        if ( b.hit ) {
            // Any accepted blocker lies in the interval
            EXPECT_GE(b.parameter, 1e-3);
            EXPECT_LE(b.parameter, 1.0);
        }
    }
}

TEST(SpatialIndexTest, AnyHitStopsAtTheFirstAcceptedBlocker)
{
    // 1. Arrange
    // A stack of parallel squares (two triangles each) along the ray
    Scene scene;
    for ( int k = 0; k < 10; k++ ) {
        const double z = (double)(k + 1);
        scene.add(Vector3Dd(-1, -1, z), Vector3Dd(1, -1, z), Vector3Dd(1, 1, z));
        scene.add(Vector3Dd(-1, -1, z), Vector3Dd(1, 1, z), Vector3Dd(-1, 1, z));
    }
    const LinearSpatialIndex linear(scene.size());
    SpatialIndexWorkspace workspace;

    // Action
    const Answer any = ask(linear, scene, Vector3Dd(0.1, 0.2, 0), Vector3Dd(0, 0, 1), 0.0, 100.0, SpatialQueryMode::ANY_HIT, workspace);
    const long int anyTests = workspace.getPrimitiveTests();
    workspace.clearCounters();
    const Answer closest = ask(linear, scene, Vector3Dd(0.1, 0.2, 0), Vector3Dd(0, 0, 1), 0.0, 100.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    ASSERT_TRUE(any.hit);
    ASSERT_TRUE(closest.hit);
    EXPECT_DOUBLE_EQ(1.0, closest.parameter);
    EXPECT_LT(anyTests, workspace.getPrimitiveTests());
}

TEST(SpatialIndexTest, MinimumAndMaximumParametersAreInclusiveAndApplied)
{
    // 1. Arrange
    Scene scene;
    scene.add(Vector3Dd(-1, -1, 1), Vector3Dd(1, -1, 1), Vector3Dd(0, 1, 1)); // t = 1
    scene.add(Vector3Dd(-1, -1, 3), Vector3Dd(1, -1, 3), Vector3Dd(0, 1, 3)); // t = 3
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace workspace;
    const Vector3Dd origin(0, 0, 0);
    const Vector3Dd up(0, 0, 1);
    // Action
    const Answer afterTheFirst = ask(binned, scene, origin, up, 1.5, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);
    const Answer atTheMinimum = ask(binned, scene, origin, up, 1.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);
    const Answer atTheMaximum = ask(binned, scene, origin, up, 1.5, 3.0, SpatialQueryMode::ANY_HIT, workspace);
    const Answer beyondTheMaximum = ask(binned, scene, origin, up, 1.5, 2.999, SpatialQueryMode::ANY_HIT, workspace);

    // Assert
    // A blocker closer than the minimum is not accepted; the next one is
    ASSERT_TRUE(afterTheFirst.hit);
    EXPECT_EQ(1, afterTheFirst.primitive);
    // Inclusive ends
    EXPECT_EQ(0, atTheMinimum.primitive);
    EXPECT_EQ(1, atTheMaximum.primitive);
    // A blocker just beyond the end
    EXPECT_FALSE(beyondTheMaximum.hit);
}

TEST(SpatialIndexTest, ExcludedPrimitiveDoesNotHideTheOneBehind)
{
    // 1. Arrange
    Scene scene;
    scene.add(Vector3Dd(-1, -1, 1), Vector3Dd(1, -1, 1), Vector3Dd(0, 1, 1));
    scene.add(Vector3Dd(-1, -1, 2), Vector3Dd(1, -1, 2), Vector3Dd(0, 1, 2));
    const LinearSpatialIndex linear(scene.size());
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace workspace;
    for ( int m = 0; m < 2; m++ ) {
        const SpatialQueryMode::Value mode = m == 0 ? SpatialQueryMode::CLOSEST_HIT : SpatialQueryMode::ANY_HIT;

        // Action
        const Answer a = ask(linear, scene, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);
        const Answer b = ask(binned, scene, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);

        // Assert
        EXPECT_EQ(1, a.primitive);
        EXPECT_EQ(1, b.primitive);
    }
}

TEST(SpatialIndexTest, EqualParameterTiesFollowTheTestRule)
{
    // 1. Arrange
    // Two triangles sharing an edge: a ray through the edge hits both at t = 1
    Scene scene;
    scene.add(Vector3Dd(-1, -1, 1), Vector3Dd(1, -1, 1), Vector3Dd(0, 1, 1));
    scene.add(Vector3Dd(-1, -1, 1), Vector3Dd(0, 1, 1), Vector3Dd(-2, 1, 1));
    const LinearSpatialIndex linear(scene.size());
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>(), 1);
    SpatialIndexWorkspace workspace;
    const Vector3Dd origin(-0.5, 0.0, 0.0);

    // Action
    const Answer a = ask(linear, scene, origin, Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);
    const Answer b = ask(binned, scene, origin, Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    ASSERT_TRUE(a.hit);
    ASSERT_TRUE(b.hit);
    EXPECT_EQ(a.primitive, b.primitive);
    EXPECT_EQ(a.parameter, b.parameter);
}

TEST(SpatialIndexTest, UnboundedPrimitivesAreAlwaysTested)
{
    // 1. Arrange
    Scene scene;
    scene.add(Vector3Dd(-1, -1, 5), Vector3Dd(1, -1, 5), Vector3Dd(0, 1, 5));
    scene.add(Vector3Dd(-100, -100, 2), Vector3Dd(100, -100, 2), Vector3Dd(0, 100, 2));
    ArrayList<int> unboundedPrimitives;
    unboundedPrimitives.add(1);
    // Primitive 1 is unbounded: its box (which would contain it) is ignored
    const BinnedSahSpatialIndex binned(scene.getBoxes(), unboundedPrimitives);
    SpatialIndexWorkspace workspace;

    // Action
    const Answer a = ask(binned, scene, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace);

    // Assert
    ASSERT_TRUE(a.hit);
    EXPECT_EQ(1, a.primitive);
    EXPECT_DOUBLE_EQ(2.0, a.parameter);
    // The hierarchy has only the other primitive, so that none is tested twice
    ASSERT_EQ(1, binned.getHierarchy().getPrimitiveOrder().size());
    EXPECT_EQ(0, binned.getHierarchy().getPrimitiveOrder().get(0));
}

TEST(SpatialIndexTest, EmptyIndex)
{
    // 1. Arrange
    const Scene scene;
    const LinearSpatialIndex linear(0);
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace workspace;

    // Action
    const BOOLEAN linearHit = ask(linear, scene, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::CLOSEST_HIT, workspace).hit;
    const BOOLEAN binnedHit = ask(binned, scene, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode::ANY_HIT, workspace).hit;

    // Assert
    EXPECT_FALSE(linearHit);
    EXPECT_FALSE(binnedHit);
    EXPECT_EQ(0, workspace.getPrimitiveTests());
}

TEST(SpatialIndexTest, QueriesWriteNoStaticStatistics)
{
    // 1. Arrange
    const Scene scene = randomTriangles(100, 13U);
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    SpatialIndexWorkspace workspace;
    const long long before = RaytraceStatistics::getInstanceLevelTraversals();
    Sequence s(17U);

    // Action
    for ( int i = 0; i < 100; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);
        ask(binned, scene, origin, direction, 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, workspace);
    }

    // Assert
    EXPECT_EQ(before, RaytraceStatistics::getInstanceLevelTraversals());
    EXPECT_GT(workspace.getNodeVisits(), 0);
}

TEST(SpatialIndexTest, WorkspaceMailboxReportsEachPrimitiveOncePerQuery)
{
    // 1. Arrange
    SpatialIndexWorkspace workspace(3);

    // Action
    workspace.beginMailboxQuery();
    const BOOLEAN firstVisit = workspace.firstVisit(2);
    const BOOLEAN repeatedVisit = workspace.firstVisit(2);
    const BOOLEAN firstVisitOfAnother = workspace.firstVisit(0);

    // Assert
    EXPECT_TRUE(firstVisit);
    EXPECT_FALSE(repeatedVisit);
    EXPECT_TRUE(firstVisitOfAnother);

    // Action
    workspace.beginMailboxQuery();
    const BOOLEAN firstVisitOfTheNewQuery = workspace.firstVisit(2);

    // Assert
    EXPECT_TRUE(firstVisitOfTheNewQuery);
}

TEST(SpatialIndexTest, ConcurrentQueriesEqualSequentialOnes)
{
    // 1. Arrange
    const Scene scene = randomTriangles(300, 23U);
    const BinnedSahSpatialIndex binned(scene.getBoxes(), ArrayList<int>());
    const int numberOfRays = 4000;
    ArrayList<Vector3Dd> origins;
    ArrayList<Vector3Dd> directions;
    Sequence s(29U);
    int i;
    for ( i = 0; i < numberOfRays; i++ ) {
        Vector3Dd origin;
        Vector3Dd direction;
        randomRay(s, &origin, &direction);
        origins.add(origin);
        directions.add(direction);
    }

    ArrayList<Answer> sequential;
    SpatialIndexWorkspace sequentialWorkspace;
    for ( i = 0; i < numberOfRays; i++ ) {
        sequential.add(ask(binned, scene, origins.get(i), directions.get(i), 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, sequentialWorkspace));
    }

    // One shared index, one workspace and one test per worker
    enum { NUMBER_OF_WORKERS = 4 };
    ArrayList<Answer> concurrent;
    for ( i = 0; i < numberOfRays; i++ ) {
        concurrent.add(Answer());
    }
    SpatialIndexTestWorker workers[NUMBER_OF_WORKERS];
    for ( int w = 0; w < NUMBER_OF_WORKERS; w++ ) {
        workers[w].setIndex(&binned);
        workers[w].setScene(&scene);
        workers[w].setOrigins(&origins);
        workers[w].setDirections(&directions);
        workers[w].setAnswers(&concurrent);
        workers[w].setWorker(w);
        workers[w].setNumberOfWorkers(NUMBER_OF_WORKERS);
        workers[w].setAlternate(FALSE);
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
