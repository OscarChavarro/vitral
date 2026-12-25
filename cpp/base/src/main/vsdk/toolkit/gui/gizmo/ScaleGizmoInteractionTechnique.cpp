#include <cmath>

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

namespace {
/// Below this distance (in pixels) from the projected origin, the drag
/// ratio is not measured (it would be too sensitive, or undefined at 0)
const double MIN_DRAG_DISTANCE = 4.0;
}

ScaleGizmoInteractionTechnique::ScaleGizmoInteractionTechnique(
    ScaleGizmo* gizmoRef)
    : gizmoRef(gizmoRef), active(false)
{
    endGesture();
}

ScaleGizmo* ScaleGizmoInteractionTechnique::getGizmo() const
{
    return gizmoRef;
}

bool ScaleGizmoInteractionTechnique::isActive() const
{
    return active;
}

Viewport* ScaleGizmoInteractionTechnique::getDragViewport() const
{
    return dragViewportRef;
}

bool ScaleGizmoInteractionTechnique::isInputGizmoKey(const KeyEvent& keyEvent)
{
    return gizmoRef->getInputGizmo()->consumesKey(keyEvent);
}

bool ScaleGizmoInteractionTechnique::processKeyPressedEvent(
    const KeyEvent& keyEvent)
{
    return gizmoRef->processKeyPressedEvent(keyEvent);
}

bool ScaleGizmoInteractionTechnique::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}

bool ScaleGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e, Viewport* viewportRef)
{
    bool changed = processMousePressedEvent(e);

    dragViewportRef = isDragging() ? viewportRef : nullptr;
    return changed;
}

bool ScaleGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e)
{
    endGesture();

    int selection = calculateSelection(e.getX(), e.getY());

    if ( selection != ScaleGizmo::NULL_GROUP ) {
        gizmoRef->setVolatileSelection(selection);
        dragGroup = selection;
        dragStartScale = gizmoRef->getScale();
        hasDragStartScale = true;
        dragStartDistance = distanceToOrigin(e.getX(), e.getY());
    }
    return false;
}

bool ScaleGizmoInteractionTechnique::isDragging() const
{
    return dragGroup != ScaleGizmo::NULL_GROUP;
}

bool ScaleGizmoInteractionTechnique::processMouseReleasedEvent(
    const MouseEvent&)
{
    endGesture();
    return false;
}

bool ScaleGizmoInteractionTechnique::processMouseClickedEvent(
    const MouseEvent& e)
{
    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    if ( selection == ScaleGizmo::NULL_GROUP ) {
        selection = previousSelection;
    }
    gizmoRef->setPersistentSelection(selection);

    return selection != previousSelection;
}

bool ScaleGizmoInteractionTechnique::processMouseMovedEvent(
    const MouseEvent& e)
{
    if ( isDragging() ) {
        // The selection of the gizmo is fixed while dragging
        return false;
    }

    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    gizmoRef->setVolatileSelection(selection);

    return selection != previousSelection;
}

bool ScaleGizmoInteractionTechnique::processMouseDraggedEvent(
    const MouseEvent& e)
{
    if ( !isDragging() || !hasDragStartScale ) {
        return false;
    }

    double distance = distanceToOrigin(e.getX(), e.getY());
    double ratio = dragStartDistance >= MIN_DRAG_DISTANCE ?
        distance/dragStartDistance : 1.0;
    Vector3Dd newScale(
        scaledIfIncluded(0, ratio),
        scaledIfIncluded(1, ratio),
        scaledIfIncluded(2, ratio));

    gizmoRef->getInputGizmo()->cancelEditing();
    gizmoRef->setScale(newScale);
    return true;
}

bool ScaleGizmoInteractionTechnique::processMouseWheelEvent(const MouseEvent&)
{
    return false;
}

double ScaleGizmoInteractionTechnique::scaledIfIncluded(int axis,
                                                        double ratio) const
{
    double value;

    switch ( axis ) {
      case 0:
        value = dragStartScale.x();
        break;
      case 1:
        value = dragStartScale.y();
        break;
      default:
        value = dragStartScale.z();
        break;
    }

    return ScaleGizmo::groupIncludesAxis(dragGroup, axis) ?
        value*ratio : value;
}

void ScaleGizmoInteractionTechnique::endGesture()
{
    dragViewportRef = nullptr;
    dragGroup = ScaleGizmo::NULL_GROUP;
    hasDragStartScale = false;
    dragStartScale = Vector3Dd();
    dragStartDistance = 0.0;
}

int ScaleGizmoInteractionTechnique::calculateSelection(int x, int y)
{
    /// BORROW: result of `ScaleGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();

    if ( cameraRef == nullptr ) {
        active = false;
        return ScaleGizmo::NULL_GROUP;
    }
    cameraRef->updateVectors();

    Ray ray = CameraRaySampler(*cameraRef).generateRay(x, y);
    int selection = gizmoRef->pickElement(ray);

    active = selection != ScaleGizmo::NULL_GROUP;

    return selection;
}

double ScaleGizmoInteractionTechnique::distanceToOrigin(int x, int y)
{
    /// BORROW: result of `ScaleGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();

    if ( cameraRef == nullptr ) {
        return 0.0;
    }
    cameraRef->updateVectors();

    Vector3Dd projected;

    if ( !cameraRef->projectPointUsingRayMethod(gizmoRef->getPosition(),
                                             &projected) ) {
        return 0.0;
    }

    double dx = x - projected.x();
    double dy = y - projected.y();

    return std::sqrt(dx*dx + dy*dy);
}
