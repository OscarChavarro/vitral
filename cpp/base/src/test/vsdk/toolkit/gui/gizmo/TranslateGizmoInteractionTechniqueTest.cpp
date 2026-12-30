#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"

/**
Exercises the processing of mouse and keyboard events over a translate gizmo,
independently of any rendering technology.

C++ counterpart of Java's `TranslateGizmoInteractionTechniqueTest`.
*/

namespace {

const double EPS = 1.0e-6;

Camera createCamera()
{
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

MouseEvent mouseEvent(int x, int y)
{
    MouseEvent event;

    event.setX(x);
    event.setY(y);
    return event;
}

MouseEvent mouseEventAt(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel = projectToPixel(camera, point);

    return mouseEvent((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

/// Viewport of 400 x 400: borders take 6 pixels of the container
void resizeTo400x400(Viewport& viewport)
{
    viewport.updatePixelArea(406, 406);
}

/**
Creates a technique with the Y axis handle of the gizmo selected, so a
drag over it moves the gizmo.
*/
TranslateGizmoInteractionTechnique createTechniqueWithYAxisSelected(Camera& camera, TranslateGizmo& gizmo)
{
    TranslateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd onYAxis(0, gizmo.getCurrentScale()*0.55, 0);

    technique.processMouseClickedEvent(mouseEventAt(camera, onYAxis));
    return technique;
}

KeyEvent keyEvent(char unicode)
{
    KeyEvent event;

    event.setUnicodeId(unicode);
    return event;
}

KeyEvent keyCode(int keycode)
{
    KeyEvent event;

    event.setKeycode(keycode);
    return event;
}

} // namespace

TEST(TranslateGizmoInteractionTechniqueTest, given_upperCaseXKey_when_keyPressed_then_gizmoMovesForwardInX)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processKeyPressedEvent(keyEvent('X'));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getPosition().x(), 0.1, EPS);
    EXPECT_NEAR(gizmo.getPosition().y(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), 0.0, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_lowerCaseZKey_when_keyPressed_then_gizmoMovesBackwardInZ)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processKeyPressedEvent(keyEvent('z'));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getPosition().z(), -0.1, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_unrelatedKey_when_keyPressed_then_gizmoDoesNotChange)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processKeyPressedEvent(keyEvent('q'));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_NEAR(gizmo.getPosition().length(), 0.0, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_cursorOverYAxis_when_mouseClicked_then_yAxisGroupIsSelected)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd onYAxis(0, gizmo.getCurrentScale()*0.55, 0);

    // Action
    bool changed = technique.processMouseClickedEvent(mouseEventAt(camera, onYAxis));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(TranslateGizmo::Y_AXIS_GROUP));
    EXPECT_TRUE(technique.isActive());
}

TEST(TranslateGizmoInteractionTechniqueTest, given_cursorOutsideGizmo_when_mouseMoved_then_isNotActive)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    technique.processMouseMovedEvent(mouseEvent(2, 2));

    // Assert
    EXPECT_FALSE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(TranslateGizmo::NULL_GROUP));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_xAxisSelected_when_mouseDragged_then_gizmoMovesOnlyAlongX)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd start(0.5, 0, 0);
    Vector3Dd end(1.5, 0, 0);

    // Action
    technique.processMousePressedEvent(mouseEventAt(camera, start));
    bool changed = technique.processMouseDraggedEvent(mouseEventAt(camera, end));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getPosition().x(), 1.0, 0.05);
    EXPECT_NEAR(gizmo.getPosition().y(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), 0.0, EPS);
    EXPECT_FALSE(gizmo.isSelectedResizing());
}

TEST(TranslateGizmoInteractionTechniqueTest, given_xAxisDrag_when_cursorSweepsHorizontallyWithRepeatedSamples_then_movementIsSmooth)
{
    // 1. Arrange
    // Regression of the plane flip-flop that depended on the
    // last cursor delta (repeated samples or leftward moves jumped)
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd start(0.5, 0, 0);
    MouseEvent startEvent = mouseEventAt(camera, start);
    const int sweep[] = {0, 1, 1, 0, 2, 0, 0, 1, -1, -1, 0, -2, 1, 1, 0, 3, 3, 0};

    technique.processMousePressedEvent(startEvent);

    int x = startEvent.getX();
    double previousX = gizmo.getPosition().x();
    double maxStep = 0;

    for ( int delta : sweep ) {
        // Action
        x += delta;
        technique.processMouseDraggedEvent(mouseEvent(x, startEvent.getY()));
        double currentX = gizmo.getPosition().x();

        // Assert
        EXPECT_FALSE(java::Double::isNaN(currentX));
        if ( delta == 0 ) {
            EXPECT_NEAR(currentX, previousX, EPS);
        }
        maxStep = java::Math::max(maxStep, java::Math::abs(currentX - previousX));
        previousX = currentX;
    }

    // Assert
    // A step of at most 3 pixels is a small displacement
    EXPECT_LT(maxStep, 0.2);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_mouseReleased_when_processed_then_resizingIsRestored)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    gizmo.setSelectedResizing(false);

    // Action
    bool changed = technique.processMouseReleasedEvent(mouseEvent(10, 10));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_TRUE(gizmo.isSelectedResizing());
}

TEST(TranslateGizmoInteractionTechniqueTest, given_handleSelected_when_pressedInViewport_then_gestureBelongsToThatViewport)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    Viewport viewport;
    resizeTo400x400(viewport);

    // Action
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Assert
    EXPECT_EQ(technique.getDragViewport(), &viewport);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_noHandleSelected_when_pressedInViewport_then_thereIsNoGesture)
{
    // 1. Arrange
    // (a new gizmo has the X axis persistently selected)
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    gizmo.setPersistentSelection(TranslateGizmo::NULL_GROUP);
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Assert
    EXPECT_EQ(technique.getDragViewport(), nullptr);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_gesture_when_released_then_gestureEnds)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Action
    technique.processMouseReleasedEvent(mouseEvent(200, 200));

    // Assert
    EXPECT_EQ(technique.getDragViewport(), nullptr);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_wrapEnabled_when_cursorLeavesThroughTop_then_warpsToBottomSide)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Action
    technique.processMouseDraggedEvent(mouseEvent(200, -10));

    // Assert
    ASSERT_TRUE(technique.consumeCursorWarp(&warp));
    EXPECT_EQ(warp.x(), 200);
    EXPECT_EQ(warp.y(), 390);
    EXPECT_FALSE(technique.consumeCursorWarp(&warp));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_wrapEnabled_when_cursorLeavesThroughRightAndBottom_then_warpsAroundBothAxes)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Action
    technique.processMouseDraggedEvent(mouseEvent(410, 450));

    // Assert
    ASSERT_TRUE(technique.consumeCursorWarp(&warp));
    EXPECT_EQ(warp.x(), 10);
    EXPECT_EQ(warp.y(), 50);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_wrapDisabled_when_cursorLeavesViewport_then_noWarpIsRequested)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    // Action
    technique.processMouseDraggedEvent(mouseEvent(200, -50));

    // Assert
    EXPECT_FALSE(technique.consumeCursorWarp(&warp));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_cursorWrapped_when_itArrivesAtNewPlace_then_movementIsContinuous)
{
    // 1. Arrange
    // The reference is a drag without confinement, so the cursor
    // just goes out of the viewport
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);

    TranslateGizmo referenceGizmo(&camera);
    referenceGizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique reference =
        createTechniqueWithYAxisSelected(camera, referenceGizmo);
    reference.processMousePressedEvent(mouseEvent(200, 200));

    // Action
    technique.processMouseDraggedEvent(mouseEvent(200, -5));
    technique.processMouseDraggedEvent(mouseEvent(200, 395));
    technique.processMouseDraggedEvent(mouseEvent(200, 385));
    reference.processMouseDraggedEvent(mouseEvent(200, -15));

    // Assert
    EXPECT_NEAR(gizmo.getPosition().x(), referenceGizmo.getPosition().x(), EPS);
    EXPECT_NEAR(gizmo.getPosition().y(), referenceGizmo.getPosition().y(), EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), referenceGizmo.getPosition().z(), EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_warpRequested_when_oldEventsArrive_then_theyAreIgnoredAndNoSecondWarpHappens)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);
    technique.processMouseDraggedEvent(mouseEvent(200, -5));
    technique.consumeCursorWarp(&warp);
    Vector3Dd positionBefore = gizmo.getPosition();

    // Action
    // Events sent by the system before the cursor is placed
    bool changed = technique.processMouseDraggedEvent(mouseEvent(200, -30));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_FALSE(technique.consumeCursorWarp(&warp));
    EXPECT_TRUE(gizmo.getPosition().equals(positionBefore));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_warpNeverHappens_when_manyOldEventsArrive_then_gestureContinuesWithoutWrapping)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);
    technique.processMouseDraggedEvent(mouseEvent(200, -5));
    technique.consumeCursorWarp(&warp);
    Vector3Dd positionAtExit = gizmo.getPosition();

    // Action
    // The cursor stays out of the viewport (no one placed it)
    for ( int i = 0; i < 25; i++ ) {
        technique.processMouseDraggedEvent(mouseEvent(200, -5));
    }

    // Assert
    // No jump, and no more requests
    EXPECT_NEAR(gizmo.getPosition().y(), positionAtExit.y(), EPS);
    EXPECT_FALSE(technique.consumeCursorWarp(&warp));

    // Action
    technique.processMouseDraggedEvent(mouseEvent(200, -25));

    // Assert
    EXPECT_FALSE(technique.consumeCursorWarp(&warp));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_gestureOverYAxis_when_cursorMovesOverXAxis_then_dragKeepsMovingOnlyAlongY)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    MouseEvent onYAxis = mouseEventAt(camera, Vector3Dd(0, gizmo.getCurrentScale()*0.55, 0));
    MouseEvent onXAxis = mouseEventAt(camera, Vector3Dd(gizmo.getCurrentScale()*0.55, 0, 0));
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(onYAxis, &viewport);

    // Action
    // A hover over other handle, as can be sent while dragging
    bool changed = technique.processMouseMovedEvent(onXAxis);
    technique.processMouseDraggedEvent(mouseEvent(onYAxis.getX(), onYAxis.getY() - 20));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(TranslateGizmo::Y_AXIS_GROUP));
    EXPECT_GT(std::fabs(gizmo.getPosition().y() - (0.0)), EPS);
    EXPECT_NEAR(gizmo.getPosition().x(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), 0.0, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_gestureOverYAxis_when_cursorMovesOverNothing_then_dragDoesNotFallBackToPersistentSelection)
{
    // 1. Arrange
    // The persistent selection is other axis than the dragged one
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    MouseEvent onYAxis = mouseEventAt(camera, Vector3Dd(0, gizmo.getCurrentScale()*0.55, 0));
    gizmo.setPersistentSelection(TranslateGizmo::Z_AXIS_GROUP);
    gizmo.setVolatileSelection(TranslateGizmo::Y_AXIS_GROUP);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(onYAxis, &viewport);

    // Action
    // The volatile selection is lost, i.e. the cursor is over nothing
    gizmo.setVolatileSelection(TranslateGizmo::NULL_GROUP);
    technique.processMouseMovedEvent(mouseEvent(1, 1));
    technique.processMouseDraggedEvent(mouseEvent(onYAxis.getX(), onYAxis.getY() - 20));

    // Assert
    EXPECT_GT(std::fabs(gizmo.getPosition().y() - (0.0)), EPS);
    EXPECT_NEAR(gizmo.getPosition().x(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), 0.0, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_warpRequested_when_movedEventArrivesAtTarget_then_nextDragIsNotIgnored)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique =
        createTechniqueWithYAxisSelected(camera, gizmo);
    TranslateGizmoInteractionTechnique::CursorWarp warp;
    technique.setCursorWrapEnabled(true);
    Viewport viewport;
    resizeTo400x400(viewport);
    technique.processMousePressedEvent(mouseEvent(200, 200), &viewport);
    technique.processMouseDraggedEvent(mouseEvent(200, -5));
    technique.consumeCursorWarp(&warp);

    // Action
    // Some systems inform the placement of the cursor as a moved event
    technique.processMouseMovedEvent(mouseEvent(200, 395));
    bool changed = technique.processMouseDraggedEvent(mouseEvent(200, 385));

    // Assert
    EXPECT_TRUE(changed);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_typedCoordinates_when_enterPressed_then_gizmoMovesExactlyThere)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    gizmo.setPosition(Vector3Dd(1, 2, 3));

    // Action
    bool typed = technique.processKeyPressedEvent(keyEvent('4'));
    technique.processKeyPressedEvent(keyEvent('.'));
    technique.processKeyPressedEvent(keyEvent('2'));
    technique.processKeyPressedEvent(keyEvent('5'));
    technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_TAB));
    technique.processKeyPressedEvent(keyEvent('7'));
    bool moved = technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_ENTER));

    // Assert
    EXPECT_FALSE(typed);
    EXPECT_TRUE(moved);
    EXPECT_NEAR(gizmo.getPosition().x(), 4.25, EPS);
    EXPECT_NEAR(gizmo.getPosition().y(), 7.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().z(), 3.0, EPS);
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}

TEST(TranslateGizmoInteractionTechniqueTest, given_typedCoordinates_when_gizmoDragged_then_editionIsDiscarded)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    technique.processKeyPressedEvent(keyEvent('9'));
    EXPECT_TRUE(gizmo.getInputGizmo()->isEditing());

    // Action
    technique.processMousePressedEvent(mouseEventAt(camera, Vector3Dd(0.5, 0, 0)));
    technique.processMouseDraggedEvent(mouseEventAt(camera, Vector3Dd(1.5, 0, 0)));

    // Assert
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}

TEST(TranslateGizmoInteractionTechniqueTest, given_typedCoordinates_when_movementKeyPressed_then_editionIsDiscarded)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    technique.processKeyPressedEvent(keyEvent('9'));

    // Action
    technique.processKeyPressedEvent(keyEvent('X'));

    // Assert
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
    EXPECT_NEAR(gizmo.getPosition().x(), 0.1, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_fieldKeys_when_asked_then_techniqueReportsThemAsConsumed)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool isFirstInputGizmoKey = technique.isInputGizmoKey(keyEvent('5'));
    bool isSecondInputGizmoKey = technique.isInputGizmoKey(keyCode(KeyEvent::KEY_TAB));
    bool isThirdInputGizmoKey = technique.isInputGizmoKey(keyEvent('x'));

    // Assert
    EXPECT_TRUE(isFirstInputGizmoKey);
    EXPECT_TRUE(isSecondInputGizmoKey);
    EXPECT_FALSE(isThirdInputGizmoKey);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_gizmoGroups_when_axisHighlightAsked_then_planesHighlightTheirTwoAxes)
{
    // Action
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setPersistentSelection(TranslateGizmo::Y_AXIS_GROUP);

    // Assert
    EXPECT_FALSE(gizmo.isAxisHighlighted(0));
    EXPECT_TRUE(gizmo.isAxisHighlighted(1));
    EXPECT_FALSE(gizmo.isAxisHighlighted(2));

    // Action
    gizmo.setPersistentSelection(TranslateGizmo::XZ_PLANE_GROUP);

    // Assert
    EXPECT_TRUE(gizmo.isAxisHighlighted(0));
    EXPECT_FALSE(gizmo.isAxisHighlighted(1));
    EXPECT_TRUE(gizmo.isAxisHighlighted(2));
}

TEST(TranslateGizmoInteractionTechniqueTest, given_gizmoWithoutTransformation_when_inputGizmoAsked_then_doesNotFail)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);

    // Action
    bool isInputGizmoKey = TranslateGizmoInteractionTechnique(&gizmo)
        .isInputGizmoKey(keyEvent('5'));

    // Assert
    EXPECT_NE(gizmo.getInputGizmo(), nullptr);
    EXPECT_TRUE(isInputGizmoKey);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_minusAndDigits_when_enterPressed_then_gizmoMovesToNegativeCoordinate)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    // Action
    technique.processKeyPressedEvent(keyEvent('-'));
    technique.processKeyPressedEvent(keyEvent('4'));
    technique.processKeyPressedEvent(keyEvent('.'));
    technique.processKeyPressedEvent(keyEvent('5'));
    bool moved = technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_ENTER));

    // Assert
    EXPECT_TRUE(moved);
    EXPECT_NEAR(gizmo.getPosition().x(), -4.5, EPS);
}

TEST(TranslateGizmoInteractionTechniqueTest, given_selectedYField_when_arrowAndPageKeysPressed_then_gizmoMovesInY)
{
    // 1. Arrange
    Camera camera = createCamera();
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    TranslateGizmoInteractionTechnique technique(&gizmo);

    technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_TAB));

    // Action
    bool up = technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_UP));
    technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_PAGEUP));
    technique.processKeyPressedEvent(keyCode(KeyEvent::KEY_LEFT));

    // Assert
    // 1 + 5 - 0.1
    EXPECT_TRUE(up);
    EXPECT_NEAR(gizmo.getPosition().x(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getPosition().y(), 5.9, EPS);
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}
