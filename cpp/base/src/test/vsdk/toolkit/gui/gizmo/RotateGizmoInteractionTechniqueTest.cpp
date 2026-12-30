#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"

/**
Exercises the processing of mouse and keyboard events over a rotate gizmo,
independently of any rendering technology.

C++ counterpart of Java's `RotateGizmoInteractionTechniqueTest`.
*/

namespace {

const double EPS = 1.0e-6;

Vector3Dd axis(int i)
{
    return Vector3Dd(i == 0 ? 1 : 0, i == 1 ? 1 : 0, i == 2 ? 1 : 0);
}

/// The angles of `RotateGizmo::extractAnglesInDegrees`, as the Java array
std::vector<double> anglesInDegrees(const Matrix4x4d& rotation)
{
    double angles[3];

    RotateGizmo::extractAnglesInDegrees(rotation, angles);
    return std::vector<double>(angles, angles + 3);
}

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

/// Angle (degrees), for each ring, that is both far from the places
/// where the rings cross each other and on the half of `createCamera()`
/// that faces it (the far half of a ring cannot be picked)
const double VISIBLE_ANGLE_DEGREES[] = {145, 80, 280};

/**
@return an event over a point of the given ring, at an angle far from the
places where the rings cross each other, and picakble (see
`VISIBLE_ANGLE_DEGREES`)
*/
MouseEvent mouseEventOverRing(Camera& camera, RotateGizmo& gizmo, int ring)
{
    const Vector3Dd axes[] = {
        Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)
    };
    double angle = java::Math::toRadians(VISIBLE_ANGLE_DEGREES[ring]);
    Vector3Dd point = gizmo.getPosition()
        .add(axes[(ring + 1) % 3].multiply(java::Math::cos(angle) * gizmo.getRingRadius()))
        .add(axes[(ring + 2) % 3].multiply(java::Math::sin(angle) * gizmo.getRingRadius()));
    Vector3Dd pixel = projectToPixel(camera, point);

    return mouseEvent((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

KeyEvent character(char unicode)
{
    KeyEvent event;

    event.setUnicodeId(unicode);
    return event;
}

KeyEvent key(int keycode)
{
    KeyEvent event;

    event.setKeycode(keycode);
    return event;
}

void type(RotateGizmoInteractionTechnique& technique, const char* text)
{
    for ( const char* c = text; *c != '\0'; c++ ) {
        technique.processKeyPressedEvent(character(*c));
    }
}

//= Mouse: drag =======================================================

/**
@param frame frame of the gizmo when the gesture started (the gizmo turns
while it is dragged, and the cursor is moved over the ring as it was)
@return an event over the point of a ring, in the frame given, at the
given angle around its axis
*/
MouseEvent mouseEventOverRingAt(Camera& camera, RotateGizmo& gizmo, const Matrix4x4d& frame, int ring, double degrees)
{
    Matrix4x4d rotation = frame.withoutTranslation();
    Vector3Dd u = rotation.multiply(axis((ring + 1) % 3));
    Vector3Dd v = rotation.multiply(axis((ring + 2) % 3));
    double angle = java::Math::toRadians(degrees);
    Vector3Dd point = frame.extractTranslation()
        .add(u.multiply(java::Math::cos(angle) * gizmo.getRingRadius()))
        .add(v.multiply(java::Math::sin(angle) * gizmo.getRingRadius()));
    Vector3Dd pixel = projectToPixel(camera, point);

    return mouseEvent((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

} // namespace

//= Mouse =============================================================

TEST(RotateGizmoInteractionTechniqueTest, given_cursorOverRing_when_moved_then_ringIsVolatileSelectionAndYellow)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processMouseMovedEvent(mouseEventOverRing(camera, gizmo, 1));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_TRUE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(RotateGizmo::Y_RING_GROUP));
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::NULL_GROUP));
    EXPECT_EQ(gizmo.getRingColor(1).r(), 1.0);
    EXPECT_EQ(gizmo.getRingColor(1).g(), 1.0);
    EXPECT_EQ(gizmo.getRingColor(1).b(), 0.0);
}

TEST(RotateGizmoInteractionTechniqueTest, given_cursorOverRing_when_movedAgainOverTheSame_then_noChangeIsReported)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseMovedEvent(mouseEventOverRing(camera, gizmo, 0));

    // Action
    bool changed = technique.processMouseMovedEvent(mouseEventOverRing(camera, gizmo, 0));

    // Assert
    EXPECT_FALSE(changed);
}

TEST(RotateGizmoInteractionTechniqueTest, given_cursorOverRing_when_leavesIt_then_selectionIsCleared)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseMovedEvent(mouseEventOverRing(camera, gizmo, 2));

    // Action
    bool changed = technique.processMouseMovedEvent(mouseEvent(2, 2));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_FALSE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(RotateGizmo::NULL_GROUP));
}

TEST(RotateGizmoInteractionTechniqueTest, given_cursorOverRing_when_clicked_then_ringStaysSelectedAfterCursorLeaves)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    MouseEvent overRing = mouseEventOverRing(camera, gizmo, 0);

    technique.processMouseMovedEvent(overRing);

    // Action
    technique.processMouseClickedEvent(overRing);
    technique.processMouseMovedEvent(mouseEvent(2, 2));

    // Assert
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::X_RING_GROUP));
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(RotateGizmo::X_RING_GROUP));
    EXPECT_TRUE(gizmo.isRingHighlighted(0));
    EXPECT_FALSE(gizmo.isRingHighlighted(1));
}

TEST(RotateGizmoInteractionTechniqueTest, given_chosenRing_when_clickedOverNothing_then_selectionIsKept)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseClickedEvent(mouseEventOverRing(camera, gizmo, 2));

    // Action
    technique.processMouseClickedEvent(mouseEvent(2, 2));

    // Assert
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::Z_RING_GROUP));
}

TEST(RotateGizmoInteractionTechniqueTest, given_chosenRing_when_clickedOverAnotherOne_then_thatOneIsChosen)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseClickedEvent(mouseEventOverRing(camera, gizmo, 2));

    // Action
    technique.processMouseClickedEvent(mouseEventOverRing(camera, gizmo, 1));

    // Assert
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::Y_RING_GROUP));
}

TEST(RotateGizmoInteractionTechniqueTest, given_pressWithoutPreviousMove_when_overRing_then_gizmoIsActiveAndRingIsChosen)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processMousePressedEvent(mouseEventOverRing(camera, gizmo, 1));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_TRUE(technique.isActive());
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::Y_RING_GROUP));
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
}

//= Keyboard: numeric input ===========================================

TEST(RotateGizmoInteractionTechniqueTest, given_typedAngleAndEnter_when_keyPressed_then_gizmoTakesExactlyThatOrientation)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);

    gizmo.setTransformationMatrix(Matrix4x4d().withTranslation(Vector3Dd(1, 2, 3)));
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    // 37.25 degrees around X (first box selected)
    type(technique, "37.25");
    bool changed = technique.processKeyPressedEvent(key(KeyEvent::KEY_ENTER));

    // Assert
    std::vector<double> angles = anglesInDegrees(gizmo.getTransformationMatrix());

    EXPECT_TRUE(changed);
    EXPECT_NEAR(angles[0], 37.25, EPS);
    EXPECT_NEAR(angles[1], 0.0, EPS);
    EXPECT_NEAR(angles[2], 0.0, EPS);
    EXPECT_LT(Vector3Dd::distance(gizmo.getPosition(), Vector3Dd(1, 2, 3)), EPS);
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}

TEST(RotateGizmoInteractionTechniqueTest, given_anglesTypedInSeveralBoxes_when_enterPressed_then_allAreApplied)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    type(technique, "-30");
    technique.processKeyPressedEvent(key(KeyEvent::KEY_TAB));
    type(technique, "45.5");
    technique.processKeyPressedEvent(key(KeyEvent::KEY_TAB));
    type(technique, "120");
    technique.processKeyPressedEvent(key(KeyEvent::KEY_ENTER));

    // Assert
    std::vector<double> angles = anglesInDegrees(gizmo.getTransformationMatrix());

    EXPECT_NEAR(angles[0], -30.0, EPS);
    EXPECT_NEAR(angles[1], 45.5, EPS);
    EXPECT_NEAR(angles[2], 120.0, EPS);
}

TEST(RotateGizmoInteractionTechniqueTest, given_typedNumberWithManyDecimals_when_typing_then_onlyTwoDecimalsAreAccepted)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    type(technique, "12.3456");

    // Assert
    EXPECT_STREQ(gizmo.getInputGizmo()->getEditText(0).c_str(), "12.34");
}

TEST(RotateGizmoInteractionTechniqueTest, given_typedAngleWithoutEnter_when_keyPressed_then_gizmoDoesNotChange)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    type(technique, "45");

    // Assert
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
    EXPECT_TRUE(gizmo.getInputGizmo()->isEditing(0));
}

TEST(RotateGizmoInteractionTechniqueTest, given_typedAngle_when_escapePressed_then_editionIsDiscarded)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    type(technique, "45");

    // Action
    bool changed = technique.processKeyPressedEvent(key(KeyEvent::KEY_ESC));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
}

TEST(RotateGizmoInteractionTechniqueTest, given_steppingKey_when_pressed_then_angleChangesRightAway)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    // UP steps by the level 2 rotation increment (5 degrees), first
    // box (X angle) -- see InputGizmoValueChangeRules::forRotation()
    bool changed = technique.processKeyPressedEvent(key(KeyEvent::KEY_UP));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(anglesInDegrees(gizmo.getTransformationMatrix())[0], 5.0, EPS);
}

TEST(RotateGizmoInteractionTechniqueTest, given_keys_when_askedIfInputGizmoUsesThem_then_onlyNumbersAndEditionKeysAre)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool isFirstInputGizmoKey = technique.isInputGizmoKey(character('5'));
    bool isSecondInputGizmoKey = technique.isInputGizmoKey(character('-'));
    bool isThirdInputGizmoKey = technique.isInputGizmoKey(key(KeyEvent::KEY_TAB));
    bool isFourthInputGizmoKey = technique.isInputGizmoKey(character('x'));
    bool isFifthInputGizmoKey = technique.isInputGizmoKey(key(KeyEvent::KEY_ENTER));

    // Assert
    EXPECT_TRUE(isFirstInputGizmoKey);
    EXPECT_TRUE(isSecondInputGizmoKey);
    EXPECT_TRUE(isThirdInputGizmoKey);
    EXPECT_FALSE(isFourthInputGizmoKey);
    EXPECT_FALSE(isFifthInputGizmoKey);
}

//= Keyboard: rotation keys ===========================================

TEST(RotateGizmoInteractionTechniqueTest, given_upperCaseXKey_when_keyPressed_then_gizmoRotatesOneDegreeAroundItsXAxis)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);

    gizmo.setTransformationMatrix(Matrix4x4d().withTranslation(Vector3Dd(1, 0, 0)));
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processKeyPressedEvent(character('X'));

    // Assert
    std::vector<double> angles = anglesInDegrees(gizmo.getTransformationMatrix());

    EXPECT_TRUE(changed);
    EXPECT_NEAR(angles[0], 1.0, EPS);
    EXPECT_LT(Vector3Dd::distance(gizmo.getPosition(), Vector3Dd(1, 0, 0)), EPS);
}

TEST(RotateGizmoInteractionTechniqueTest, given_lowerCaseKeys_when_keyPressed_then_gizmoRotatesTheOtherWayAroundEachAxis)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    technique.processKeyPressedEvent(character('z'));
    technique.processKeyPressedEvent(character('z'));

    // Assert
    std::vector<double> angles = anglesInDegrees(gizmo.getTransformationMatrix());

    EXPECT_NEAR(angles[2], -2.0, EPS);
}

TEST(RotateGizmoInteractionTechniqueTest, given_unrelatedKey_when_keyPressed_then_nothingChanges)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processKeyPressedEvent(character('q'));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
}

TEST(RotateGizmoInteractionTechniqueTest, given_typedNumber_when_rotationKeyPressed_then_editionIsDiscarded)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);

    type(technique, "45");

    // Action
    technique.processKeyPressedEvent(character('Y'));

    // Assert
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}

TEST(RotateGizmoInteractionTechniqueTest, given_dragOverEachRing_when_cursorGoesAroundTheAxis_then_gizmoRotatesThatAngleAroundIt)
{
    // 1. Arrange
    // The press must land on the half of each ring that faces the
    // camera (see VISIBLE_ANGLE_DEGREES); once dragging starts, the
    // angle is tracked from the cursor regardless of that (only the
    // initial pick needs a visible point)
    const double startDegrees[] = {125, 125, 250};

    for ( int ring = 0; ring < 3; ring++ ) {
        Camera camera = createCamera();
        RotateGizmo gizmo(&camera);
        gizmo.setTransformationMatrix(Matrix4x4d());
        RotateGizmoInteractionTechnique technique(&gizmo);
        Matrix4x4d frame(gizmo.getTransformationMatrix());
        double start = startDegrees[ring];

        technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, ring, start));

        // Action
        // The cursor follows the point of the ring 60 degrees on
        bool changed = false;

        for ( double degrees = start; degrees <= start + 60; degrees += 5 ) {
            changed |= technique.processMouseDraggedEvent(
                mouseEventOverRingAt(camera, gizmo, frame, ring, degrees));
        }

        // Assert
        std::vector<double> angles = anglesInDegrees(gizmo.getTransformationMatrix());

        EXPECT_TRUE(changed) << "ring " << ring;
        // Integer pixels in a plane seen obliquely give about a couple of degrees of error
        EXPECT_NEAR(angles[ring], 60.0, 3.0) << "ring " << ring;
        EXPECT_NEAR(angles[(ring + 1) % 3], 0.0, EPS) << "ring " << ring;
        EXPECT_NEAR(angles[(ring + 2) % 3], 0.0, EPS) << "ring " << ring;
        EXPECT_NEAR(gizmo.getArcSweepInDegrees(), 60.0, 3.0) << "ring " << ring;
        EXPECT_EQ(gizmo.getArcRing(), ring);
    }
}

TEST(RotateGizmoInteractionTechniqueTest, given_dragging_when_cursorGoesTheOtherWay_then_rotationAndArcAreNegative)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    // The press must land on the half of the ring that faces the camera
    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 310));

    // Action
    for ( double degrees = 310; degrees >= 250; degrees -= 5 ) {
        technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, degrees));
    }

    // Assert
    EXPECT_NEAR(anglesInDegrees(gizmo.getTransformationMatrix())[2], -60.0, 1.5);
    EXPECT_NEAR(gizmo.getArcSweepInDegrees(), -60.0, 1.5);
}

TEST(RotateGizmoInteractionTechniqueTest, given_dragging_when_pointOfTheRingIsGrabbed_then_itStaysUnderTheCursor)
{
    // 1. Arrange
    // The gizmo with an orientation and a position
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);

    gizmo.setTransformationMatrix(RotateGizmo::createRotationFromAnglesInDegrees(30, 20, 10)
        .withTranslation(Vector3Dd(0.5, -0.5, 0.3)));
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());
    Matrix4x4d start(gizmo.getTransformationMatrix());
    MouseEvent grab = mouseEventOverRingAt(camera, gizmo, frame, 1, 50);

    technique.processMousePressedEvent(grab);
    EXPECT_TRUE(technique.isDragging());

    // Action
    // Drag until the cursor is over the point at 130 degrees
    MouseEvent target = mouseEventOverRingAt(camera, gizmo, frame, 1, 130);

    for ( int step = 0; step <= 16; step++ ) {
        technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 1, 50 + 5 * step));
    }

    // Assert
    // The point that was at 50 degrees is now where the cursor is,
    // the pixel of the one at 130 degrees of the ring in the start frame
    Matrix4x4d moved = gizmo.getTransformationMatrix();
    Vector3Dd grabbed = Vector3Dd(java::Math::sin(java::Math::toRadians(50)), 0, java::Math::cos(java::Math::toRadians(50)))
        .multiply(gizmo.getRingRadius());
    Vector3Dd pixel = projectToPixel(camera, moved.multiply(grabbed));

    EXPECT_NEAR(pixel.x(), target.getX(), 1.5);
    EXPECT_NEAR(pixel.y(), target.getY(), 1.5);
    // Axis and center do not move, the frame is the start one turned around its axis
    EXPECT_LT(Vector3Dd::distance(gizmo.getAxisDirection(1), start.withoutTranslation().multiply(Vector3Dd(0, 1, 0))),
        EPS);
    EXPECT_LT(Vector3Dd::distance(gizmo.getPosition(), Vector3Dd(0.5, -0.5, 0.3)), EPS);
}

TEST(RotateGizmoInteractionTechniqueTest, given_cursorGoingSeveralTurns_when_dragging_then_rotationAccumulatesWithoutJumps)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 0));

    // Action
    // Two turns and a half, with steps of 10 degrees
    for ( double degrees = 0; degrees <= 900; degrees += 10 ) {
        technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, degrees));
    }

    // Assert
    EXPECT_NEAR(gizmo.getArcSweepInDegrees(), 900.0, 3.0);
    // 900 degrees are 180 degrees, that can be reported as +180 or -180
    double turned = anglesInDegrees(gizmo.getTransformationMatrix())[2];

    EXPECT_NEAR(java::Math::abs(turned), 180.0, 3.0);
}

TEST(RotateGizmoInteractionTechniqueTest, given_dragging_when_released_then_arcDisappearsAndRotationIsKept)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 125));
    technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 125));
    technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 155));
    EXPECT_TRUE(gizmo.isArcVisible());

    // Action
    bool changed = technique.processMouseReleasedEvent(mouseEvent(0, 0));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_FALSE(gizmo.isArcVisible());
    EXPECT_FALSE(technique.isDragging());
    EXPECT_NEAR(anglesInDegrees(gizmo.getTransformationMatrix())[0], 30.0, 1.5);
    // Dragging without a gesture does nothing
    EXPECT_FALSE(technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 90)));
    EXPECT_FALSE(technique.processMouseReleasedEvent(mouseEvent(0, 0)));
}

TEST(RotateGizmoInteractionTechniqueTest, given_pressOverNothing_when_dragged_then_nothingRotates)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEvent(2, 2));

    // Action
    bool changed = technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 90));

    // Assert
    EXPECT_FALSE(technique.isDragging());
    EXPECT_FALSE(changed);
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
}

TEST(RotateGizmoInteractionTechniqueTest, given_pressOverRing_when_dragging_then_ringIsChosenAndHoverIsIgnored)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 1, 50));

    // Action
    // The cursor goes over another ring
    bool changed = technique.processMouseMovedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 125));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::Y_RING_GROUP));
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(RotateGizmo::Y_RING_GROUP));
}

TEST(RotateGizmoInteractionTechniqueTest, given_viewport_when_pressedOverRing_then_gestureBelongsToItUntilRelease)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());
    Viewport viewport;

    // Action
    technique.processMousePressedEvent(mouseEvent(2, 2), &viewport);

    // Assert
    EXPECT_EQ(technique.getDragViewport(), nullptr);

    // Action
    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 1, 50), &viewport);

    // Assert
    EXPECT_EQ(technique.getDragViewport(), &viewport);

    // Action
    technique.processMouseReleasedEvent(mouseEvent(0, 0));

    // Assert
    EXPECT_EQ(technique.getDragViewport(), nullptr);
}

TEST(RotateGizmoInteractionTechniqueTest, given_ringSeenEdgeOn_when_dragged_then_gizmoDoesNotJump)
{
    // 1. Arrange
    // Camera in the plane of the ring around the X axis (YZ)
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(0, -10, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 90));
    EXPECT_TRUE(technique.isDragging());

    // Action
    bool changed = technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 0, 90));

    // Assert
    // Ring axis is perpendicular to the view ray, no angle can be measured
    EXPECT_FALSE(changed);
    EXPECT_TRUE(gizmo.getTransformationMatrix().epsilonEquals(Matrix4x4d(), EPS));
}

TEST(RotateGizmoInteractionTechniqueTest, given_orthogonalCamera_when_dragging_then_rotationFollowsTheCursor)
{
    // 1. Arrange
    Camera camera = createCamera();

    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.updateVectors();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 20));

    // Action
    for ( double degrees = 20; degrees <= 80; degrees += 5 ) {
        technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, degrees));
    }

    // Assert
    EXPECT_NEAR(anglesInDegrees(gizmo.getTransformationMatrix())[2], 60.0, 1.5);
}

TEST(RotateGizmoInteractionTechniqueTest, given_typedNumber_when_dragging_then_editionIsDiscarded)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    type(technique, "45");
    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 20));

    // Action
    technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 20));
    technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 40));

    // Assert
    EXPECT_FALSE(gizmo.getInputGizmo()->isEditing());
}

TEST(RotateGizmoInteractionTechniqueTest, given_cursorMovedFarBeforeTheFirstDragEvent_when_dragging_then_thatMovementIsNotLost)
{
    // 1. Arrange
    Camera camera = createCamera();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Matrix4x4d frame(gizmo.getTransformationMatrix());

    // The press must land on the half of the ring that faces the camera
    technique.processMousePressedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 250));

    // Action
    // The first drag event is already 40 degrees away
    technique.processMouseDraggedEvent(mouseEventOverRingAt(camera, gizmo, frame, 2, 290));

    // Assert
    EXPECT_NEAR(gizmo.getArcSweepInDegrees(), 40.0, 3.0);
    EXPECT_NEAR(anglesInDegrees(gizmo.getTransformationMatrix())[2], 40.0, 3.0);
}
