#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"

/**
The frame of a patch: an orthonormal frame whose plane is the one of the patch.
*/
namespace {

const double TOLERANCE = 1.0e-12;

} // namespace

TEST(PatchFrameTest, defaultFrameIsTheOneOfTheWorld) {
    // Arrange
    const PatchFrame frame;

    // Act
    const Vector2Dd p = frame.toPlane(Vector3Dd(3, 4, 5));
    const Vector3Dd q = frame.toSpace(Vector2Dd(3, 4));

    // Assert
    EXPECT_DOUBLE_EQ(3.0, p.x());
    EXPECT_DOUBLE_EQ(4.0, p.y());
    EXPECT_DOUBLE_EQ(3.0, q.x());
    EXPECT_DOUBLE_EQ(4.0, q.y());
    EXPECT_DOUBLE_EQ(0.0, q.z());
}

TEST(PatchFrameTest, frameOfAFaceIsOrthonormalAndKeepsLengths) {
    // Arrange: a tilted triangle
    const Vector3Dd positions[3] = {Vector3Dd(1, 2, 3), Vector3Dd(4, 1, 5), Vector3Dd(2, 6, 4)};
    const PlanarFace face(3, positions);

    // Act
    const PatchFrame frame(face);

    // Assert
    EXPECT_NEAR(1.0, frame.getXAxis().length(), TOLERANCE);
    EXPECT_NEAR(1.0, frame.getYAxis().length(), TOLERANCE);
    EXPECT_NEAR(0.0, frame.getXAxis().dotProduct(frame.getYAxis()), TOLERANCE);
    EXPECT_NEAR(1.0, frame.getXAxis().crossProduct(frame.getYAxis()).dotProduct(face.getNormal()), TOLERANCE);
    EXPECT_NEAR(1.0, frame.getNormal().dotProduct(face.getNormal()), TOLERANCE);
    EXPECT_NEAR(0.0, face.getNormal().dotProduct(frame.getOrigin()) + face.getPlaneConstant(), 1.0e-9);
    for ( int i = 0; i < 3; i++ ) {
        const Vector2Dd p = frame.toPlane(positions[i]);
        const Vector2Dd q = frame.toPlane(positions[(i + 1) % 3]);
        EXPECT_NEAR(0.0, frame.toSpace(p).distance(positions[i]), 1.0e-9);
        EXPECT_NEAR(positions[i].distance(positions[(i + 1) % 3]), q.subtract(p).length(), 1.0e-9);
    }
}
