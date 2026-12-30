#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoLineSegment.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Exercises the size, line width and line geometry of the translate gizmo,
independently of any rendering technology.

C++ counterpart of Java's `TranslateGizmoTest`.
*/

namespace {

const double EPS = 1.0e-6;

Camera createPerspectiveCamera()
{
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

ViewportElementScaler createScaler(int width, int height)
{
    ViewportElementScaler scaler;

    scaler.setScreenResolution(width, height);
    return scaler;
}

} // namespace

TEST(TranslateGizmoTest, given_legacyResolution_when_applyScale_then_keepsDesignedSizeAndWidth)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);

    // Action
    ViewportElementScaler scaler = createScaler(1024, 768);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 100);
    EXPECT_NEAR(gizmo.getLineWidth(), 1.0, EPS);
}

TEST(TranslateGizmoTest, given_highResolution_when_applyScale_then_sizeAndWidthAreDoubled)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);

    // Action
    ViewportElementScaler scaler = createScaler(2560, 1600);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 200);
    EXPECT_NEAR(gizmo.getLineWidth(), 2.0, EPS);
}

TEST(TranslateGizmoTest, given_userChosenBaseSize_when_applyScaleRepeatedly_then_baseSizeIsKept)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);
    ViewportElementScaler scaler = createScaler(2560, 1600);

    // Action
    gizmo.setBaseApparentSizeInPixels(150);
    gizmo.applyScale(&scaler);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getBaseApparentSizeInPixels(), 150);
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 300);
}

TEST(TranslateGizmoTest, given_invalidValues_when_set_then_areIgnored)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);

    // Action
    gizmo.setLineWidth(0);
    gizmo.setLineWidth(-1);
    gizmo.setBaseApparentSizeInPixels(0);

    // Assert
    EXPECT_NEAR(gizmo.getLineWidth(), 1.0, EPS);
    EXPECT_EQ(gizmo.getBaseApparentSizeInPixels(), 100);
}

TEST(TranslateGizmoTest, given_gizmoInView_when_gettingLines_then_axesAndPlaneSegmentsAreGiven)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);

    // Action
    gizmo.setTransformationMatrix(Matrix4x4d());
    java::ArrayList<TranslateGizmoLineSegment> lines = gizmo.getLineSegments();

    // Assert
    // 3 axis shafts and 6 plane handle segments
    ASSERT_EQ((long)lines.size(), 9);
    for ( const TranslateGizmoLineSegment& line : toVector(lines) ) {
        EXPECT_GT(Vector3Dd::distance(line.start(), line.end()), 0.0);
    }
}

TEST(TranslateGizmoTest, given_lineWidthInPixels_when_buildingStrip_then_widthMatchesPixelsAndFacesCamera)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);

    ViewportElementScaler scaler = createScaler(2560, 1600);
    gizmo.applyScale(&scaler);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoLineSegment line = gizmo.getLineSegments().get(0);

    // Action
    Vector3Dd strip[4];
    bool built = gizmo.buildLineStrip(line, strip);

    // Assert
    Vector3Dd across = strip[0].subtract(strip[1]);
    Vector3Dd along = line.end().subtract(line.start()).normalized();
    double pixelsPerUnit = gizmo.getApparentSizeInPixels() / gizmo.getCurrentScale();
    Vector3Dd toEye = camera.getPosition().subtract(line.start());

    ASSERT_TRUE(built);
    EXPECT_NEAR(across.length() * pixelsPerUnit, gizmo.getLineWidth(), EPS);
    EXPECT_NEAR(across.dotProduct(along), 0.0, EPS);
    EXPECT_NEAR(across.normalized().dotProduct(toEye.normalized()), 0.0, EPS);
}

TEST(TranslateGizmoTest, given_zeroLengthLine_when_buildingStrip_then_returnsNull)
{
    // 1. Arrange
    Camera camera = createPerspectiveCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoLineSegment line = gizmo.getLineSegments().get(0);

    // Action
    TranslateGizmoLineSegment degenerate(line.start(), line.start(), line.color());
    Vector3Dd strip[4];
    bool built = gizmo.buildLineStrip(degenerate, strip);

    // Assert
    // (the Java version returns null)
    EXPECT_FALSE(built);
}
