#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"

static const double EPSILON = 1.0e-12;

// Every parameter is different from its default value
static void customize(Camera &camera) {
    camera.setName("custom");
    camera.setPosition(Vector3Dd(1, 2, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(5, -1, 4));
    camera.setFov(35);
    camera.setOrthogonalZoom(3);
    camera.setNearPlaneDistance(0.5);
    camera.setFarPlaneDistance(50);
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.updateViewportResize(400, 300);
}

static void expectVector(const Vector3Dd &expected, const Vector3Dd &actual) {
    EXPECT_NEAR(0, Vector3Dd::distance(expected, actual), EPSILON);
}

static void expectSameState(const Camera &expected, const Camera &actual) {
    EXPECT_STREQ(expected.getName().c_str(), actual.getName().c_str());
    expectVector(expected.getPosition(), actual.getPosition());
    expectVector(expected.getFocusedPosition(), actual.getFocusedPosition());
    expectVector(expected.getUp(), actual.getUp());
    expectVector(expected.getLeft(), actual.getLeft());
    EXPECT_EQ(expected.getFov(), actual.getFov());
    EXPECT_EQ(expected.getOrthogonalZoom(), actual.getOrthogonalZoom());
    EXPECT_EQ(expected.getNearPlaneDistance(), actual.getNearPlaneDistance());
    EXPECT_EQ(expected.getFarPlaneDistance(), actual.getFarPlaneDistance());
    EXPECT_EQ(expected.getProjectionMode(), actual.getProjectionMode());
    EXPECT_EQ(expected.getViewportXSize(), actual.getViewportXSize());
    EXPECT_EQ(expected.getViewportYSize(), actual.getViewportYSize());
    expectVector(expected.getRightWithScale(), actual.getRightWithScale());
    expectVector(expected.getUpWithScale(), actual.getUpWithScale());
}

// `clone` of Java is the assignment of C++
TEST(CameraStateTest, given_aCamera_when_copied_then_allItsStateIsCopied) {
    // 1. Arrange
    Camera camera;
    customize(camera);
    Camera assigned;

    // Action
    const Camera copy(camera);
    assigned = camera;

    // Assert
    expectSameState(camera, copy);
    expectSameState(camera, assigned);
}

static void change(Camera &camera, int parameter) {
    switch ( parameter ) {
      case 0: camera.setName("other"); break;
      case 1: camera.setPosition(Vector3Dd(7, 7, 7)); break;
      case 2: camera.setFocusedPositionDirect(Vector3Dd(7, 7, 7)); break;
      case 3: camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(7, 7, 7)); break;
      case 4: camera.setUpDirect(Vector3Dd(0, 1, 1)); break;
      case 5: camera.setLeftDirect(Vector3Dd(0, 1, 1)); break;
      case 6: camera.setUpMaintainingOrthogonality(Vector3Dd(0, 1, 1)); break;
      case 7: camera.setFov(10); break;
      case 8: camera.setNearPlaneDistance(2); break;
      case 9: camera.setFarPlaneDistance(20); break;
      case 10: camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE); break;
      case 11: camera.setOrthogonalZoom(2); break;
      case 12: camera.setRotation(Matrix4x4d()); break;
      default: camera.updateViewportResize(10, 10); break;
    }
}

TEST(CameraStateTest, given_aCamera_when_changingAnyParameter_then_itsVersionIncreases) {
    for ( int parameter = 0; parameter < 14; parameter++ ) {
        // 1. Arrange
        Camera camera;
        customize(camera);
        const long version = camera.getModificationVersion();

        // Action
        change(camera, parameter);

        // Assert
        EXPECT_GT(camera.getModificationVersion(), version) << parameter;
    }
}

TEST(CameraStateTest, given_aFocusedPosition_when_setDirectly_then_onlyTheFrontChanges) {
    // 1. Arrange
    Camera camera;
    customize(camera);
    const Vector3Dd up = camera.getUp();
    const Vector3Dd left = camera.getLeft();

    // Action
    camera.setFocusedPositionDirect(Vector3Dd(1, 2, -4));

    // Assert
    expectVector(Vector3Dd(0, 0, -1), camera.getFront());
    expectVector(Vector3Dd(1, 2, -4), camera.getFocusedPosition());
    expectVector(up, camera.getUp());
    expectVector(left, camera.getLeft());
}

TEST(CameraStateTest, given_aRotation_when_set_then_itsColumnsAreTheFrame) {
    // 1. Arrange
    Camera camera;
    const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(0.3, -0.5, 0.7);

    // Action
    camera.setRotation(rotation);
    const Matrix4x4d result = camera.getRotation();

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            EXPECT_NEAR(rotation.get(i, j), result.get(i, j), EPSILON);
        }
    }
    expectVector(rotation.multiply(Vector3Dd(1, 0, 0)), camera.getFront());
}

TEST(CameraStateTest, given_aCamera_when_exportingASnapshot_then_itHasItsState) {
    // 1. Arrange
    Camera camera;
    customize(camera);

    // Action
    CameraSnapshot *snapshot = camera.exportToCameraSnapshot();

    // Assert
    expectVector(camera.getPosition(), snapshot->getEyePosition());
    expectVector(camera.getFront(), snapshot->getFront());
    expectVector(camera.getLeft(), snapshot->getLeft());
    expectVector(camera.getUp(), snapshot->getUp());
    expectVector(camera.getFront().multiply(0.5), snapshot->getDir());
    expectVector(camera.getUpWithScale(), snapshot->getUpWithScale());
    expectVector(camera.getRightWithScale(), snapshot->getRightWithScale());
    EXPECT_EQ((int)Camera::PROJECTION_MODE_ORTHOGONAL, snapshot->getProjectionMode());
    EXPECT_EQ(3, snapshot->getOrthogonalZoom());
    EXPECT_EQ(400, snapshot->getViewportXSize());
    EXPECT_EQ(300, snapshot->getViewportYSize());
    EXPECT_EQ(0.5, snapshot->getNearPlaneDistance());
    EXPECT_EQ(50, snapshot->getFarPlaneDistance());
    delete snapshot;
}

// In C++ the camera is const here, and does not take the viewport as in Java
TEST(CameraStateTest, given_anotherViewport_when_exportingASnapshot_then_theSnapshotHasIt) {
    // 1. Arrange
    Camera camera;
    customize(camera);

    // Action
    CameraSnapshot *snapshot = camera.exportToCameraSnapshot(80, 20);

    // Assert
    EXPECT_EQ(80, snapshot->getViewportXSize());
    EXPECT_EQ(20, snapshot->getViewportYSize());
    EXPECT_NEAR(4, snapshot->getRightWithScale().length() / snapshot->getUpWithScale().length(), EPSILON);
    delete snapshot;
}

TEST(CameraStateTest, given_aSnapshotWithoutClippingPlanes_when_created_then_itHasTheOnesOfANewCamera) {
    // 1. Arrange
    const Camera camera;
    const Vector3Dd any(1, 0, 0);

    // Action
    const CameraSnapshot snapshot(any, any, any, any,
        Camera::PROJECTION_MODE_PERSPECTIVE, 1, 10, 10, any, any, any);

    // Assert
    EXPECT_EQ(camera.getNearPlaneDistance(), snapshot.getNearPlaneDistance());
    EXPECT_EQ(camera.getFarPlaneDistance(), snapshot.getFarPlaneDistance());
}

TEST(CameraStateTest, given_cameras_when_convertingToString_then_theirProjectionIsDescribed) {
    // 1. Arrange
    const Camera perspective;
    Camera orthogonal;
    Camera unknown;
    customize(orthogonal);
    unknown.setProjectionMode(99);

    // Action
    const java::String perspectiveText = perspective.toString();
    const java::String orthogonalText = orthogonal.toString();
    const java::String unknownText = unknown.toString();

    // Assert
    EXPECT_TRUE(perspectiveText.contains("PERSPECTIVE"));
    EXPECT_TRUE(perspectiveText.contains("fov = 60"));
    EXPECT_TRUE(orthogonalText.contains("custom"));
    EXPECT_TRUE(orthogonalText.contains("PARALLEL"));
    EXPECT_TRUE(orthogonalText.contains("Orthogonal zoom = 3"));
    EXPECT_TRUE(unknownText.contains("UNKNOWN Camera projection mode!"));
}
