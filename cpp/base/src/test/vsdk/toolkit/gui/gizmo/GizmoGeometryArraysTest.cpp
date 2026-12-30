#include <gtest/gtest.h>

#include <vector>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/GizmoVertexArrayBuilder.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.h"

/**
Exercises the geometry shared by the renderers of the gizmos: the arrays of
vertex attributes, the plane quads and the size of the light billboards.

C++ counterpart of Java's `GizmoGeometryArraysTest`.
*/

TEST(GizmoGeometryArraysTest, given_points_when_packed_then_eachOneTakesThreeFloats)
{
    // 1. Arrange
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(1, 2, 3));
    points.add(Vector3Dd(-4, 5.5, 6));

    // Action
    std::vector<float> positions = toVector(GizmoVertexArrayBuilder::buildPositions(points));

    // Assert
    EXPECT_EQ(positions, std::vector<float>({1, 2, 3, -4, 5.5f, 6}));
}

TEST(GizmoGeometryArraysTest, given_aColor_when_packed_then_isRepeatedForEachVertex)
{
    // 1. Arrange
    ColorRgb color(0.25, 0.5, 0.75);

    // Action
    std::vector<float> opaque = toVector(GizmoVertexArrayBuilder::buildRgbColors(2, color));
    std::vector<float> transparent =
        toVector(GizmoVertexArrayBuilder::buildRgbaColors(2, color, 0.125));

    // Assert
    EXPECT_EQ(opaque, std::vector<float>({0.25f, 0.5f, 0.75f, 0.25f, 0.5f, 0.75f}));
    EXPECT_EQ(transparent,
        std::vector<float>({0.25f, 0.5f, 0.75f, 0.125f, 0.25f, 0.5f, 0.75f, 0.125f}));
}

TEST(GizmoGeometryArraysTest, given_aFrame_when_buildingAPlaneQuad_then_isAStripCenteredInIt)
{
    // 1. Arrange
    Matrix4x4d local = Matrix4x4d().withTranslation(Vector3Dd(10, 20, 30));
    const Vector3Dd expected[] = {
        Vector3Dd(9, 17, 30), Vector3Dd(11, 17, 30),
        Vector3Dd(9, 23, 30), Vector3Dd(11, 23, 30)
    };

    // Action
    std::vector<Vector3Dd> quad = toVector(GizmoSolidTessellator::buildPlaneQuad(local, 2, 6));

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_NEAR(quad[i].distance(expected[i]), 0.0, 1.0e-9) << i;
    }
}

TEST(GizmoGeometryArraysTest, given_anOrthogonalCamera_when_sizingALightBillboard_then_dependsOnlyOnTheZoom)
{
    // 1. Arrange
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setOrthogonalZoom(0.25);

    // Action
    double near = LightGizmoOmniBillboard::calculateWorldHalfSize(&camera, Vector3Dd(0, 0, 0), 600, 400);
    double far = LightGizmoOmniBillboard::calculateWorldHalfSize(&camera, Vector3Dd(0, 500, 0), 600, 400);

    // Assert
    // The billboard takes 5% of the 400 pixels that show 8 units
    EXPECT_NEAR(near, 0.05 * 8 / 2, 1.0e-9);
    EXPECT_NEAR(far, near, 1.0e-9);
}
