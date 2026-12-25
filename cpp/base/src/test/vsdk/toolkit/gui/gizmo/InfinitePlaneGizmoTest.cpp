#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/RuntimeException.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"

/**
Exercises the state of an `InfinitePlaneGizmo` and the frame that represents
its plane, which covers an eighth of the area seen by the camera.

C++ counterpart of Java's `InfinitePlaneGizmoTest`.
*/

namespace {

const double EPS = 1.0e-9;

/// Camera at (0, -5, 0) looking along +Y, that sees a square of 8 x 8
void prepareOrthogonalCamera(Camera& camera)
{
    camera.updateViewportResize(400, 400);
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setOrthogonalZoom(0.25);
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.updateVectors();
}

/**
Checks that the frame of the gizmo is a square of the given side, centered
at the point and contained in the plane.
*/
void expectSquareFrame(const InfinitePlaneGizmo& gizmo, Camera& camera, double side)
{
    Vector3Dd corners[4];
    ASSERT_TRUE(gizmo.buildFrameCorners(&camera, corners));
    Vector3Dd center(0, 0, 0);

    for ( int i = 0; i < 4; i++ ) {
        Vector3Dd edge = corners[(i + 1) % 4].subtract(corners[i]);
        Vector3Dd nextEdge = corners[(i + 2) % 4].subtract(corners[(i + 1) % 4]);

        center = center.add(corners[i].multiply(0.25));
        EXPECT_NEAR(edge.length(), side, 1.0e-6);
        EXPECT_NEAR(edge.dotProduct(nextEdge), 0.0, 1.0e-6);
        EXPECT_NEAR(corners[i].subtract(gizmo.getPoint()).dotProduct(gizmo.getNormal()), 0.0, 1.0e-6);
    }
    EXPECT_NEAR(center.distance(gizmo.getPoint()), 0.0, 1.0e-6);
}

} // namespace

TEST(InfinitePlaneGizmoTest, given_aNewGizmo_when_reading_then_isTheVisibleGroundPlane)
{
    // Action
    InfinitePlaneGizmo gizmo;

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_NEAR(gizmo.getPoint().length(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getNormal().distance(Vector3Dd(0, 0, 1)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPlane().getNormal().normalized().distance(Vector3Dd(0, 0, 1)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getFrameColor().distance(InfinitePlaneGizmo::DEFAULT_FRAME_COLOR), 0.0, EPS);
    EXPECT_NEAR(gizmo.getDisableAfterElapsedSeconds(), 2.0, EPS);
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
}

TEST(InfinitePlaneGizmoTest, given_aPlane_when_set_then_isAppliedWhenTheSnapshotIsAcquired)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;

    gizmo.setVisible(false);

    // Action
    gizmo.setPlane(Vector3Dd(1, 2, 3), Vector3Dd(0, 4, 0));
    Vector3Dd pointBefore = gizmo.getPoint();
    InfinitePlaneGizmo::PlaneSnapshot* snapshot = gizmo.acquireSnapshot();
    bool acquired = snapshot != nullptr;

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_NEAR(pointBefore.length(), 0.0, EPS);
    EXPECT_TRUE(acquired);
    EXPECT_NEAR(gizmo.getPoint().distance(Vector3Dd(1, 2, 3)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getNormal().distance(Vector3Dd(0, 1, 0)), 0.0, EPS);
    // The point is in the plane, and the origin is not
    EXPECT_EQ(gizmo.getPlane().doContainmentTest(Vector3Dd(7, 2, 8), EPS), 0);
    EXPECT_NE(gizmo.getPlane().doContainmentTest(Vector3Dd(0, 0, 0), EPS), 0);
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
    delete snapshot;
}

TEST(InfinitePlaneGizmoTest, given_aZeroNormal_when_set_then_isIgnored)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;
    InfinitePlane plane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0));

    // Action
    gizmo.setPlane(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 0));
    gizmo.setPlane(plane, Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 0));

    // Assert
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
}

TEST(InfinitePlaneGizmoTest, given_aZeroNormal_when_creatingASnapshot_then_isRejected)
{
    // 1. Arrange
    InfinitePlane plane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0));
    Vector3Dd zero(0, 0, 0);

    // Action / Assert
    EXPECT_THROW(InfinitePlaneGizmo::PlaneSnapshot(plane, zero, zero), java::RuntimeException);
}

TEST(InfinitePlaneGizmoTest, given_recentData_when_updated_then_theGizmoIsStillVisible)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;

    gizmo.setDisableAfterElapsedSeconds(3600.0);
    gizmo.setPlane(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0));

    // Action
    gizmo.update();

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_NEAR(gizmo.getDisableAfterElapsedSeconds(), 3600.0, 0.0);
    EXPECT_EQ(gizmo.getPreviousDataTime(), gizmo.getLastDataTime());
}

TEST(InfinitePlaneGizmoTest, given_anOrthogonalCamera_when_buildingTheFrame_then_itsAreaGrowsWithTheTilt)
{
    // 1. Arrange
    Camera camera;
    InfinitePlaneGizmo gizmo;

    prepareOrthogonalCamera(camera);

    // Action / Assert
    // Facing the camera: an eighth of 8 x 8
    gizmo.setPlane(Vector3Dd(1, 0, 2), Vector3Dd(0, -1, 0));
    delete gizmo.acquireSnapshot();
    expectSquareFrame(gizmo, camera, std::sqrt(8.0));
    // At 60 degrees, the double
    gizmo.setPlane(Vector3Dd(1, 0, 2), Vector3Dd(std::sin(M_PI / 3), -std::cos(M_PI / 3), 0));
    delete gizmo.acquireSnapshot();
    expectSquareFrame(gizmo, camera, 4.0);
    // Edge on, limited to ten times the area
    gizmo.setPlane(Vector3Dd(1, 0, 2), Vector3Dd(0, 0, 1));
    delete gizmo.acquireSnapshot();
    expectSquareFrame(gizmo, camera, std::sqrt(80.0));
}

TEST(InfinitePlaneGizmoTest, given_aPerspectiveCamera_when_buildingTheFrame_then_itFollowsTheDepth)
{
    // 1. Arrange
    Camera camera;
    InfinitePlaneGizmo gizmo;

    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.setFov(90.0);

    // Action
    gizmo.setPlane(Vector3Dd(0, 0, 0), Vector3Dd(0, -1, 0));
    delete gizmo.acquireSnapshot();

    // Assert
    // (at a distance of 5 a field of view of 90 degrees sees 10 x 10)
    expectSquareFrame(gizmo, camera, 10.0 * std::sqrt(0.125));
}

TEST(InfinitePlaneGizmoTest, given_noCamera_when_buildingTheFrame_then_thereIsNone)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;

    // Action
    Vector3Dd corners[4];
    bool built = gizmo.buildFrameCorners(nullptr, corners);

    // Assert
    EXPECT_FALSE(built);
}

TEST(InfinitePlaneGizmoTest, given_aFrameColor_when_set_then_isKept)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;

    // Action
    gizmo.setFrameColor(ColorRgb(0.25, 0.5, 0.75));

    // Assert
    EXPECT_NEAR(gizmo.getFrameColor().distance(ColorRgb(0.25, 0.5, 0.75)), 0.0, EPS);
}

/// C++ only: snapshots can be created without data
TEST(InfinitePlaneGizmoTest, given_aDefaultSnapshot_when_reading_then_isTheGroundPlane)
{
    // Action
    InfinitePlaneGizmo::PlaneSnapshot snapshot;

    // Assert
    EXPECT_TRUE(snapshot.getPoint().equals(Vector3Dd(0, 0, 0)));
    EXPECT_TRUE(snapshot.getNormal().equals(Vector3Dd(0, 0, 1)));
    EXPECT_EQ(snapshot.getPlane().doContainmentTest(Vector3Dd(5, 6, 0), EPS), 0);
}
