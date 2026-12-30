#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"

/*
C++ counterpart of Java's `ClipSpaceLineProjectorTest`.
*/
static const double EPS = 1.0e-6;

static void setUpCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(10, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

TEST(ClipSpaceLineProjectorTest, given_segmentInFrontOfTheCamera_when_projected_then_isAdded)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    BOOLEAN added = projector.addSegment(&lines, Vector3Dd(0, 0, 0),
                                      Vector3Dd(0, 0, 1));

    // Assert
    EXPECT_TRUE(added);
    ASSERT_EQ(lines.getNumLines(), 1);
    Vector3Dd* p0 = lines.get2DLinePoint0(0);
    Vector3Dd* p1 = lines.get2DLinePoint1(0);
    // The origin is at the center of the image
    EXPECT_NEAR(p0->x(), 0.0, EPS);
    EXPECT_NEAR(p0->y(), 0.0, EPS);
    EXPECT_GT(p1->y(), 0.0);
    delete p0;
    delete p1;
}

TEST(ClipSpaceLineProjectorTest, given_segmentBehindTheCamera_when_projected_then_isNotAdded)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    BOOLEAN added = projector.addSegment(&lines,
        Matrix4x4d().withTranslation(Vector3Dd(20, 0, 0)),
        Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0));

    // Assert
    EXPECT_FALSE(added);
    EXPECT_EQ(lines.getNumLines(), 0);
}

TEST(ClipSpaceLineProjectorTest, given_points_when_projected_then_onlyVisibleOnesAreAddedAsDegenerateSegments)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    BOOLEAN visible = projector.addPoint(&lines, Vector3Dd(0, 0, 0));
    BOOLEAN hidden = projector.addPoint(&lines, Vector3Dd(20, 0, 0));

    // Assert
    EXPECT_TRUE(visible);
    EXPECT_FALSE(hidden);
    ASSERT_EQ(lines.getNumLines(), 1);
    Vector3Dd* p0 = lines.get2DLinePoint0(0);
    Vector3Dd* p1 = lines.get2DLinePoint1(0);
    EXPECT_LT(p0->distance(*p1), EPS);
    delete p0;
    delete p1;
}

VITRAL_TEST_MAIN()
