#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(RaytraceStatisticsTest, CountsHierarchyWork) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildGrid(20, positions, indexes);
    BinnedSahTriangleHierarchy hierarchy;
    hierarchy.build(positions, indexes);
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    double t, u, v;
    int triangle;

    RaytraceStatistics::setEnabled(FALSE);
    RaytraceStatistics::reset();

    // Action
    const BOOLEAN disabledHit = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(disabledHit);
    EXPECT_EQ(0, RaytraceStatistics::getPrimitiveLevelTraversals());

    // Action
    RaytraceStatistics::setEnabled(TRUE);
    const BOOLEAN enabledHit = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(enabledHit);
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
    RaytraceStatistics::setEnabled(FALSE);
    RaytraceStatistics::reset();
}

VITRAL_TEST_MAIN()
