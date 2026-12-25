#include <stddef.h>
#include <ctype.h>
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

static const double KEY_ROTATION_STEP = 1.0 * M_PI / 180.0;

/// Minimum cosine of the angle between the view ray and the axis of the
/// ring (that is, sine of the angle with its plane) to measure angles
static const double MIN_RAY_TO_AXIS_COSINE = 0.05;

RotateGizmoInteractionTechnique::RotateGizmoInteractionTechnique(
    RotateGizmo* gizmoRef)
    : gizmoRef(gizmoRef), active(FALSE)
{
    endGesture();
}

RotateGizmo* RotateGizmoInteractionTechnique::getGizmo() const
{
    return gizmoRef;
}

BOOLEAN RotateGizmoInteractionTechnique::isActive() const
{
    return active;
}

Viewport* RotateGizmoInteractionTechnique::getDragViewport() const
{
    return dragViewportRef;
}

BOOLEAN RotateGizmoInteractionTechnique::isDragging() const
{
    return dragRing >= 0;
}

BOOLEAN RotateGizmoInteractionTechnique::isInputGizmoKey(
    const KeyEvent& keyEvent)
{
    return gizmoRef->getInputGizmo()->consumesKey(keyEvent);
}

BOOLEAN RotateGizmoInteractionTechnique::processKeyPressedEvent(
    const KeyEvent& keyEvent)
{
    /// BORROW: result of `RotateGizmo::getInputGizmo`; valid in this function; never deleted here.
    InputGizmo* inputGizmoRef = gizmoRef->getInputGizmo();

    if ( inputGizmoRef->processKeyPressedEvent(keyEvent) ) {
        if ( inputGizmoRef->consumeCommit() ) {
            ArrayList<double> values = inputGizmoRef->getValuesWithEdits();

            inputGizmoRef->cancelEditing();

            Matrix4x4d rotation =
                RotateGizmo::createRotationFromAnglesInDegrees(
                    values.get(0), values.get(1), values.get(2)).withoutTranslation();
            double cameraDeltaDegrees =
                values.get(RotateGizmo::CAMERA_INPUT_FIELD_INDEX);

            if ( fabs(cameraDeltaDegrees) > VSDK::EPSILON ) {
                // The fourth field is relative: it rotates on top of the
                // orientation given by the other three, around the
                // current camera axis, and goes back to 0
                Matrix4x4d cameraDelta = Matrix4x4d().axisRotation(
                    cameraDeltaDegrees * M_PI / 180.0,
                    gizmoRef->getCameraAxisDirection());

                rotation = cameraDelta.multiply(rotation);
            }
            gizmoRef->setTransformationMatrix(
                rotation.withTranslation(gizmoRef->getPosition()));
            return TRUE;
        }
        return FALSE;
    }

    Vector3Dd axis;

    switch ( keyEvent.getUnicodeId() ) {
      case 'x': case 'X':
        axis = Vector3Dd(1, 0, 0);
        break;
      case 'y': case 'Y':
        axis = Vector3Dd(0, 1, 0);
        break;
      case 'z': case 'Z':
        axis = Vector3Dd(0, 0, 1);
        break;
      default:
        return FALSE;
    }

    double angle = isupper((unsigned char)keyEvent.getUnicodeId()) ?
        KEY_ROTATION_STEP : -KEY_ROTATION_STEP;
    Matrix4x4d delta = Matrix4x4d().axisRotation(angle, axis);

    inputGizmoRef->cancelEditing();
    gizmoRef->setTransformationMatrix(
        gizmoRef->getTransformationMatrix().multiply(delta));
    return TRUE;
}

BOOLEAN RotateGizmoInteractionTechnique::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

BOOLEAN RotateGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e, Viewport* viewportRef)
{
    BOOLEAN changed = processMousePressedEvent(e);

    dragViewportRef = isDragging() ? viewportRef : NULL;
    return changed;
}

BOOLEAN RotateGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e)
{
    endGesture();
    int selection = calculateSelection(e.getX(), e.getY());

    if ( selection != RotateGizmo::NULL_GROUP ) {
        // Groups are 1-based (X=1, Y=2, Z=3, camera=4); ring indexes are
        // 0-based (0, 1, 2, and RotateGizmo::CAMERA_RING_INDEX for the
        // camera ring), so they line up as `selection - 1`
        beginGesture(selection - 1, e.getX(), e.getY());
    }
    return FALSE;
}

BOOLEAN RotateGizmoInteractionTechnique::processMouseReleasedEvent(
    const MouseEvent&)
{
    BOOLEAN wasDragging = isDragging();

    endGesture();
    return wasDragging;
}

BOOLEAN RotateGizmoInteractionTechnique::processMouseClickedEvent(
    const MouseEvent& e)
{
    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    if ( selection == RotateGizmo::NULL_GROUP ) {
        selection = previousSelection;
    }
    gizmoRef->setPersistentSelection(selection);
    return selection != previousSelection;
}

BOOLEAN RotateGizmoInteractionTechnique::processMouseMovedEvent(
    const MouseEvent& e)
{
    if ( isDragging() ) {
        // The ring is fixed while dragging
        return FALSE;
    }
    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    gizmoRef->setVolatileSelection(selection);
    return gizmoRef->getCurrentSelection() != previousSelection;
}

BOOLEAN RotateGizmoInteractionTechnique::processMouseDraggedEvent(
    const MouseEvent& e)
{
    if ( !isDragging() ) {
        return FALSE;
    }

    double angle = calculateAngle(e.getX(), e.getY());

    if ( Cpp98Support::isNaN(angle) ) {
        return FALSE;
    }
    if ( Cpp98Support::isNaN(dragLastAngle) ) {
        // First point of the plane the cursor defines: the arc starts here
        dragStartAngle = angle;
    }
    else {
        double delta = angle - dragLastAngle;

        // The shortest way from the previous angle: the sweep is
        // continuous when the cursor goes around the axis
        delta -= 2 * M_PI * floor(delta / (2 * M_PI) + 0.5);
        dragSweep += delta;
    }
    dragLastAngle = angle;

    // `dragAxis` is fixed (in world space) since the gesture started, so
    // rotating around it, then keeping the position the gizmo had when
    // pressed, is equivalent to rotating around the matching local axis
    // of `dragStartTransformation` (used for the X, Y and Z rings) but
    // also works for the camera ring, whose axis has no local counterpart
    Matrix4x4d rotationOnly = Matrix4x4d().axisRotation(dragSweep, dragAxis)
        .multiply(dragStartTransformation.withoutTranslation());

    gizmoRef->getInputGizmo()->cancelEditing();
    gizmoRef->setTransformationMatrix(
        rotationOnly.withTranslation(
            dragStartTransformation.extractTranslation()));
    gizmoRef->setArc(dragRing, dragU, dragV, dragStartAngle, dragSweep);
    return TRUE;
}

BOOLEAN RotateGizmoInteractionTechnique::processMouseWheelEvent(
    const MouseEvent&)
{
    return FALSE;
}

void RotateGizmoInteractionTechnique::beginGesture(int ring, int x, int y)
{
    dragRing = ring;
    dragStartTransformation = gizmoRef->getTransformationMatrix();
    if ( ring == RotateGizmo::CAMERA_RING_INDEX ) {
        dragAxis = gizmoRef->getCameraAxisDirection();
        dragU = gizmoRef->getCameraPlaneRightDirection();
        dragV = gizmoRef->getCameraPlaneUpDirection();
        gizmoRef->setPersistentSelection(RotateGizmo::CAMERA_RING_GROUP);
    }
    else {
        dragAxis = gizmoRef->getAxisDirection(ring);
        dragU = gizmoRef->getAxisDirection((ring + 1) % RotateGizmo::RING_COUNT);
        dragV = gizmoRef->getAxisDirection((ring + 2) % RotateGizmo::RING_COUNT);
        gizmoRef->setPersistentSelection(RotateGizmo::groupOfRing(ring));
    }
    dragStartAngle = 0;
    dragLastAngle = Cpp98Support::nan();
    dragSweep = 0;
    gizmoRef->clearArc();

    // NaN if the ring is seen edge on: the first angle is taken when dragging
    double angle = calculateAngle(x, y);

    if ( !Cpp98Support::isNaN(angle) ) {
        dragStartAngle = angle;
        dragLastAngle = angle;
    }
}

void RotateGizmoInteractionTechnique::endGesture()
{
    dragRing = -1;
    dragViewportRef = NULL;
    dragStartTransformation = Matrix4x4d();
    dragU = Vector3Dd();
    dragV = Vector3Dd();
    dragAxis = Vector3Dd();
    dragStartAngle = 0;
    dragLastAngle = Cpp98Support::nan();
    dragSweep = 0;
    gizmoRef->clearArc();
}

double RotateGizmoInteractionTechnique::calculateAngle(int x, int y)
{
    /// BORROW: result of `RotateGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();

    cameraRef->updateVectors();
    Ray ray = CameraRaySampler(*cameraRef).generateRay(x, y);
    Vector3Dd direction = ray.getDirection().normalized();
    double cosine = direction.dotProduct(dragAxis);

    if ( fabs(cosine) < MIN_RAY_TO_AXIS_COSINE ) {
        return Cpp98Support::nan();
    }

    Vector3Dd center = dragStartTransformation.extractTranslation();
    double distance = center.subtract(ray.getOrigin()).dotProduct(dragAxis) /
        cosine;

    // The rays of an orthogonal camera start at a plane, and the gizmo can
    // be behind it
    if ( distance <= 0 &&
         cameraRef->getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return Cpp98Support::nan();
    }

    Vector3Dd fromCenter = ray.getOrigin().add(
        direction.multiply(distance)).subtract(center);

    return atan2(fromCenter.dotProduct(dragV),
                      fromCenter.dotProduct(dragU));
}

int RotateGizmoInteractionTechnique::calculateSelection(int x, int y)
{
    /// BORROW: result of `RotateGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();

    gizmoRef->updateGeometryState();
    cameraRef->updateVectors();
    Ray ray = CameraRaySampler(*cameraRef).generateRay(x, y);
    int selection = gizmoRef->pickRing(ray);

    active = selection != RotateGizmo::NULL_GROUP;
    return selection;
}
