#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoLineSegment.h"

/**
Complements the tests of each transformation gizmo: the plane handles of the
translation gizmo, the camera ring of the rotation gizmo, the letter keys of
the three of them, and their behaviour without a camera or with parameters
that are not valid.

C++ counterpart of Java's `TransformationGizmosCommandsTest`.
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
    return event;
}

} // namespace

TEST(TransformationGizmosCommandsTest, given_letterKeys_when_translating_then_eachOneMovesATenthAlongItsAxis)
{
    // 1. Arrange
    const char keys[] = {'x', 'X', 'y', 'Y', 'z', 'Z'};
    const Vector3Dd expected[] = {
        Vector3Dd(-0.1, 0, 0), Vector3Dd(0.1, 0, 0), Vector3Dd(0, -0.1, 0),
        Vector3Dd(0, 0.1, 0), Vector3Dd(0, 0, -0.1), Vector3Dd(0, 0, 0.1)
    };
    Camera camera;

    placeCamera(camera);
    for ( int i = 0; i < 6; i++ ) {
        TranslateGizmo gizmo(&camera);
        TranslateGizmoInteractionTechnique technique(&gizmo);
        gizmo.setTransformationMatrix(Matrix4x4d());

        // Action
        bool changed = technique.processKeyPressedEvent(key(KeyEvent::KEY_NONE, keys[i]));

        // Assert
        EXPECT_TRUE(changed) << i;
        EXPECT_NEAR(gizmo.getPosition().distance(expected[i]), 0.0, EPS) << i;
        EXPECT_NEAR(gizmo.getTransformationMatrix().extractTranslation().distance(expected[i]), 0.0, EPS) << i;
    }
}

TEST(TransformationGizmosCommandsTest, given_theHandleOfAPlane_when_dragged_then_theGizmoMovesOnlyInThatPlane)
{
    // 1. Arrange
    const int groups[] = {
        TranslateGizmo::XY_PLANE_GROUP, TranslateGizmo::YZ_PLANE_GROUP, TranslateGizmo::XZ_PLANE_GROUP
    };
    // Points over a segment of each handle, relative to the scale of the gizmo
    // (seen from the camera, they are not behind another handle)
    const Vector3Dd handles[] = {
        Vector3Dd(0.32, 0.16, 0), Vector3Dd(0, 0.16, 0.32), Vector3Dd(0.16, 0, 0.32)
    };
    const Vector3Dd movements[] = {
        Vector3Dd(0.5, 0.25, 0), Vector3Dd(0, 0.5, 0.25), Vector3Dd(0.5, 0, 0.25)
    };
    Camera camera;

    placeCamera(camera);
    for ( int i = 0; i < 3; i++ ) {
        TranslateGizmo gizmo(&camera);
        TranslateGizmoInteractionTechnique technique(&gizmo);
        gizmo.setTransformationMatrix(Matrix4x4d());
        Vector3Dd start = handles[i].multiply(gizmo.getCurrentScale());

        // Action
        technique.processMouseMovedEvent(mouseOver(camera, start));
        int selection = gizmo.getCurrentSelection();
        technique.processMousePressedEvent(mouseOver(camera, start));
        bool dragged = technique.processMouseDraggedEvent(mouseOver(camera, start.add(movements[i])));

        // Assert
        EXPECT_EQ(selection, groups[i]) << i;
        EXPECT_TRUE(dragged) << i;
        // (the coordinates of the pixels are rounded)
        EXPECT_NEAR(gizmo.getPosition().distance(movements[i]), 0.0, 0.08) << i;
        // The coordinate perpendicular to the plane is exact
        EXPECT_NEAR(i == 0 ? gizmo.getPosition().z() : i == 1 ? gizmo.getPosition().x() : gizmo.getPosition().y(),
            0.0, EPS) << i;
    }
}

TEST(TransformationGizmosCommandsTest, given_aSelectedPlane_when_updated_then_onlyItsBoxIsShown)
{
    // 1. Arrange
    const int groups[] = {
        TranslateGizmo::XY_PLANE_GROUP, TranslateGizmo::YZ_PLANE_GROUP, TranslateGizmo::XZ_PLANE_GROUP
    };
    const int segments[] = {
        TranslateGizmo::XYY_SEGMENT_ELEMENT, TranslateGizmo::YZZ_SEGMENT_ELEMENT, TranslateGizmo::XZZ_SEGMENT_ELEMENT
    };
    Camera camera;

    placeCamera(camera);
    for ( int i = 0; i < 3; i++ ) {
        TranslateGizmo gizmo(&camera);
        gizmo.setPersistentSelection(groups[i]);

        // Action
        gizmo.setTransformationMatrix(Matrix4x4d());

        // Assert
        for ( int j = 0; j < 3; j++ ) {
            // (the numbers of the elements start at 1)
            SimpleBody* box = gizmo.getElements().get(TranslateGizmo::XY_BOX_ELEMENT - 1 + j);
            EXPECT_EQ(box->getGeometry() != nullptr, i == j) << i;
            for ( int k = 0; k < 2; k++ ) {
                ColorRgb color = gizmo.getElements().get(segments[j] - 1 + k)->getMaterial()->getDiffuse();
                EXPECT_EQ(color.distance(ColorRgb(1, 1, 0)) < EPS, i == j) << i;
            }
        }
        // The box is centered in the square of the handle
        Vector3Dd center =
            gizmo.getElements().get(TranslateGizmo::XY_BOX_ELEMENT - 1 + i)->getPosition().multiply(
                1.0 / gizmo.getCurrentScale());
        Vector3Dd expected(i == 1 ? 0 : 0.15, i == 2 ? 0 : 0.15, i == 0 ? 0 : 0.15);
        EXPECT_NEAR(center.distance(expected), 0.0, EPS) << i;
    }
}

TEST(TransformationGizmosCommandsTest, given_anOrthogonalCamera_when_buildingALineStrip_then_itFacesTheViewDirection)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setOrthogonalZoom(0.25);
    TranslateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    Vector3Dd front = camera.getFront().normalized();
    Vector3Dd left = camera.getLeft().normalized();
    TranslateGizmoLineSegment across(Vector3Dd(0, 0, 0), left, ColorRgb(1, 0, 0));
    TranslateGizmoLineSegment toTheViewer(Vector3Dd(0, 0, 0), front, ColorRgb(1, 0, 0));
    Vector3Dd acrossStrip[4];
    Vector3Dd viewerStrip[4];

    // Action
    bool acrossBuilt = gizmo.buildLineStrip(across, acrossStrip);
    bool viewerBuilt = gizmo.buildLineStrip(toTheViewer, viewerStrip);

    // Assert
    ASSERT_TRUE(acrossBuilt);
    ASSERT_TRUE(viewerBuilt);
    double width = gizmo.getLineWidthInWorldUnits();
    Vector3Dd acrossSide = acrossStrip[0].subtract(acrossStrip[1]);
    Vector3Dd viewerSide = viewerStrip[0].subtract(viewerStrip[1]);
    EXPECT_NEAR(acrossSide.length(), width, EPS);
    EXPECT_NEAR(acrossSide.dotProduct(front), 0.0, EPS);
    EXPECT_NEAR(acrossSide.dotProduct(left), 0.0, EPS);
    // A line that points to the viewer still has its width in the screen
    EXPECT_NEAR(viewerSide.length(), width, EPS);
    EXPECT_NEAR(viewerSide.dotProduct(front), 0.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_letterKeys_when_scaling_then_eachOneChangesItsFactor)
{
    // 1. Arrange
    const char keys[] = {'x', 'X', 'y', 'Y', 'z', 'Z'};
    const Vector3Dd expected[] = {
        Vector3Dd(1 / 1.1, 1, 1), Vector3Dd(1.1, 1, 1), Vector3Dd(1, 1 / 1.1, 1),
        Vector3Dd(1, 1.1, 1), Vector3Dd(1, 1, 1 / 1.1), Vector3Dd(1, 1, 1.1)
    };
    Camera camera;

    placeCamera(camera);
    for ( int i = 0; i < 6; i++ ) {
        ScaleGizmo gizmo(&camera);
        ScaleGizmoInteractionTechnique technique(&gizmo);

        // Action
        bool changed = technique.processKeyPressedEvent(key(KeyEvent::KEY_NONE, keys[i]));

        // Assert
        EXPECT_TRUE(changed) << i;
        EXPECT_NEAR(gizmo.getScale().distance(expected[i]), 0.0, EPS) << i;
    }
}

TEST(TransformationGizmosCommandsTest, given_controlAndArrows_when_scaling_then_downAndLeftShrinkEveryAxis)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    ScaleGizmo gizmo(&camera);
    KeyEvent left = key(KeyEvent::KEY_LEFT, '\0');
    KeyEvent down = key(KeyEvent::KEY_DOWN, '\0');
    KeyEvent other = key(KeyEvent::KEY_F1, '\0');

    left.setModifierMask(KeyEvent::MASK_CTRL);
    down.setModifierMask(KeyEvent::MASK_CTRL);

    // Action
    bool changed = gizmo.processKeyPressedEvent(left) && gizmo.processKeyPressedEvent(down);
    bool otherChanged = gizmo.processKeyPressedEvent(other) ||
        gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NONE, 'q'));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_FALSE(otherChanged);
    double factor = 1 / (1.1 * 1.1);
    EXPECT_NEAR(gizmo.getScale().distance(Vector3Dd(factor, factor, factor)), 0.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_theScaleGizmoWithoutCamera_when_used_then_nothingIsSelected)
{
    // 1. Arrange
    ScaleGizmo gizmo;
    ScaleGizmoInteractionTechnique technique(&gizmo);
    MouseEvent event;

    // Action
    gizmo.setPosition(Vector3Dd(1, 2, 3));
    technique.processMousePressedEvent(event);
    technique.processMouseMovedEvent(event);
    bool dragged = technique.processMouseDraggedEvent(event);

    // Assert
    EXPECT_EQ(gizmo.getCamera(), nullptr);
    EXPECT_EQ(technique.getGizmo(), &gizmo);
    EXPECT_FALSE(dragged);
    EXPECT_FALSE(technique.isActive());
    EXPECT_FALSE(technique.isDragging());
    EXPECT_NEAR(gizmo.getPosition().distance(Vector3Dd(1, 2, 3)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getTransformationMatrix().extractTranslation().distance(Vector3Dd(1, 2, 3)), 0.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_theScaleGizmo_when_aHoveredHandleIsPressedAgain_then_hoverIsIgnoredWhileDragging)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);

    // Action
    technique.processMousePressedEvent(mouseOver(camera, gizmo.getTipPosition(0)));
    bool changed = technique.processMouseMovedEvent(mouseOver(camera, gizmo.getTipPosition(1)));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::X_AXIS_GROUP));
}

TEST(TransformationGizmosCommandsTest, given_eventsWithoutMeaning_when_processed_then_noGizmoChanges)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    TranslateGizmo translateGizmo(&camera);
    RotateGizmo rotateGizmo(&camera);
    ScaleGizmo scaleGizmo(&camera);
    TranslateGizmoInteractionTechnique translation(&translateGizmo);
    RotateGizmoInteractionTechnique rotation(&rotateGizmo);
    ScaleGizmoInteractionTechnique scale(&scaleGizmo);
    MouseEvent mouse;
    KeyEvent release = key(KeyEvent::KEY_X, 'X');

    mouse.setClicks(3);
    translateGizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    bool wheel = translation.processMouseWheelEvent(mouse) || rotation.processMouseWheelEvent(mouse) ||
        scale.processMouseWheelEvent(mouse) || scaleGizmo.processMouseWheelEvent(mouse);
    bool released = translation.processKeyReleasedEvent(release) || rotation.processKeyReleasedEvent(release) ||
        scale.processKeyReleasedEvent(release) || scaleGizmo.processKeyReleasedEvent(release);
    // The scale gizmo leaves the mouse to its interaction technique
    bool direct = scaleGizmo.processMouseEvent(mouse) || scaleGizmo.processMousePressedEvent(mouse) ||
        scaleGizmo.processMouseDraggedEvent(mouse) || scaleGizmo.processMouseMovedEvent(mouse) ||
        scaleGizmo.processMouseReleasedEvent(mouse) || scaleGizmo.processMouseClickedEvent(mouse);
    bool generic = translation.processMouseEvent(mouse);

    // Assert
    EXPECT_FALSE(wheel);
    EXPECT_FALSE(released);
    EXPECT_FALSE(direct);
    EXPECT_FALSE(generic);
    EXPECT_NEAR(scaleGizmo.getScale().distance(Vector3Dd(1, 1, 1)), 0.0, EPS);
    EXPECT_NEAR(translateGizmo.getPosition().length(), 0.0, EPS);
    EXPECT_EQ(translation.getGizmo(), &translateGizmo);
    EXPECT_EQ(rotation.getGizmo(), &rotateGizmo);
    EXPECT_FALSE(translation.isCursorWrapEnabled());
}

TEST(TransformationGizmosCommandsTest, given_invalidAxesOrGroups_when_used_then_theyAreRejected)
{
    // 1. Arrange
    ScaleGizmo gizmo;
    Camera camera;
    placeCamera(camera);
    RotateGizmo rotateGizmo(&camera);

    // Action / Assert
    EXPECT_THROW(ScaleGizmo::groupIncludesAxis(ScaleGizmo::X_AXIS_GROUP, 3), java::IllegalArgumentException);
    EXPECT_THROW(ScaleGizmo::groupIncludesAxis(ScaleGizmo::X_AXIS_GROUP, -1), java::IllegalArgumentException);
    EXPECT_THROW(gizmo.getAxisDirection(3), java::IllegalArgumentException);
    Vector3Dd quad[4];
    EXPECT_THROW(gizmo.buildBandQuad(ScaleGizmo::X_AXIS_GROUP, quad), java::IllegalArgumentException);
    EXPECT_THROW(rotateGizmo.setArc(7, Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0, 1), java::IllegalArgumentException);
}

TEST(TransformationGizmosCommandsTest, given_singleAxisGroups_when_askedForAxes_then_eachOneHasItsOwn)
{
    // 1. Arrange
    const int groups[] = {ScaleGizmo::X_AXIS_GROUP, ScaleGizmo::Y_AXIS_GROUP, ScaleGizmo::Z_AXIS_GROUP};

    // Action / Assert
    for ( int i = 0; i < 3; i++ ) {
        for ( int axis = 0; axis < 3; axis++ ) {
            EXPECT_EQ(ScaleGizmo::groupIncludesAxis(groups[i], axis), i == axis) << i;
        }
    }
}

TEST(TransformationGizmosCommandsTest, given_theCameraRing_when_dragged_then_theGizmoTurnsAroundTheViewDirection)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd right = gizmo.getCameraPlaneRightDirection().multiply(gizmo.getCameraRingRadius());
    Vector3Dd up = gizmo.getCameraPlaneUpDirection().multiply(gizmo.getCameraRingRadius());
    Vector3Dd start = right.multiply(std::cos(0.3)).add(up.multiply(std::sin(0.3)));
    Vector3Dd end = right.multiply(std::cos(0.8)).add(up.multiply(std::sin(0.8)));
    Vector3Dd axis = gizmo.getCameraAxisDirection();

    // Action
    technique.processMousePressedEvent(mouseOver(camera, start));
    bool dragged = technique.processMouseDraggedEvent(mouseOver(camera, end));
    Matrix4x4d m = gizmo.getTransformationMatrix();

    // Assert
    EXPECT_TRUE(dragged);
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(RotateGizmo::CAMERA_RING_GROUP));
    EXPECT_EQ(gizmo.getArcRing(), static_cast<int>(RotateGizmo::CAMERA_RING_INDEX));
    EXPECT_NEAR(std::fabs(gizmo.getArcSweep()), 0.5, 0.05);
    EXPECT_NEAR(m.multiply(axis).distance(axis), 0.0, 1.0e-6);
    // The trace of a rotation is 1 + 2 cos(angle)
    EXPECT_NEAR(m.get(0, 0) + m.get(1, 1) + m.get(2, 2), 1 + 2 * std::cos(gizmo.getArcSweep()), 1.0e-6);
    // Its arc is gray, as the ring when it is not selected
    double r = gizmo.getArcColor().r();
    EXPECT_NEAR(gizmo.getArcColor().distance(ColorRgb(r, r, r)), 0.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_theFourthAngle_when_typed_then_theGizmoTurnsAroundTheViewDirection)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    RotateGizmoInteractionTechnique technique(&gizmo);
    Vector3Dd axis = gizmo.getCameraAxisDirection();

    // Action
    gizmo.getInputGizmo()->setSelectedField(3);
    // (a field that does not exist is not selected)
    gizmo.getInputGizmo()->setSelectedField(9);
    technique.processKeyPressedEvent(key(KeyEvent::KEY_NONE, '9'));
    technique.processKeyPressedEvent(key(KeyEvent::KEY_NONE, '0'));
    bool committed = technique.processKeyPressedEvent(key(KeyEvent::KEY_ENTER, '\0'));
    Matrix4x4d m = gizmo.getTransformationMatrix();

    // Assert
    EXPECT_TRUE(committed);
    EXPECT_NEAR(m.multiply(axis).distance(axis), 0.0, 1.0e-6);
    // The trace of a rotation of 90 degrees is 1
    EXPECT_NEAR(m.get(0, 0) + m.get(1, 1) + m.get(2, 2), 1.0, 1.0e-6);
    // The field is relative: it goes back to zero
    EXPECT_NEAR(gizmo.getInputGizmo()->getValue(3), 0.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_theCameraRing_when_changingItsWidth_then_onlyPositiveValuesAreUsed)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    RotateGizmo gizmo(&camera);

    // Action
    gizmo.setCameraRingLineWidth(7.0);
    gizmo.setCameraRingLineWidth(-1.0);
    gizmo.setBaseCameraRingLineWidth(9.0);
    gizmo.setBaseCameraRingLineWidth(0.0);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Assert
    EXPECT_NEAR(gizmo.getCameraRingLineWidth(), 7.0, 0.0);
    EXPECT_NEAR(gizmo.getBaseCameraRingLineWidth(), 9.0, 0.0);
    EXPECT_NEAR(gizmo.getCameraRingLineWidthInWorldUnits(),
        7.0 * gizmo.getCurrentScale() / gizmo.getApparentSizeInPixels(), EPS);
}

TEST(TransformationGizmosCommandsTest, given_theRotationGizmo_when_placed_then_itsCameraRingFacesTheCameraThere)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    RotateGizmo gizmo(&camera);
    Vector3Dd p(0.5, 1, -0.5);

    // Action
    gizmo.setPosition(p);
    SimpleBody* ring = gizmo.getCameraRingInstance();
    Vector3Dd axis = ring->getRotation().multiply(Vector3Dd(0, 0, 1));

    // Assert
    EXPECT_NEAR(gizmo.getPosition().distance(p), 0.0, EPS);
    EXPECT_NEAR(ring->getPosition().distance(p), 0.0, EPS);
    EXPECT_NEAR(std::fabs(axis.dotProduct(gizmo.getCameraAxisDirection())), 1.0, 1.0e-6);
}

TEST(TransformationGizmosCommandsTest, given_aBoxOfNumbers_when_typingTooManyDigits_then_theLimitIsKept)
{
    // 1. Arrange
    InputGizmo gizmo(2);

    // Action
    for ( int i = 0; i < 20; i++ ) {
        gizmo.processKeyPressedEvent(key(KeyEvent::KEY_5, '\0'));
    }
    int length = (int)gizmo.getEditText(0).length();
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NONE, '.'));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NONE, '-'));

    // Assert
    EXPECT_EQ(length, 12);
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "555555555555");
}

TEST(TransformationGizmosCommandsTest, given_otherChangeRules_when_stepping_then_theyAreUsed)
{
    // 1. Arrange
    InputGizmo gizmo(1);
    InputGizmoValueChangeRules rules(2.0, 20.0, 200.0);

    // Action
    gizmo.setValueChangeRules(rules);
    gizmo.setValue(0, 5.0);
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT, '\0'));
    double small = gizmo.getValuesWithEdits().get(0);
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_PAGEUP, '\0'));
    double large = gizmo.getValuesWithEdits().get(0);

    // Assert
    EXPECT_NEAR(gizmo.getValueChangeRules().getLevelTwoStep(), 20.0, 0.0);
    EXPECT_NEAR(small, 7.0, EPS);
    EXPECT_NEAR(large, 207.0, EPS);
}

TEST(TransformationGizmosCommandsTest, given_aGridSize_when_set_then_isKept)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(1.0, 10.0, 100.0);

    // Action
    rules.setGridSize(0.25);

    // Assert
    EXPECT_NEAR(rules.getGridSize(), 0.25, 0.0);
}

TEST(TransformationGizmosCommandsTest, given_theReferenceFrame_when_changingItsAxes_then_onlyPositiveLengthsAreUsed)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    double width = gizmo.getLineWidth();

    // Action
    gizmo.setAxisLength(2.5);
    gizmo.setAxisLength(0.0);
    gizmo.applyScale(nullptr);

    // Assert
    EXPECT_NEAR(gizmo.getAxisLength(), 2.5, 0.0);
    EXPECT_NEAR(gizmo.getLineWidth(), width, 0.0);
}

TEST(TransformationGizmosCommandsTest, given_noScaler_when_applyingTheScale_then_theSizesAreKept)
{
    // 1. Arrange
    Camera camera;
    placeCamera(camera);
    TranslateGizmo translateGizmo(&camera);
    RotateGizmo rotateGizmo(&camera);
    ScaleGizmo scaleGizmo(&camera);

    translateGizmo.setApparentSizeInPixels(77);
    rotateGizmo.setApparentSizeInPixels(78);
    scaleGizmo.setApparentSizeInPixels(79);

    // Action
    translateGizmo.applyScale(nullptr);
    rotateGizmo.applyScale(nullptr);
    scaleGizmo.applyScale(nullptr);

    // Assert
    EXPECT_EQ(translateGizmo.getApparentSizeInPixels(), 77);
    EXPECT_EQ(rotateGizmo.getApparentSizeInPixels(), 78);
    EXPECT_EQ(scaleGizmo.getApparentSizeInPixels(), 79);
}
