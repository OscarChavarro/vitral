#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"

/**
Exercises the processing of mouse and keyboard events over a scale gizmo,
independently of any rendering technology.

C++ counterpart of Java's `ScaleGizmoInteractionTechniqueTest`.
*/

namespace {

const double EPS = 1.0e-6;

/// The vertices of `ScaleGizmo::buildBandQuad`, as the Java array
std::vector<Vector3Dd> bandQuad(const ScaleGizmo& gizmo, int group)
{
    Vector3Dd quad[4];

    gizmo.buildBandQuad(group, quad);
    return std::vector<Vector3Dd>(quad, quad + 4);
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

MouseEvent mouseEventOverPoint(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel = projectToPixel(camera, point);

    return mouseEvent((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

} // namespace

TEST(ScaleGizmoInteractionTechniqueTest, given_cursorOverAnAxis_when_moved_then_becomesTheVolatileSelection)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processMouseMovedEvent(
        mouseEventOverPoint(camera, gizmo.getTipPosition(1)));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_TRUE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(ScaleGizmo::Y_AXIS_GROUP));
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::Y_AXIS_GROUP));
}

TEST(ScaleGizmoInteractionTechniqueTest, given_cursorOverNoHandle_when_moved_then_volatileSelectionIsCleared)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);

    technique.processMouseMovedEvent(mouseEventOverPoint(camera, gizmo.getTipPosition(0)));

    // Action
    technique.processMouseMovedEvent(mouseEvent(5, 5));

    // Assert
    EXPECT_FALSE(technique.isActive());
    EXPECT_EQ(gizmo.getVolatileSelection(), static_cast<int>(ScaleGizmo::NULL_GROUP));
}

TEST(ScaleGizmoInteractionTechniqueTest, given_cursorOverAHandle_when_clicked_then_becomesThePersistentSelection)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);

    // Action
    bool changed = technique.processMouseClickedEvent(
        mouseEventOverPoint(camera, gizmo.getTipPosition(2)));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(ScaleGizmo::Z_AXIS_GROUP));
}

TEST(ScaleGizmoInteractionTechniqueTest, given_clickOverNoHandle_when_processed_then_keepsThePreviousSelection)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);

    gizmo.setPersistentSelection(ScaleGizmo::X_AXIS_GROUP);

    // Action
    bool changed = technique.processMouseClickedEvent(mouseEvent(5, 5));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_EQ(gizmo.getPersistentSelection(), static_cast<int>(ScaleGizmo::X_AXIS_GROUP));
}

TEST(ScaleGizmoInteractionTechniqueTest, given_pressOverAnAxis_when_draggedAway_then_onlyThatAxisGrows)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    Viewport viewport;
    MouseEvent press = mouseEventOverPoint(camera, gizmo.getTipPosition(0));

    gizmo.setVolatileSelection(gizmo.pickElement(CameraRaySampler(camera).generateRay(press.getX(), press.getY())));
    technique.processMousePressedEvent(press, &viewport);

    // Action
    // Drag further away from the projected origin, in screen space
    // (a 3D point that far along the axis could leave the view frustum)
    Vector3Dd origin = projectToPixel(camera, gizmo.getPosition());
    int originX = (int)java::Math::round(origin.x());
    int originY = (int)java::Math::round(origin.y());
    int fartherX = originX + 4*(press.getX() - originX);
    int fartherY = originY + 4*(press.getY() - originY);
    bool changed = technique.processMouseDraggedEvent(mouseEvent(fartherX, fartherY));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_GT(gizmo.getScale().x(), 1.0);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
    EXPECT_NEAR(gizmo.getScale().z(), 1.0, EPS);
}

TEST(ScaleGizmoInteractionTechniqueTest, given_pressOverATwoAxisBand_when_draggedTowardTheGizmo_then_bothAxesShrink)
{
    // 1. Arrange
    // The XZ band is the one facing this camera (the other two
    // planes are seen from behind it)
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    Viewport viewport;
    std::vector<Vector3Dd> quad = bandQuad(gizmo, ScaleGizmo::XZ_GROUP);
    Vector3Dd bandPosition = quad[0].add(quad[1]).add(quad[2]).add(quad[3]).multiply(0.25);
    MouseEvent press = mouseEventOverPoint(camera, bandPosition);

    gizmo.setVolatileSelection(gizmo.pickElement(CameraRaySampler(camera).generateRay(press.getX(), press.getY())));
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::XZ_GROUP));
    technique.processMousePressedEvent(press, &viewport);

    // Action
    // Drag toward the origin of the gizmo
    bool changed = technique.processMouseDraggedEvent(
        mouseEventOverPoint(camera, gizmo.getPosition()));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_LT(gizmo.getScale().x(), 1.0);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
    EXPECT_LT(gizmo.getScale().z(), 1.0);
    EXPECT_EQ(technique.getDragViewport(), &viewport);
}

TEST(ScaleGizmoInteractionTechniqueTest, given_pressOverTheUniformHandle_when_dragged_then_everyAxisScalesTogether)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    Viewport viewport;
    std::vector<Vector3Dd> triangles = toVector(gizmo.buildUniformTriangles());
    Vector3Dd triangleCentroid = triangles[0].add(triangles[1])
        .add(triangles[2]).multiply(1.0/3.0);
    MouseEvent press = mouseEventOverPoint(camera, triangleCentroid);

    gizmo.setVolatileSelection(gizmo.pickElement(CameraRaySampler(camera).generateRay(press.getX(), press.getY())));
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::UNIFORM_GROUP));
    technique.processMousePressedEvent(press, &viewport);

    // Drag further away from the projected origin, in screen space (a
    // 3D point that far along the diagonal could leave the view frustum)
    Vector3Dd origin = projectToPixel(camera, gizmo.getPosition());
    int originX = (int)java::Math::round(origin.x());
    int originY = (int)java::Math::round(origin.y());
    int fartherX = originX + 4*(press.getX() - originX);
    int fartherY = originY + 4*(press.getY() - originY);

    // Action
    bool changed = technique.processMouseDraggedEvent(mouseEvent(fartherX, fartherY));

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_GT(gizmo.getScale().x(), 1.0);
    EXPECT_GT(gizmo.getScale().y(), 1.0);
    EXPECT_GT(gizmo.getScale().z(), 1.0);
    EXPECT_NEAR(gizmo.getScale().x(), gizmo.getScale().y(), EPS);
}

TEST(ScaleGizmoInteractionTechniqueTest, given_pressOverNoHandle_when_dragged_then_nothingIsScaled)
{
    // 1. Arrange
    // A group is selected (i.e. chosen with a previous click),
    // but the press happens far from every handle
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    Viewport viewport;

    gizmo.setPersistentSelection(ScaleGizmo::UNIFORM_GROUP);
    technique.processMousePressedEvent(mouseEvent(5, 5), &viewport);

    // Action
    bool changed = technique.processMouseDraggedEvent(mouseEvent(200, 200));

    // Assert
    EXPECT_FALSE(changed);
    EXPECT_FALSE(technique.isDragging());
    EXPECT_EQ(technique.getDragViewport(), nullptr);
    EXPECT_NEAR(gizmo.getScale().x(), 1.0, EPS);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
    EXPECT_NEAR(gizmo.getScale().z(), 1.0, EPS);
}

TEST(ScaleGizmoInteractionTechniqueTest, given_dragInCourse_when_released_then_gestureEnds)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    Viewport viewport;
    MouseEvent press = mouseEventOverPoint(camera, gizmo.getTipPosition(0));

    gizmo.setVolatileSelection(gizmo.pickElement(CameraRaySampler(camera).generateRay(press.getX(), press.getY())));
    technique.processMousePressedEvent(press, &viewport);

    // Action
    technique.processMouseReleasedEvent(press);

    // Assert
    EXPECT_EQ(technique.getDragViewport(), nullptr);
}

TEST(ScaleGizmoInteractionTechniqueTest, given_keyEvent_when_isInputGizmoKeyAsked_then_delegatesToTheGizmoInputBoxes)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    ScaleGizmoInteractionTechnique technique(&gizmo);
    KeyEvent digit;

    digit.setUnicodeId('5');

    // Action
    bool isInputGizmoKey = technique.isInputGizmoKey(digit);

    // Assert
    EXPECT_TRUE(isInputGizmoKey);
}
