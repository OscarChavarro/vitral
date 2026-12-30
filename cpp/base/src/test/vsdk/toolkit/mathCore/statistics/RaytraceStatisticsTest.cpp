#include <string>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceCounters.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static void addVertex(java::ArrayList<double> &positions, double x, double y, double z)
{
    positions.add(x);
    positions.add(y);
    positions.add(z);
}

static void addTriangle(java::ArrayList<int> &indexes, int a, int b, int c)
{
    indexes.add(a);
    indexes.add(b);
    indexes.add(c);
}

// Closed height field with shared vertices and edges, and an axis aligned
// flat part (zero thickness boxes) to exercise ties and degenerate slabs.
static void buildGrid(int n, java::ArrayList<double> &positions, java::ArrayList<int> &indexes)
{
    for (int j = 0; j <= n; j++) {
        for (int i = 0; i <= n; i++) {
            const double x = (double)i / n * 2 - 1;
            const double y = (double)j / n * 2 - 1;
            const double z = x < 0 ? 0.0 : 0.3 * x * y;
            addVertex(positions, x, y, z);
        }
    }
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            const int a = j * (n + 1) + i;
            addTriangle(indexes, a, a + 1, a + n + 2);
            addTriangle(indexes, a, a + n + 2, a + n + 1);
        }
    }
}

TEST(RaytraceStatisticsTest, CountsHierarchyWork) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(20, positions, indexes);
    BinnedSahTriangleHierarchy hierarchy;
    hierarchy.build(positions, indexes);
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    double t, u, v;
    int triangle;

    RaytraceStatistics::setEnabled(false);
    RaytraceStatistics::reset();

    // Action
    const bool hitFound1 = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(hitFound1);
    EXPECT_EQ(0, RaytraceStatistics::getPrimitiveLevelTraversals());

    // Action
    RaytraceStatistics::setEnabled(true);
    const bool hitFound2 = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(hitFound2);
    EXPECT_EQ(1, RaytraceStatistics::getPrimitiveLevelTraversals());
    const long long visits = RaytraceStatistics::getPrimitiveLevelNodeVisits();
    const long long tests = RaytraceStatistics::getPrimitiveLevelPrimitiveTests();
    EXPECT_GT(visits, 0);
    EXPECT_GT(tests, 0);
    EXPECT_LT(tests, (long long)(indexes.size() / 3));
    EXPECT_LE(visits, hierarchy.getNodeCount());

    // Action
    TriangleAccelerationStructure::firstHitBruteForce(ray, positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_EQ(2, RaytraceStatistics::getPrimitiveLevelTraversals());
    EXPECT_EQ(tests + (long long)(indexes.size() / 3),
        RaytraceStatistics::getPrimitiveLevelPrimitiveTests());
    EXPECT_EQ(visits, RaytraceStatistics::getPrimitiveLevelNodeVisits());

    RaytraceStatistics::setEnabled(false);
    RaytraceStatistics::reset();
}

// The cases that Java's RaytraceStatisticsTest has besides the one above. The
// text of `printSummary` is the one of C++, which differs from Java's.

namespace {

class RaytraceStatisticsSummaryTest : public ::testing::Test {
  protected:
    bool previousEnabled = false;

    void SetUp() override {
        previousEnabled = RaytraceStatistics::isEnabled();
        RaytraceStatistics::reset();
    }
    void TearDown() override {
        RaytraceStatistics::setEnabled(previousEnabled);
        RaytraceStatistics::reset();
    }
};

std::string summary() {
    testing::internal::CaptureStdout();
    RaytraceStatistics::printSummary();
    return testing::internal::GetCapturedStdout();
}

bool hasLine(const std::string &text, const char *line) {
    return text.find(std::string("  ") + line + "\n") != std::string::npos;
}

/// Records a different amount of each kind of event
void recordEverything() {
    for ( int i = 0; i < 9; i++ ) {
        if ( i < 1 ) RaytraceStatistics::recordPrimaryRay();
        if ( i < 2 ) RaytraceStatistics::recordShadowRay();
        if ( i < 3 ) RaytraceStatistics::recordReflectionRay();
        if ( i < 4 ) RaytraceStatistics::recordSceneTraversal();
        if ( i < 6 ) RaytraceStatistics::recordObjectIntersectionTest();
        if ( i < 5 ) RaytraceStatistics::recordRayWithT();
        if ( i < 7 ) RaytraceStatistics::recordRayHitInstance();
        if ( i < 8 ) RaytraceStatistics::recordHitInfoClone();
        RaytraceStatistics::recordGeometryDetailComputation();
    }
    RaytraceStatistics::recordInstanceLevelTraversal(10, 20);
    RaytraceStatistics::recordInstanceLevelTraversal(nullptr, 0, 0);
    RaytraceStatistics::recordPrimitiveLevelTraversal(30, 40);
    RaytraceStatistics::recordPrimitiveLevelTraversal(nullptr, 0, 0);
    RaytraceStatistics::recordPrimitiveLevelTraversal(nullptr, 300, 400);
}

TEST_F(RaytraceStatisticsSummaryTest, given_enabledStatistics_when_recorded_then_summaryHasEveryCounter) {
    // 1. Arrange
    RaytraceStatistics::setEnabled(true);

    // Action
    recordEverything();

    // Assert
    EXPECT_EQ(summary(),
        "Raytrace statistics (enabled=true):\n"
        "  Primary rays: 1\n"
        "  Shadow rays: 2\n"
        "  Reflection rays: 3\n"
        "  Scene traversals: 4\n"
        "  Object intersection tests: 6\n"
        "  Rays with t: 5\n"
        "  RayHit instances: 7\n"
        "  Hit info clones: 8\n"
        "  Geometry detail computations: 9\n"
        "  Instance level: 2 traversals, 10 node visits, 20 entry tests\n"
        "  Primitive level: 3 traversals, 330 node visits, 440 primitive tests\n");
    EXPECT_EQ(RaytraceStatistics::getPrimaryRays(), 1);
    EXPECT_EQ(RaytraceStatistics::getShadowRays(), 2);
    EXPECT_EQ(RaytraceStatistics::getInstanceLevelTraversals(), 2);
    EXPECT_EQ(RaytraceStatistics::getInstanceLevelNodeVisits(), 10);
    EXPECT_EQ(RaytraceStatistics::getInstanceLevelEntryTests(), 20);
}

TEST_F(RaytraceStatisticsSummaryTest, given_disabledStatistics_when_recorded_then_nothingIsCounted) {
    // 1. Arrange
    RaytraceStatistics::setEnabled(false);

    // Action
    recordEverything();
    const std::string text = summary();

    // Assert
    EXPECT_EQ(text.find("Raytrace statistics (enabled=false):\n"), 0u);
    EXPECT_TRUE(hasLine(text, "Primary rays: 0"));
    EXPECT_TRUE(hasLine(text, "Geometry detail computations: 0"));
    EXPECT_TRUE(hasLine(text, "Instance level: 0 traversals, 0 node visits, 0 entry tests"));
    EXPECT_TRUE(hasLine(text, "Primitive level: 0 traversals, 0 node visits, 0 primitive tests"));
}

TEST_F(RaytraceStatisticsSummaryTest, given_countersOfAThread_when_merged_then_totalsGrowAndCountersAreCleared) {
    // 1. Arrange
    RaytraceCounters counters;
    RaytraceStatistics::setEnabled(true);
    RaytraceStatistics::recordPrimaryRay();
    for ( int i = 0; i < 5; i++ ) {
        if ( i < 1 ) counters.recordPrimaryRay();
        if ( i < 2 ) counters.recordReflectionRay();
        if ( i < 3 ) counters.recordShadowRay();
        if ( i < 4 ) counters.recordSceneTraversal();
        counters.recordObjectIntersectionTest();
    }
    RaytraceStatistics::recordInstanceLevelTraversal(&counters, 10, 20);
    RaytraceStatistics::recordPrimitiveLevelTraversal(&counters, 30, 40);
    const long long traversalsBeforeMerge = RaytraceStatistics::getPrimitiveLevelTraversals();

    // Action
    RaytraceStatistics::merge(counters);
    const std::string text = summary();

    // Assert
    EXPECT_EQ(traversalsBeforeMerge, 0);
    EXPECT_EQ(counters.getPrimaryRays(), 0);
    EXPECT_TRUE(hasLine(text, "Primary rays: 2"));
    EXPECT_TRUE(hasLine(text, "Reflection rays: 2"));
    EXPECT_TRUE(hasLine(text, "Shadow rays: 3"));
    EXPECT_TRUE(hasLine(text, "Scene traversals: 4"));
    EXPECT_TRUE(hasLine(text, "Object intersection tests: 5"));
    EXPECT_TRUE(hasLine(text, "Instance level: 1 traversals, 10 node visits, 20 entry tests"));
    EXPECT_TRUE(hasLine(text, "Primitive level: 1 traversals, 30 node visits, 40 primitive tests"));
}

TEST_F(RaytraceStatisticsSummaryTest, given_disabledStatistics_when_merged_then_countersAreClearedWithoutTotals) {
    // 1. Arrange
    RaytraceCounters counters;
    RaytraceStatistics::setEnabled(true);
    counters.recordPrimaryRay();
    RaytraceStatistics::setEnabled(false);

    // Action
    RaytraceStatistics::merge(counters);

    // Assert
    EXPECT_EQ(counters.getPrimaryRays(), 0);
    EXPECT_EQ(RaytraceStatistics::getPrimaryRays(), 0);
}

}
