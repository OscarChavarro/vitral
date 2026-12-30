#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"

/**
The box tree of the patches must find what a scan of every patch finds, in
the same order.
*/

TEST(OccluderIndexTest, theQueryFindsTheSamePatchesAsAScan) {
    // Arrange: 60 unit squares spread over a plane, in an order that is not the one of space
    GalerkinTestScene scene;
    for ( int i = 0; i < 60; i++ ) {
        const int k = (i * 37) % 60;
        scene.addFloor(2.0 * (k % 10), 3.0 * (k / 10), 0.1 * k, 1, 0.5, 0);
    }
    scene.buildMeshes();
    const OccluderIndex index(&scene.getMeshes());
    java::ArrayList<int> found;
    java::ArrayList<int> buffer;

    for ( int q = 0; q < 20; q++ ) {
        const Vector3Dd low(1.3 * q - 4.0, 0.9 * q - 2.0, 0.0);
        const Vector3Dd high(low.x() + 5.0, low.y() + 6.0, 4.0);
        const double margin = 0.05 * q;

        // Act
        index.query(low, high, margin, &found, &buffer);

        // Assert
        int n = 0;
        for ( int i = 0; i < 60; i++ ) {
            const AxisAlignedBoundingBox &box = scene.getFaces().getBounds(i);
            const bool meets = box.getMin().x() <= high.x() + margin && box.getMax().x() >= low.x() - margin
                && box.getMin().y() <= high.y() + margin && box.getMax().y() >= low.y() - margin
                && box.getMin().z() <= high.z() + margin && box.getMax().z() >= low.z() - margin;
            if ( meets ) {
                ASSERT_TRUE(n < found.size());
                EXPECT_TRUE(found.get(n) == i);
                n++;
            }
        }
        EXPECT_EQ(n, found.size());
    }
}

TEST(OccluderIndexTest, patchesOfTheSameCentreAreHalved) {
    // Arrange: 20 copies of one square, which no plane separates
    GalerkinTestScene scene;
    for ( int i = 0; i < 20; i++ ) {
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
    }
    scene.buildMeshes();
    const OccluderIndex index(&scene.getMeshes());
    java::ArrayList<int> found;
    java::ArrayList<int> buffer;

    // Act
    index.query(Vector3Dd(0.2, 0.2, -1), Vector3Dd(0.3, 0.3, 1), 0.0, &found, &buffer);

    // Assert
    ASSERT_EQ(20, found.size());
    for ( int i = 0; i < 20; i++ ) {
        EXPECT_TRUE(found.get(i) == i);
    }
}

TEST(OccluderIndexTest, anIndexWithoutPatchesFindsNothing) {
    // Arrange
    GalerkinTestScene scene;
    const OccluderIndex index(&scene.getMeshes());
    java::ArrayList<int> found;
    java::ArrayList<int> buffer;
    found.add(3);

    // Act
    index.query(Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1), 1.0, &found, &buffer);

    // Assert
    EXPECT_EQ(0, found.size());
}
