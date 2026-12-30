#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Exercises the rendering independent model and rotation estimation of the
reference frame gizmo.

C++ counterpart of Java's `ReferenceFrameGizmoTest`.
*/

namespace {

const double EPS = 1.0e-9;

void assertVector(const Vector3Dd& v, double x, double y, double z)
{
    EXPECT_NEAR(v.x(), x, EPS);
    EXPECT_NEAR(v.y(), y, EPS);
    EXPECT_NEAR(v.z(), z, EPS);
}

} // namespace

TEST(ReferenceFrameGizmoTest, given_newGizmo_when_queried_then_hasDefaultModel)
{
    // Action
    ReferenceFrameGizmo gizmo;

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_EQ(gizmo.getSizeInPixels(), static_cast<int>(ReferenceFrameGizmo::DEFAULT_SIZE_IN_PIXELS));
    EXPECT_STREQ(gizmo.getAxisLabel(ReferenceFrameGizmo::AXIS_X).c_str(), "X");
    EXPECT_STREQ(gizmo.getAxisLabel(ReferenceFrameGizmo::AXIS_Y).c_str(), "Y");
    EXPECT_STREQ(gizmo.getAxisLabel(ReferenceFrameGizmo::AXIS_Z).c_str(), "Z");
    EXPECT_EQ(gizmo.getAxisEnd(ReferenceFrameGizmo::AXIS_Y).y(), gizmo.getAxisLength());
}

TEST(ReferenceFrameGizmoTest, given_notPositiveValues_when_set_then_areIgnored)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;

    // Action
    gizmo.setSizeInPixels(0);
    gizmo.setAxisLength(-1);

    // Assert
    EXPECT_EQ(gizmo.getSizeInPixels(), static_cast<int>(ReferenceFrameGizmo::DEFAULT_SIZE_IN_PIXELS));
    EXPECT_EQ(gizmo.getAxisLength(), ReferenceFrameGizmo::DEFAULT_AXIS_LENGTH);
    EXPECT_THROW(gizmo.getAxisColor(3), java::IllegalArgumentException);
}

TEST(ReferenceFrameGizmoTest, given_identityCameraRotation_when_estimateAxisDirection_then_followsGizmoConvention)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    Matrix4x4d identity = Matrix4x4d::identityMatrix();

    // Action
    Vector3Dd x = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_X, identity);
    Vector3Dd y = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_Y, identity);
    Vector3Dd z = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_Z, identity);

    // Assert
    assertVector(x, 0, 0, -1);
    assertVector(y, -1, 0, 0);
    assertVector(z, 0, 1, 0);
}

TEST(ReferenceFrameGizmoTest, given_rotatedCamera_when_estimateOrientation_then_axesRemainOrthonormal)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    Matrix4x4d cameraRotation = Matrix4x4d().eulerAnglesRotation(
        java::Math::toRadians(35), java::Math::toRadians(-20), 0);

    // Action
    Vector3Dd x = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_X, cameraRotation);
    Vector3Dd y = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_Y, cameraRotation);
    Vector3Dd z = gizmo.estimateAxisDirection(ReferenceFrameGizmo::AXIS_Z, cameraRotation);

    // Assert
    EXPECT_NEAR(x.dotProduct(y), 0, EPS);
    EXPECT_NEAR(y.dotProduct(z), 0, EPS);
    EXPECT_NEAR(x.dotProduct(z), 0, EPS);
    EXPECT_NEAR(x.crossProduct(y).dotProduct(z), 1, EPS);
}

TEST(ReferenceFrameGizmoTest, given_screenResolutions_when_applyScale_then_sizeAndLineWidthFollowThem)
{
    // 1. Arrange
    ReferenceFrameGizmo legacy;
    ReferenceFrameGizmo large;
    ViewportElementScaler legacyScaler;
    ViewportElementScaler largeScaler;
    legacyScaler.setScreenResolution(1024, 768);
    largeScaler.setScreenResolution(2560, 1600);

    // Action
    legacy.applyScale(&legacyScaler);
    large.applyScale(&largeScaler);

    // Assert
    EXPECT_EQ(legacy.getSizeInPixels(), 64);
    EXPECT_NEAR(legacy.getLineWidth(), 1.0, EPS);
    EXPECT_EQ(large.getSizeInPixels(), 128);
    EXPECT_NEAR(large.getLineWidth(), 2.0, EPS);
}

TEST(ReferenceFrameGizmoTest, given_axisAndLineWidth_when_buildAxisStrip_then_isRectangleOfThatWidth)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    gizmo.setSizeInPixels(100);
    gizmo.setLineWidth(4);
    Matrix4x4d identity = Matrix4x4d::identityMatrix();

    // Action
    Vector3Dd strip[4];
    gizmo.buildAxisStrip(ReferenceFrameGizmo::AXIS_Y, identity, strip);

    // Assert
    // 4 pixels of width are 4/50 canonical units (area of 100 pixels covers [-1, 1])
    EXPECT_NEAR(Vector3Dd::distance(strip[0], strip[1]), 0.08, EPS);
    EXPECT_NEAR(Vector3Dd::distance(strip[2], strip[3]), 0.08, EPS);
    EXPECT_NEAR(strip[0].z(), strip[1].z(), EPS);
}

TEST(ReferenceFrameGizmoTest, given_axisPointingToViewer_when_buildAxisStrip_then_isSquareDot)
{
    // 1. Arrange
    // With the identity camera rotation, the Y axis points along -X and Z along +Y
    // (see given_identityCameraRotation...), so X points along -Z: to the viewer
    ReferenceFrameGizmo gizmo;
    gizmo.setSizeInPixels(100);
    gizmo.setLineWidth(4);

    // Action
    Vector3Dd strip[4];
    gizmo.buildAxisStrip(ReferenceFrameGizmo::AXIS_X, Matrix4x4d::identityMatrix(), strip);

    // Assert
    EXPECT_NEAR(Vector3Dd::distance(strip[0], strip[1]), 0.08, EPS);
    EXPECT_NEAR(std::hypot(strip[2].x() - strip[0].x(), strip[2].y() - strip[0].y()), 0.08, EPS);
}
