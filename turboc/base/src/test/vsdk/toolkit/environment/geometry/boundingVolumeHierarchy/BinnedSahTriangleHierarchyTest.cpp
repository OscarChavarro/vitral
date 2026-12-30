#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static void expectSameAsBruteForce(const ArrayList<double> &positions,
    const ArrayList<int> &indexes, int rayCount)
{
    BinnedSahTriangleHierarchy hierarchy;
    expectSameAsBruteForce(hierarchy, positions, indexes, rayCount);
}

TEST(BinnedSahTriangleHierarchyTest, SoupHitsMatchBruteForceExactly) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildSoup(3000, positions, indexes);

    // Action / Assert
    expectSameAsBruteForce(positions, indexes, 4000);
}

TEST(BinnedSahTriangleHierarchyTest, SharedEdgeGridHitsMatchBruteForceExactly) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildGrid(40, positions, indexes);

    // Action / Assert
    expectSameAsBruteForce(positions, indexes, 4000);
}

TEST(BinnedSahTriangleHierarchyTest, BuildIsDeterministicAndBounded) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    long int i;
    buildSoup(2000, positions, indexes);
    BinnedSahTriangleHierarchy a;
    BinnedSahTriangleHierarchy b;

    // Action
    a.build(positions, indexes);
    b.build(positions, indexes);

    // Assert
    ASSERT_EQ(a.getNodeCount(), b.getNodeCount());
    const ArrayList<int> &orderA = a.getHierarchy().getPrimitiveOrder();
    const ArrayList<int> &orderB = b.getHierarchy().getPrimitiveOrder();
    for (i = 0; i < orderA.size(); i++) {
        EXPECT_EQ(orderA.get(i), orderB.get(i));
    }
    EXPECT_LE(a.getDepth(), BinnedSahHierarchy::MAXIMUM_DEPTH);
    EXPECT_LE(a.getNodeCount(), 2L * 2000 - 1);
    EXPECT_GT(a.getDepth(), 5);
    // Every triangle appears exactly once in the leaves.
    ArrayList<int> seen;
    for (i = 0; i < 2000; i++) seen.add(0);
    const BinnedSahHierarchy &hierarchyA = a.getHierarchy();
    for (i = 0; i < hierarchyA.getNodeCount(); i++) {
        for (int k = 0; k < hierarchyA.getCount((int)i); k++) {
            seen.get(orderA.get(hierarchyA.getLeftOrFirst((int)i) + k))++;
        }
    }
    for (i = 0; i < 2000; i++) EXPECT_EQ(1, seen.get(i));
}

TEST(BinnedSahTriangleHierarchyTest, CoincidentCentroidsStillSplit) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    for (int i = 0; i < 100; i++) {
        addVertex(positions, -1, -1, 0);
        addVertex(positions, 1, -1, 0);
        addVertex(positions, 0, 2, 0);
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
    BinnedSahTriangleHierarchy hierarchy;

    // Action
    double t = 0, u = 0, v = 0;
    int triangle = -1;
    hierarchy.build(positions, indexes);
    const BOOLEAN hit = hierarchy.firstHit(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)),
        positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_GT(hierarchy.getNodeCount(), 1);
    ASSERT_TRUE(hit);
    EXPECT_EQ(0, triangle);  // ties go to the lowest index, as brute force
    EXPECT_DOUBLE_EQ(1.0, t);
}

TEST(BinnedSahTriangleHierarchyTest, EmptyMeshMisses) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    BinnedSahTriangleHierarchy hierarchy;
    double t = 0, u = 0, v = 0;
    int triangle = -1;

    // Action
    hierarchy.build(positions, indexes);
    const BOOLEAN hit = hierarchy.firstHit(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)),
        positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_FALSE(hit);
}

VITRAL_TEST_MAIN()
