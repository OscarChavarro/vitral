#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(GridTriangleHierarchyTest, SoupHitsMatchBruteForceExactly) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildSoup(3000, positions, indexes);
    GridTriangleHierarchy grid;

    // Action / Assert
    expectSameAsBruteForce(grid, positions, indexes, 4000);
    // floor(3000^(1/3) + 1) cells along each axis
    EXPECT_EQ(15, grid.getResolution());
}

TEST(GridTriangleHierarchyTest, SharedEdgeGridHitsMatchBruteForceExactly) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildGrid(40, positions, indexes);
    GridTriangleHierarchy grid;

    // Action / Assert
    expectSameAsBruteForce(grid, positions, indexes, 4000);
}

TEST(GridTriangleHierarchyTest, CopyAnswersAsTheOriginal) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildSoup(500, positions, indexes);
    GridTriangleHierarchy grid;
    grid.build(positions, indexes);

    // Action
    TriangleAccelerationStructure *copied = grid.copy();

    // Assert
    ASSERT_TRUE(copied != 0);
    EXPECT_TRUE(copied->getMethod() == TriangleMeshAccelerationMethod::VOXEL_GRID);
    EXPECT_TRUE(copied->matches((int)(positions.size() / 3), (int)(indexes.size() / 3)));

    // Action / Assert
    TriangleAccelerationTestRandom random(5);
    for (int k = 0; k < 500; k++) {
        const Ray ray = randomRay(random, k);
        double t0 = 0, u0 = 0, v0 = 0, t1 = 0, u1 = 0, v1 = 0;
        int tri0 = -1, tri1 = -1;
        const BOOLEAN hit0 = grid.firstHit(ray, positions, indexes, t0, u0, v0, tri0);
        const BOOLEAN hit1 = copied->firstHit(ray, positions, indexes, t1, u1, v1, tri1);
        ASSERT_EQ(hit0, hit1);
        if (hit0) {
            EXPECT_EQ(tri0, tri1);
            EXPECT_EQ(t0, t1);
        }
    }
    delete copied;
}

TEST(GridTriangleHierarchyTest, EmptyMeshMisses) {
    // 1. Arrange
    ArrayList<double> positions;
    ArrayList<int> indexes;
    GridTriangleHierarchy grid;
    double t = 0, u = 0, v = 0;
    int triangle = -1;

    // Action
    grid.build(positions, indexes);
    const BOOLEAN hit = grid.firstHit(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)),
        positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_FALSE(hit);
    EXPECT_EQ(0, grid.getNodeCount());
}

VITRAL_TEST_MAIN()
