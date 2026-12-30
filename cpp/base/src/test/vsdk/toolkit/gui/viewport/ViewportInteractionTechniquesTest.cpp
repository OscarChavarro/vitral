#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportInteractionTechniques.h"

/**
Exercises the set of techniques of a viewport: each kind of event must reach
the camera, the quality configuration or the gizmo it is meant for, and only
that one.

C++ counterpart of Java's `ViewportInteractionTechniquesTest`.
*/

namespace {

const double EPS = 1.0e-9;

/// Prepares a camera of 400 x 400 pixels at (5, -6, 4), looking at the origin
void placeCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

KeyEvent key(int keycode, char character)
{
    KeyEvent event;

    event.setKeycode(keycode);
    event.setUnicodeId(character);
    return event;
}

MouseEvent mouseOver(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel = projectToPixel(camera, point);
    MouseEvent event;

    event.setX((int)java::Math::round(pixel.x()));
    event.setY((int)java::Math::round(pixel.y()));
    event.setButton(MouseEvent::BUTTON1);
    event.setModifiers(MouseEvent::BUTTON1_DOWN_MASK);
    return event;
}

} // namespace

TEST(ViewportInteractionTechniquesTest, given_cameraEvents_when_processed_then_theCurrentCameraMoves)
{
    // 1. Arrange
    Camera firstCamera;
    Camera secondCamera;
    RendererConfiguration quality;
    placeCamera(firstCamera);
    placeCamera(secondCamera);
    ViewportInteractionTechniques techniques(&firstCamera, &quality);

    // Action
    bool keyProcessed = techniques.processCameraKeyPressedEvent(key(KeyEvent::KEY_X, 'X'));
    Vector3Dd afterKey = firstCamera.getPosition();
    techniques.setCamera(&secondCamera);
    techniques.processCameraKeyPressedEvent(key(KeyEvent::KEY_Z, 'Z'));

    // Assert
    // (steps of 0.25 along the axis)
    EXPECT_TRUE(keyProcessed);
    EXPECT_NEAR(afterKey.distance(Vector3Dd(5.25, -6, 4)), 0.0, EPS);
    EXPECT_NEAR(firstCamera.getPosition().distance(Vector3Dd(5.25, -6, 4)), 0.0, EPS);
    EXPECT_NEAR(secondCamera.getPosition().distance(Vector3Dd(5, -6, 4.25)), 0.0, EPS);
    EXPECT_EQ(techniques.getCameraController()->getCamera(), &secondCamera);
}

TEST(ViewportInteractionTechniquesTest, given_cameraMouseEvents_when_dragged_then_theCameraTurnsInPlace)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    MouseEvent event;
    MouseEvent wheel;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    Vector3Dd front = camera.getFront();
    double fov = camera.getFov();

    event.setX(100);
    event.setY(100);
    event.setModifiers(MouseEvent::BUTTON1_DOWN_MASK);
    wheel.setClicks(1);

    // Action
    bool changedBeforeTheDrag = techniques.processCameraMouseMovedEvent(event) ||
        techniques.processCameraMousePressedEvent(event) ||
        techniques.processCameraKeyReleasedEvent(key(KeyEvent::KEY_X, 'X'));
    event.setX(104);
    bool dragged = techniques.processCameraMouseDraggedEvent(event);
    camera.updateVectors();
    bool changedAfterTheDrag = techniques.processCameraMouseReleasedEvent(event) ||
        techniques.processCameraMouseClickedEvent(event);
    bool wheelProcessed = techniques.processCameraMouseWheelEvent(wheel);

    // Assert
    // (0.01 radians per pixel)
    EXPECT_FALSE(changedBeforeTheDrag);
    EXPECT_TRUE(dragged);
    EXPECT_FALSE(changedAfterTheDrag);
    EXPECT_NEAR(camera.getFront().dotProduct(front), std::cos(0.04), 1.0e-6);
    EXPECT_NEAR(camera.getPosition().distance(Vector3Dd(5, -6, 4)), 0.0, EPS);
    EXPECT_TRUE(wheelProcessed);
    EXPECT_GT(std::fabs(camera.getFov() - fov), EPS);
}

TEST(ViewportInteractionTechniquesTest, given_qualityKeys_when_processed_then_theCurrentConfigurationChanges)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration first;
    RendererConfiguration second;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &first);
    bool wires = first.isWiresSet();

    // Action
    bool processed = techniques.processQualityKeyPressedEvent(key(KeyEvent::KEY_F2, '\0'));
    techniques.setRendererConfiguration(&second);
    techniques.getQualityController()->processKeyPressedEvent(key(KeyEvent::KEY_F3, '\0'));

    // Assert
    EXPECT_TRUE(processed);
    EXPECT_EQ(first.isWiresSet(), !wires);
    EXPECT_EQ(second.isWiresSet(), wires);
    EXPECT_NE(second.isSurfacesSet(), first.isSurfacesSet());
}

TEST(ViewportInteractionTechniquesTest, given_theTranslationTechnique_when_draggingTheXAxis_then_onlyTheTranslationGizmoMoves)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    Viewport viewport;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    TranslateGizmo* gizmo = techniques.getTranslationGizmo();
    gizmo->setTransformationMatrix(Matrix4x4d());
    techniques.getScaleGizmo()->setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    double length = 0.55 * gizmo->getCurrentScale();
    MouseEvent start = mouseOver(camera, Vector3Dd(length, 0, 0));
    MouseEvent end = mouseOver(camera, Vector3Dd(length + 1.0, 0, 0));

    // Action
    techniques.setTranslationCursorWrapEnabled(false);
    techniques.processTranslationMouseMovedEvent(start);
    bool active = techniques.getTranslationTechnique()->isActive();
    bool pressChanged = techniques.processTranslationMousePressedEvent(start, &viewport);
    Viewport* dragViewport = techniques.getTranslationDragViewport();
    bool dragged = techniques.processTranslationMouseDraggedEvent(end);
    techniques.processTranslationMouseReleasedEvent(end);

    // Assert
    EXPECT_TRUE(active);
    EXPECT_FALSE(pressChanged);
    EXPECT_EQ(dragViewport, &viewport);
    EXPECT_TRUE(dragged);
    // (pixels are rounded: the camera is at 9 units)
    EXPECT_NEAR(gizmo->getPosition().x(), 1.0, 0.05);
    EXPECT_NEAR(gizmo->getPosition().y(), 0.0, EPS);
    EXPECT_NEAR(gizmo->getPosition().z(), 0.0, EPS);
    EXPECT_NEAR(techniques.getTranslationInputGizmo()->getValue(0), gizmo->getPosition().x(), EPS);
    EXPECT_EQ(techniques.getTranslationDragViewport(), nullptr);
    EXPECT_FALSE(techniques.consumeTranslationCursorWarp(&warp));
    EXPECT_NEAR(techniques.getScaleGizmo()->getPosition().length(), 0.0, EPS);
    EXPECT_NEAR(camera.getPosition().distance(Vector3Dd(5, -6, 4)), 0.0, EPS);
}

TEST(ViewportInteractionTechniquesTest, given_theTranslationTechnique_when_clickedOrTyped_then_theAxisAndThePositionChange)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    TranslateGizmo* gizmo = techniques.getTranslationGizmo();
    gizmo->setTransformationMatrix(Matrix4x4d());
    MouseEvent overZ = mouseOver(camera, Vector3Dd(0, 0, 0.55 * gizmo->getCurrentScale()));

    // Action
    techniques.processTranslationMouseMovedEvent(overZ);
    techniques.processTranslationMousePressedEvent(overZ);
    techniques.processTranslationMouseClickedEvent(overZ);
    bool typed = techniques.processTranslationKeyPressedEvent(key(KeyEvent::KEY_Y, 'Y'));

    // Assert
    EXPECT_EQ(gizmo->getPersistentSelection(), static_cast<int>(TranslateGizmo::Z_AXIS_GROUP));
    EXPECT_TRUE(typed);
    EXPECT_GT(gizmo->getPosition().y(), 0.0);
    EXPECT_NEAR(gizmo->getPosition().x(), 0.0, EPS);
    EXPECT_TRUE(techniques.isTranslationInputGizmoKey(key(KeyEvent::KEY_NONE, '7')));
    EXPECT_FALSE(techniques.isTranslationInputGizmoKey(key(KeyEvent::KEY_q, 'q')));
}

TEST(ViewportInteractionTechniquesTest, given_theRotationTechnique_when_draggingARing_then_turnsAroundItsAxis)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    Viewport viewport;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    RotateGizmo* gizmo = techniques.getRotateGizmo();
    gizmo->setTransformationMatrix(Matrix4x4d());
    double radius = gizmo->getRingRadius();
    // Over the ring of the z axis, on the side seen by the camera
    MouseEvent start = mouseOver(camera, Vector3Dd(radius * std::cos(-0.3), radius * std::sin(-0.3), 0));
    MouseEvent end = mouseOver(camera, Vector3Dd(radius * std::cos(-0.7), radius * std::sin(-0.7), 0));

    // Action
    techniques.processRotationMouseMovedEvent(start);
    bool active = techniques.getRotationTechnique()->isActive();
    bool pressChanged = techniques.processRotationMousePressedEvent(start, &viewport);
    Viewport* dragViewport = techniques.getRotationDragViewport();
    bool dragged = techniques.processRotationMouseDraggedEvent(end);
    techniques.processRotationMouseReleasedEvent(end);
    techniques.processRotationMouseClickedEvent(end);
    Matrix4x4d m = gizmo->getTransformationMatrix();

    // Assert
    EXPECT_TRUE(active);
    EXPECT_FALSE(pressChanged);
    EXPECT_EQ(dragViewport, &viewport);
    EXPECT_TRUE(dragged);
    EXPECT_EQ(techniques.getRotationDragViewport(), nullptr);
    EXPECT_EQ(gizmo->getPersistentSelection(), static_cast<int>(RotateGizmo::Z_RING_GROUP));
    // The z axis is kept, and the others turn
    EXPECT_NEAR(m.get(2, 2), 1.0, EPS);
    EXPECT_GT(std::fabs(m.get(1, 0)), 0.1);
}

TEST(ViewportInteractionTechniquesTest, given_theRotationTechnique_when_typingAnAngle_then_itsInputGizmoIsUsed)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    techniques.getRotateGizmo()->setTransformationMatrix(Matrix4x4d());
    MouseEvent outside;

    // Action
    techniques.processRotationMousePressedEvent(outside);
    techniques.processRotateKeyPressedEvent(key(KeyEvent::KEY_NONE, '9'));
    techniques.processRotateKeyPressedEvent(key(KeyEvent::KEY_NONE, '0'));
    bool committed = techniques.processRotateKeyPressedEvent(key(KeyEvent::KEY_ENTER, '\0'));
    Matrix4x4d m = techniques.getRotateGizmo()->getTransformationMatrix();

    // Assert
    // (90 degrees around the x axis turns y into z)
    EXPECT_TRUE(techniques.isRotationInputGizmoKey(key(KeyEvent::KEY_NONE, '9')));
    EXPECT_TRUE(committed);
    EXPECT_NEAR(techniques.getRotationInputGizmo()->getValue(0), 90.0, 1.0e-6);
    EXPECT_NEAR(m.get(0, 0), 1.0, EPS);
    EXPECT_NEAR(std::fabs(m.get(2, 1)), 1.0, EPS);
}

TEST(ViewportInteractionTechniquesTest, given_theScaleTechnique_when_draggingTheXAxis_then_onlyThatFactorGrows)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    Viewport viewport;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    ScaleGizmo* gizmo = techniques.getScaleGizmo();
    gizmo->setTransformationMatrix(Matrix4x4d());
    MouseEvent start = mouseOver(camera, gizmo->getTipPosition(0));
    MouseEvent end = mouseOver(camera, gizmo->getTipPosition(0).multiply(1.5));

    // Action
    techniques.processScaleMouseMovedEvent(start);
    bool active = techniques.getScaleTechnique()->isActive();
    bool pressChanged = techniques.processScaleMousePressedEvent(start, &viewport);
    Viewport* dragViewport = techniques.getScaleDragViewport();
    bool dragged = techniques.processScaleMouseDraggedEvent(end);
    techniques.processScaleMouseReleasedEvent(end);
    techniques.processScaleMouseClickedEvent(end);

    // Assert
    EXPECT_TRUE(active);
    EXPECT_FALSE(pressChanged);
    EXPECT_EQ(dragViewport, &viewport);
    EXPECT_TRUE(dragged);
    EXPECT_EQ(techniques.getScaleDragViewport(), nullptr);
    EXPECT_GT(techniques.getScaleInputGizmo()->getValue(0), techniques.getScaleInputGizmo()->getValue(1) * 1.2);
    EXPECT_NEAR(techniques.getScaleInputGizmo()->getValue(1), techniques.getScaleInputGizmo()->getValue(2), EPS);
}

TEST(ViewportInteractionTechniquesTest, given_theScaleTechnique_when_typingAFactor_then_itsInputGizmoIsUsed)
{
    // 1. Arrange
    Camera camera;
    RendererConfiguration quality;
    placeCamera(camera);
    ViewportInteractionTechniques techniques(&camera, &quality);
    techniques.getScaleGizmo()->setTransformationMatrix(Matrix4x4d());
    MouseEvent outside;

    // Action
    techniques.processScaleMousePressedEvent(outside);
    bool isInputKey = techniques.isScaleInputGizmoKey(key(KeyEvent::KEY_NONE, '3'));
    techniques.processScaleKeyPressedEvent(key(KeyEvent::KEY_NONE, '3'));

    // Assert
    EXPECT_TRUE(isInputKey);
    EXPECT_NEAR(techniques.getScaleInputGizmo()->getValuesWithEdits().get(0), 3.0, EPS);
}
