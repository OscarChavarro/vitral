#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"

// Many small meshes, as an OBJ file split in groups: the top level hierarchy
// must give the hit of the linear loop over the meshes (mesh, triangle,
// point, normal), including meshes sharing an edge.
TEST(TriangleMeshGroupTest, MeshHierarchyHitsMatchLinearLoop) {
    // 1. Arrange
    TriangleMeshGroup linear;
    TriangleMeshGroup accelerated;
    for (int m = 0; m < 60; m++) {
        ArrayList<double> positions;
        ArrayList<int> indexes;
        if (m % 3 == 0) {
            buildGrid(4, positions, indexes);
            for (long int i = 0; i < positions.size(); i += 3) {
                positions.get(i) = positions.get(i) * 0.2 + (m % 6) * 0.3 - 0.9;
                positions.get(i + 1) = positions.get(i + 1) * 0.2 + (m / 6) * 0.2 - 0.9;
            }
        }
        else {
            buildSoup(40, positions, indexes);
        }
        TriangleMesh mesh;
        mesh.getVertexPositions() = positions;
        mesh.getTriangleIndexes() = indexes;
        linear.addMesh(mesh);
        accelerated.addMesh(mesh);
    }
    double preparedBounds[6];

    // Action
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    double* walked = accelerated.getMinMax();
    const BOOLEAN prepared = accelerated.getPreparedMinMax(preparedBounds);

    // Assert
    ASSERT_TRUE(accelerated.getMeshHierarchy() != 0);
    ASSERT_TRUE(linear.getMeshHierarchy() == 0);
    ASSERT_TRUE(prepared);
    for (int i = 0; i < 6; i++) EXPECT_EQ(walked[i], preparedBounds[i]);
    delete [] walked;

    // Action / Assert
    TriangleAccelerationTestRandom random(5);
    int hits = 0;
    for (int k = 0; k < 3000; k++) {
        const Ray ray = randomRay(random, k);
        RayHit hit0;
        RayHit hit1;
        const BOOLEAN found0 = linear.doIntersectionFirstHit(ray, &hit0);
        const BOOLEAN found1 = accelerated.doIntersectionFirstHit(ray, &hit1);
        ASSERT_EQ(found0, found1);
        // The identity of the hit travels in the hit, not in the group
        EXPECT_EQ(hit0.getMeshIndex(), hit1.getMeshIndex());
        EXPECT_EQ(hit0.getTriangleIndex(), hit1.getTriangleIndex());
        EXPECT_EQ(found0 != FALSE, hit0.getMeshIndex() >= 0);
        EXPECT_EQ(found0 != FALSE, hit0.getTriangleIndex() >= 0);
        if (found0) {
            hits++;
            EXPECT_EQ(hit0.getPoint(), hit1.getPoint());
            EXPECT_EQ(hit0.getNormal(), hit1.getNormal());
        }
    }
    EXPECT_GT(hits, 300);

    // Action
    accelerated.addMesh(TriangleMesh());  // drops the top level

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);

    // Action
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::BRUTE_FORCE);

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);
}

VITRAL_TEST_MAIN()
