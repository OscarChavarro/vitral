#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Complements `CameraControlGizmoTest`: the place of the gizmo in a viewport,
the regions that are not in the cube, and the gestures and animations that
are interrupted or do nothing.

C++ counterpart of Java's `CameraControlGizmoPlacementTest`.
*/

namespace {

const double EPS = 1.0e-9;

Matrix4x4d rotationOf(const Vector3Dd& front, const Vector3Dd& up)
{
    Matrix4x4d rotation;
    CameraControlGizmo::createCameraRotation(front, up, &rotation);
    return rotation;
}

/// Places the camera at (0, -5, 0), looking at the origin with Z up
void placeCamera(Camera& camera)
{
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.setRotation(rotationOf(Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

MouseEvent mouse(int x, int y)
{
    MouseEvent event;

    event.setX(x);
    event.setY(y);
    event.setButton(MouseEvent::BUTTON1);
    return event;
}

} // namespace

TEST(CameraControlGizmoPlacementTest, given_aWideViewport_when_placed_then_isAtItsUpperRightCorner)
{
    // 1. Arrange
    CameraControlGizmo gizmo;

    // Action
    gizmo.placeInViewport(800, 100, 20, nullptr);

    // Assert
    // (110 pixels, with a margin of 6)
    EXPECT_EQ(gizmo.getSizeInPixels(), 110);
    EXPECT_EQ(gizmo.getHudX(), 800 - 6 - 110);
    EXPECT_EQ(gizmo.getHudY(), 6);
    EXPECT_TRUE(gizmo.containsPixel(684, 6));
    EXPECT_TRUE(gizmo.containsPixel(793, 115));
    EXPECT_FALSE(gizmo.containsPixel(794, 115));
    EXPECT_FALSE(gizmo.containsPixel(793, 116));
}

TEST(CameraControlGizmoPlacementTest, given_aNarrowViewport_when_placed_then_isBelowTheTitle)
{
    // 1. Arrange
    CameraControlGizmo gizmo;

    // Action
    gizmo.placeInViewport(200, 100, 20, nullptr);

    // Assert
    EXPECT_EQ(gizmo.getHudX(), 200 - 6 - 110);
    EXPECT_EQ(gizmo.getHudY(), 20 + 6);
}

TEST(CameraControlGizmoPlacementTest, given_aViewportInAHighResolutionScreen_when_placed_then_usesItsCameraAndTheScale)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Viewport viewport;
    ViewportElementScaler scaler;

    scaler.setScreenResolution(2048, 1536);
    viewport.updatePixelArea(806, 606);
    viewport.setTitleArea(5, 5, 500, 30);
    viewport.setActiveCamera(viewport.getTopCamera());

    // Action
    gizmo.placeInViewport(&viewport, &scaler);

    // Assert
    // (scale of 2; the title ends at the pixel (505, 35))
    EXPECT_EQ(gizmo.getCamera(), viewport.getTopCamera());
    EXPECT_EQ(gizmo.getSizeInPixels(), 220);
    EXPECT_EQ(gizmo.getHudX(), 800 - 12 - 220);
    EXPECT_EQ(gizmo.getHudY(), 12);
    viewport.setTitleArea(5, 5, 560, 30);
    gizmo.placeInViewport(&viewport, &scaler);
    EXPECT_EQ(gizmo.getHudY(), 35 + 12);
}

TEST(CameraControlGizmoPlacementTest, given_aBaseSize_when_placed_then_isUsedAndNotTooSmall)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    ViewportElementScaler scaler;

    // Action
    gizmo.setBaseSizeInPixels(50);
    gizmo.placeInViewport(800, 0, 0, nullptr);
    int size = gizmo.getSizeInPixels();
    gizmo.setBaseSizeInPixels(4);
    gizmo.placeInViewport(800, 0, 0, &scaler);

    // Assert
    EXPECT_EQ(size, 50);
    EXPECT_EQ(gizmo.getBaseSizeInPixels(), 4);
    EXPECT_EQ(gizmo.getSizeInPixels(), 16);
}

TEST(CameraControlGizmoPlacementTest, given_aHiddenGizmo_when_picked_then_nothingIsFound)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;

    placeCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    int x = gizmo.getHudX() + 55;
    int y = gizmo.getHudY() + 55;
    int visibleRegion = gizmo.pickRegion(x, y);

    // Action
    gizmo.setVisible(false);

    // Assert
    EXPECT_EQ(visibleRegion, gizmo.findRegion(0, -1, 0));
    EXPECT_FALSE(gizmo.isVisible());
    EXPECT_FALSE(gizmo.containsPixel(x, y));
    EXPECT_EQ(gizmo.pickRegion(x, y), static_cast<int>(CameraControlGizmo::NO_REGION));
}

TEST(CameraControlGizmoPlacementTest, given_regionsOutOfTheCube_when_described_then_haveTheirOwnKind)
{
    // 1. Arrange
    CameraControlGizmo gizmo;

    // Action / Assert
    EXPECT_EQ(gizmo.findRegion(0, 0, 0), static_cast<int>(CameraControlGizmo::NO_REGION));
    EXPECT_EQ(gizmo.getRegionKind(CameraControlGizmo::NO_REGION), static_cast<int>(CameraControlGizmo::KIND_NONE));
    EXPECT_EQ(gizmo.getRegionKind(27), static_cast<int>(CameraControlGizmo::KIND_NONE));
    EXPECT_EQ(gizmo.getRegionKind(CameraControlGizmo::COMPASS_REGION),
        static_cast<int>(CameraControlGizmo::KIND_COMPASS));
    EXPECT_STREQ(gizmo.regionName(CameraControlGizmo::COMPASS_REGION).c_str(), "Compass");
    EXPECT_STREQ(gizmo.regionName(CameraControlGizmo::NO_REGION).c_str(), "None");
    // Only the faces have a label
    EXPECT_TRUE(gizmo.getFaceLabel(gizmo.findRegion(1, 1, 0)).isEmpty());
}

TEST(CameraControlGizmoPlacementTest, given_everyRegion_when_readingItsComponents_then_theyFindItBack)
{
    // 1. Arrange
    CameraControlGizmo gizmo;

    // Action / Assert
    for ( int region = 0; region < 26; region++ ) {
        int c[3];
        gizmo.getRegionDirectionComponents(region, c);
        EXPECT_EQ(gizmo.findRegion(c[0], c[1], c[2]), region);
        EXPECT_NEAR(gizmo.getRegionDirection(region).distance(Vector3Dd(c[0], c[1], c[2]).normalized()), 0.0, EPS);
    }
}

TEST(CameraControlGizmoPlacementTest, given_theOpacity_when_theGizmoIsInactive_then_itsPartsUseIt)
{
    // 1. Arrange
    CameraControlGizmo gizmo;

    // Action
    gizmo.setInactiveOpacity(0.25);
    double inactive = gizmo.getParts().get(0)->getMaterial()->getOpacity();
    gizmo.setActive(true);
    double active = gizmo.getParts().get(0)->getMaterial()->getOpacity();
    gizmo.setVolatileSelection(0);

    // Assert
    EXPECT_NEAR(gizmo.getInactiveOpacity(), 0.25, 0.0);
    EXPECT_NEAR(inactive, 0.25, EPS);
    EXPECT_NEAR(active, 1.0, EPS);
    EXPECT_NEAR(gizmo.getParts().get(0)->getMaterial()->getDiffuse().distance(gizmo.getHighlightColor()), 0.0, EPS);
}

TEST(CameraControlGizmoPlacementTest, given_aFrontAlongTheUpDirection_when_creatingARotation_then_thereIsNone)
{
    // Action
    Matrix4x4d rotation;
    bool created =
        CameraControlGizmo::createCameraRotation(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, 1), &rotation);

    // Assert
    EXPECT_FALSE(created);
}

TEST(CameraControlGizmoPlacementTest, given_aHoveredGizmo_when_theCursorExits_then_itIsNotActive)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    placeCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseMovedEvent(mouse(gizmo.getHudX() + 55, gizmo.getHudY() + 55));
    bool activeBefore = technique.isActive();

    // Action
    bool changed = technique.processMouseExitedEvent();
    bool changedAgain = technique.processMouseExitedEvent();

    // Assert
    EXPECT_TRUE(activeBefore);
    EXPECT_TRUE(changed);
    EXPECT_FALSE(changedAgain);
    EXPECT_FALSE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(CameraControlGizmo::NO_REGION));
}

TEST(CameraControlGizmoPlacementTest, given_eventsOutOfAGesture_when_processed_then_theCameraIsKept)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    placeCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool pressedOutside = technique.processMousePressedEvent(mouse(5, 300));
    bool dragged = technique.processMouseDraggedEvent(mouse(50, 300));
    bool released = technique.processMouseReleasedEvent(mouse(50, 300));

    // Assert
    EXPECT_FALSE(pressedOutside);
    EXPECT_FALSE(dragged);
    EXPECT_FALSE(released);
    EXPECT_FALSE(technique.isGestureInCourse());
    EXPECT_NEAR(camera.getPosition().distance(Vector3Dd(0, -5, 0)), 0.0, EPS);
}

TEST(CameraControlGizmoPlacementTest, given_aPress_when_theCursorMovesLittle_then_theCameraIsKept)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    placeCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);
    int x = gizmo.getHudX() + 55;
    int y = gizmo.getHudY() + 55;

    // Action
    bool pressed = technique.processMousePressedEvent(mouse(x, y));
    bool moved = technique.processMouseMovedEvent(mouse(5, 300));
    bool exited = technique.processMouseExitedEvent();
    bool dragged = technique.processMouseDraggedEvent(mouse(x + 1, y));

    // Assert
    // (it is not a drag yet, and the gizmo is active until the release)
    EXPECT_TRUE(pressed);
    EXPECT_FALSE(moved);
    EXPECT_FALSE(exited);
    EXPECT_FALSE(dragged);
    EXPECT_TRUE(technique.isGestureInCourse());
    EXPECT_TRUE(technique.isActive());
    EXPECT_NEAR(camera.getPosition().distance(Vector3Dd(0, -5, 0)), 0.0, EPS);
}

TEST(CameraControlGizmoPlacementTest, given_anAnimation_when_cancelled_then_theCameraStaysWhereItIs)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    placeCamera(camera);
    gizmo.setCamera(&camera);
    CameraControlGizmoInteractionTechnique technique(&gizmo);

    // Action
    technique.setAnimationDurationInSeconds(2.0);
    bool started = technique.animateToRegion(gizmo.findRegion(1, 0, 0));
    technique.advanceAnimation(0);
    technique.advanceAnimation(1000000000L);
    Vector3Dd halfway = camera.getPosition();
    technique.cancelAnimation();
    bool advanced = technique.advanceAnimation(2000000000L);

    // Assert
    // From the front to the right side, at the middle of the quarter turn
    EXPECT_EQ(technique.getGizmo(), &gizmo);
    EXPECT_NEAR(technique.getAnimationDurationInSeconds(), 2.0, 0.0);
    EXPECT_TRUE(started);
    EXPECT_NEAR(halfway.distance(Vector3Dd(1, -1, 0).normalized().multiply(5)), 0.0, 1.0e-6);
    EXPECT_FALSE(advanced);
    EXPECT_FALSE(technique.isAnimating());
    EXPECT_NEAR(camera.getPosition().distance(halfway), 0.0, EPS);
}

TEST(CameraControlGizmoPlacementTest, given_noCameraOrRegion_when_animating_then_nothingStarts)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    CameraControlGizmoInteractionTechnique technique(&gizmo);
    Camera camera;

    // Action
    bool withoutCamera = technique.animateToRegion(0);
    placeCamera(camera);
    gizmo.setCamera(&camera);
    bool withoutRegion = technique.animateToRegion(CameraControlGizmo::NO_REGION);
    bool toTheCompass = technique.animateToRegion(CameraControlGizmo::COMPASS_REGION);

    // Assert
    EXPECT_FALSE(withoutCamera);
    EXPECT_FALSE(withoutRegion);
    EXPECT_FALSE(toTheCompass);
    EXPECT_FALSE(technique.isAnimating());
}

TEST(CameraControlGizmoPlacementTest, given_theCurrentRotationAsTarget_when_animated_then_theCameraDoesNotMove)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    CameraControlGizmoAnimation animation(&camera, camera.getRotation(), 1.0);

    // Action
    bool firstStep = animation.advance(0);
    bool halfStep = animation.advance(500000000L);

    // Assert
    EXPECT_EQ(animation.getCamera(), &camera);
    EXPECT_NEAR(animation.getAngle(), 0.0, 0.0);
    EXPECT_TRUE(firstStep);
    EXPECT_TRUE(halfStep);
    EXPECT_TRUE(animation.isRunning());
    EXPECT_NEAR(camera.getPosition().distance(Vector3Dd(0, -5, 0)), 0.0, EPS);
    animation.cancel();
    EXPECT_FALSE(animation.isRunning());
    EXPECT_FALSE(animation.advance(600000000L));
}

TEST(CameraControlGizmoPlacementTest, given_halfTurns_when_animated_then_theyGoAroundTheirAxis)
{
    // 1. Arrange
    const Vector3Dd axes[] = {Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)};

    for ( int i = 0; i < 3; i++ ) {
        Camera camera;
        placeCamera(camera);
        Matrix4x4d start = camera.getRotation();
        Matrix4x4d target = Matrix4x4d().axisRotation(M_PI, axes[i]).multiply(start);
        CameraControlGizmoAnimation animation(&camera, target, 1.0);

        // Action
        animation.advance(0);
        animation.advance(500000000L);
        // The rotation done until the middle of the animation
        Matrix4x4d half = camera.getRotation().multiply(start.transpose());
        animation.advance(1000000000L);
        Matrix4x4d whole = camera.getRotation().multiply(start.transpose());

        // Assert
        EXPECT_NEAR(animation.getAngle(), M_PI, 1.0e-6) << i;
        EXPECT_NEAR(half.multiply(axes[i]).distance(axes[i]), 0.0, 1.0e-6) << i;
        EXPECT_NEAR(half.get(0, 0) + half.get(1, 1) + half.get(2, 2), 1.0, 1.0e-6) << i;
        EXPECT_NEAR(whole.multiply(axes[i]).distance(axes[i]), 0.0, 1.0e-6) << i;
        EXPECT_NEAR(whole.get(0, 0) + whole.get(1, 1) + whole.get(2, 2), -1.0, 1.0e-6) << i;
        EXPECT_FALSE(animation.isRunning()) << i;
    }
}
