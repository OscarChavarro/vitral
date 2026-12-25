#include <cfloat>
#include <cmath>
#include <cstring>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

namespace {
const double KEY_MOVEMENT_STEP = 0.1;

/// Events received after a cursor warp request and before the cursor
/// arrives to its new position still have the old position: they are
/// ignored, up to this number of them (if the warp never happens, cursor
/// wrapping is given up for the rest of the gesture)
const int MAX_STALE_EVENTS_AFTER_WARP = 20;
const int MIN_WARP_ARRIVAL_TOLERANCE = 8;

/// sin^2 of the minimum angle (10 degrees) between an axis and the view ray
const double AXIS_PARALLEL_TO_RAY_LIMIT =
    std::pow(std::sin(10.0 * M_PI / 180.0), 2);

/// Interaction techniques used to move the gizmo depending on the group
const int MOVE_ALONG_AXIS = 1;
const int MOVE_OVER_PLANE = 2;

int floorMod(int x, int y)
{
    int m = x % y;
    return m < 0 ? m + y : m;
}
}

TranslateGizmoInteractionTechnique::TranslateGizmoInteractionTechnique(
    TranslateGizmo* gizmoRef)
    : gizmoRef(gizmoRef), active(false), cursorWrapEnabled(false)
{
    endGesture();
}

TranslateGizmo* TranslateGizmoInteractionTechnique::getGizmo() const
{
    return gizmoRef;
}

bool TranslateGizmoInteractionTechnique::isInputGizmoKey(
    const KeyEvent& keyEvent)
{
    return gizmoRef->getInputGizmo()->consumesKey(keyEvent);
}

bool TranslateGizmoInteractionTechnique::isActive() const
{
    return active;
}

Viewport* TranslateGizmoInteractionTechnique::getDragViewport() const
{
    return dragViewportRef;
}

void TranslateGizmoInteractionTechnique::setCursorWrapEnabled(
    bool cursorWrapEnabled)
{
    this->cursorWrapEnabled = cursorWrapEnabled;
}

bool TranslateGizmoInteractionTechnique::isCursorWrapEnabled() const
{
    return cursorWrapEnabled;
}

bool TranslateGizmoInteractionTechnique::consumeCursorWarp(
    CursorWarp* outWarpRef)
{
    bool hadWarp = hasPendingWarp;

    if ( hadWarp && outWarpRef != nullptr ) {
        *outWarpRef = pendingWarp;
    }
    hasPendingWarp = false;
    return hadWarp;
}

bool TranslateGizmoInteractionTechnique::processMouseEvent(const MouseEvent&)
{
    return false;
}

bool TranslateGizmoInteractionTechnique::processKeyPressedEvent(
    const KeyEvent& keyEvent)
{
    bool updateNeeded = false;

    gizmoRef->setSelectedResizing(true);
    gizmoRef->updateGeometryState();

    /// BORROW: result of `TranslateGizmo::getInputGizmo`; valid in this function; never deleted
    /// here.
    InputGizmo* inputGizmoRef = gizmoRef->getInputGizmo();

    if ( inputGizmoRef->processKeyPressedEvent(keyEvent) ) {
        if ( inputGizmoRef->consumeCommit() ) {
            java::ArrayList<double> target = inputGizmoRef->getValuesWithEdits();

            inputGizmoRef->cancelEditing();
            gizmoRef->setPosition(Vector3Dd(target.get(0), target.get(1), target.get(2)));
            return true;
        }
        return false;
    }

    if ( keyEvent.getUnicodeId() != KeyEvent::KEY_NONE ) {
        Vector3Dd p = gizmoRef->getPosition();
        bool isMovementKey = std::strchr("xXyYzZ", keyEvent.getUnicodeId()) != nullptr;

        if ( isMovementKey ) {
            gizmoRef->getInputGizmo()->cancelEditing();
        }

        switch ( keyEvent.getUnicodeId() ) {
          case 'x':
            gizmoRef->setPosition(Vector3Dd(p.x() - KEY_MOVEMENT_STEP, p.y(), p.z()));
            updateNeeded = true;
            break;
          case 'X':
            gizmoRef->setPosition(Vector3Dd(p.x() + KEY_MOVEMENT_STEP, p.y(), p.z()));
            updateNeeded = true;
            break;
          case 'y':
            gizmoRef->setPosition(Vector3Dd(p.x(), p.y() - KEY_MOVEMENT_STEP, p.z()));
            updateNeeded = true;
            break;
          case 'Y':
            gizmoRef->setPosition(Vector3Dd(p.x(), p.y() + KEY_MOVEMENT_STEP, p.z()));
            updateNeeded = true;
            break;
          case 'z':
            gizmoRef->setPosition(Vector3Dd(p.x(), p.y(), p.z() - KEY_MOVEMENT_STEP));
            updateNeeded = true;
            break;
          case 'Z':
            gizmoRef->setPosition(Vector3Dd(p.x(), p.y(), p.z() + KEY_MOVEMENT_STEP));
            updateNeeded = true;
            break;
          default:
            break;
        }
    }

    return updateNeeded;
}

bool TranslateGizmoInteractionTechnique::processKeyReleasedEvent(
    const KeyEvent&)
{
    return false;
}

bool TranslateGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e, Viewport* viewportRef)
{
    bool changed = processMousePressedEvent(e);

    if ( viewportRef != nullptr &&
         gizmoRef->getCurrentSelection() != TranslateGizmo::NULL_GROUP ) {
        dragViewportRef = viewportRef;
        dragSelection = gizmoRef->getCurrentSelection();
        lastVirtualX = e.getX();
        lastVirtualY = e.getY();
    }
    return changed;
}

bool TranslateGizmoInteractionTechnique::processMousePressedEvent(
    const MouseEvent& e)
{
    endGesture();
    Vector3Dd p;

    if ( !calculateInteractionPoint(e, &p) ) {
        lastDeltaPosition = Vector3Dd();
    }
    else {
        lastDeltaPosition = p.subtract(gizmoRef->getPosition());
    }
    return false;
}

bool TranslateGizmoInteractionTechnique::processMouseReleasedEvent(
    const MouseEvent&)
{
    endGesture();
    gizmoRef->setSelectedResizing(true);
    gizmoRef->updateGeometryState();
    return true;
}

bool TranslateGizmoInteractionTechnique::processMouseClickedEvent(
    const MouseEvent& e)
{
    gizmoRef->setSelectedResizing(true);
    gizmoRef->updateGeometryState();

    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    if ( selection == TranslateGizmo::NULL_GROUP ) {
        selection = previousSelection;
    }
    gizmoRef->setPersistentSelection(selection);

    return selection != previousSelection;
}

bool TranslateGizmoInteractionTechnique::processMouseMovedEvent(
    const MouseEvent& e)
{
    if ( dragViewportRef != nullptr ) {
        // The selection of the gizmo is fixed while dragging. Moved events
        // still can come (i.e. when the cursor is placed by the caller)
        // and they inform the cursor arrived to its new position
        checkWarpArrival(e.getX(), e.getY());
        return false;
    }

    gizmoRef->setSelectedResizing(true);
    gizmoRef->updateGeometryState();

    int previousSelection = gizmoRef->getCurrentSelection();
    int selection = calculateSelection(e.getX(), e.getY());

    gizmoRef->setVolatileSelection(selection);

    return selection != previousSelection;
}

bool TranslateGizmoInteractionTechnique::processMouseDraggedEvent(
    const MouseEvent& e)
{
    MouseEvent event = e;

    if ( dragViewportRef != nullptr ) {
        if ( !toVirtualEvent(e, &event) ) {
            // Old event, received before the cursor arrives to its new place
            return false;
        }
    }
    Vector3Dd p;

    if ( !calculateInteractionPoint(event, &p) ) {
        return false;
    }

    gizmoRef->getInputGizmo()->cancelEditing();
    gizmoRef->setPosition(p.subtract(lastDeltaPosition));
    gizmoRef->setSelectedResizing(false);
    return true;
}

bool TranslateGizmoInteractionTechnique::processMouseWheelEvent(
    const MouseEvent&)
{
    return false;
}

void TranslateGizmoInteractionTechnique::endGesture()
{
    dragViewportRef = nullptr;
    dragSelection = TranslateGizmo::NULL_GROUP;
    wrappingSuspended = false;
    wrapOffsetX = 0;
    wrapOffsetY = 0;
    lastVirtualX = 0;
    lastVirtualY = 0;
    awaitingWarp = false;
    warpTargetX = 0;
    warpTargetY = 0;
    staleEvents = 0;
    hasPendingWarp = false;
}

bool TranslateGizmoInteractionTechnique::checkWarpArrival(int x, int y)
{
    if ( !awaitingWarp ) {
        return true;
    }
    int minSize = dragViewportRef->getPixelSizeX() < dragViewportRef->getPixelSizeY() ?
        dragViewportRef->getPixelSizeX() : dragViewportRef->getPixelSizeY();
    int tolerance = MIN_WARP_ARRIVAL_TOLERANCE > minSize / 4 ?
        MIN_WARP_ARRIVAL_TOLERANCE : minSize / 4;

    if ( std::abs(x - warpTargetX) <= tolerance &&
         std::abs(y - warpTargetY) <= tolerance ) {
        awaitingWarp = false;
        return true;
    }
    return false;
}

bool TranslateGizmoInteractionTechnique::toVirtualEvent(
    const MouseEvent& e, MouseEvent* outVirtualRef)
{
    int x = e.getX();
    int y = e.getY();
    int width = dragViewportRef->getPixelSizeX();
    int height = dragViewportRef->getPixelSizeY();

    if ( awaitingWarp ) {
        if ( checkWarpArrival(x, y) ) {
            // Cursor already at its new place
        }
        else if ( ++staleEvents > MAX_STALE_EVENTS_AFTER_WARP ) {
            // The cursor was not placed: go on without wrapping, keeping
            // the continuity of the virtual coordinates
            wrappingSuspended = true;
            awaitingWarp = false;
            wrapOffsetX = lastVirtualX - x;
            wrapOffsetY = lastVirtualY - y;
        }
        else {
            return false;
        }
    }

    int virtualX = x + wrapOffsetX;
    int virtualY = y + wrapOffsetY;

    if ( cursorWrapEnabled && !wrappingSuspended && width > 0 && height > 0 &&
         (x < 0 || x >= width || y < 0 || y >= height) ) {
        int wrappedX = floorMod(x, width);
        int wrappedY = floorMod(y, height);

        // The virtual position does not change: only the real one does
        wrapOffsetX += x - wrappedX;
        wrapOffsetY += y - wrappedY;
        warpTargetX = wrappedX;
        warpTargetY = wrappedY;
        awaitingWarp = true;
        staleEvents = 0;
        pendingWarp = CursorWarp(wrappedX, wrappedY);
        hasPendingWarp = true;
    }
    lastVirtualX = virtualX;
    lastVirtualY = virtualY;

    MouseEvent virtualEvent;

    virtualEvent.setX(virtualX);
    virtualEvent.setY(virtualY);
    virtualEvent.setButton(e.getButton());
    virtualEvent.setModifiers(e.getModifiers());
    virtualEvent.setClicks(e.getClicks());
    *outVirtualRef = virtualEvent;
    return true;
}

int TranslateGizmoInteractionTechnique::calculateSelection(int x, int y)
{
    /// BORROW: result of `TranslateGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();
    java::ArrayList<SimpleBody*>& elements = gizmoRef->getElements();

    cameraRef->updateVectors();
    Ray r = CameraRaySampler(*cameraRef).generateRay(x, y);
    double nearestDistance = DBL_MAX;
    int nearestElement = -1;
    int index = 1;

    // Box elements are only for display, they do not affect selections
    for ( int i = 0;
          index <= TranslateGizmo::XZX_SEGMENT_ELEMENT && i < elements.size();
          index++, i++ ) {
        r = r.withT(DBL_MAX);
        /// BORROW: element of `elements`; valid in this function; never deleted here.
        SimpleBody* elementRef = elements.get(i);

        /// OWN: deleted in this function.
        Ray* hit = elementRef->getGeometry() != nullptr ?
            elementRef->doIntersectionFirstHit(r) : nullptr;
        if ( hit != nullptr && hit->getT() < nearestDistance ) {
            nearestDistance = hit->getT();
            nearestElement = index;
        }
        delete hit;
    }

    int selection;
    switch ( nearestElement ) {
      case TranslateGizmo::X_AXIS_ELEMENT:
        selection = TranslateGizmo::X_AXIS_GROUP;
        break;
      case TranslateGizmo::Y_AXIS_ELEMENT:
        selection = TranslateGizmo::Y_AXIS_GROUP;
        break;
      case TranslateGizmo::Z_AXIS_ELEMENT:
        selection = TranslateGizmo::Z_AXIS_GROUP;
        break;
      case TranslateGizmo::XYY_SEGMENT_ELEMENT:
      case TranslateGizmo::XYX_SEGMENT_ELEMENT:
        selection = TranslateGizmo::XY_PLANE_GROUP;
        break;
      case TranslateGizmo::YZZ_SEGMENT_ELEMENT:
      case TranslateGizmo::YZY_SEGMENT_ELEMENT:
        selection = TranslateGizmo::YZ_PLANE_GROUP;
        break;
      case TranslateGizmo::XZZ_SEGMENT_ELEMENT:
      case TranslateGizmo::XZX_SEGMENT_ELEMENT:
        selection = TranslateGizmo::XZ_PLANE_GROUP;
        break;
      default:
        selection = TranslateGizmo::NULL_GROUP;
        break;
    }

    active = selection != TranslateGizmo::NULL_GROUP;

    return selection;
}

bool TranslateGizmoInteractionTechnique::calculateInteractionPoint(
    const MouseEvent& e, Vector3Dd* outPointRef)
{
    /// BORROW: result of `TranslateGizmo::getCamera`; valid in this function; never deleted here.
    Camera* cameraRef = gizmoRef->getCamera();
    Vector3Dd v;
    bool hasDirection = true;
    int technique = 0;
    int group = dragViewportRef != nullptr ?
        dragSelection : gizmoRef->getCurrentSelection();

    switch ( group ) {
      case TranslateGizmo::X_AXIS_GROUP:
        v = Vector3Dd(1, 0, 0);
        technique = MOVE_ALONG_AXIS;
        break;
      case TranslateGizmo::Y_AXIS_GROUP:
        v = Vector3Dd(0, 1, 0);
        technique = MOVE_ALONG_AXIS;
        break;
      case TranslateGizmo::Z_AXIS_GROUP:
        v = Vector3Dd(0, 0, 1);
        technique = MOVE_ALONG_AXIS;
        break;
      case TranslateGizmo::XY_PLANE_GROUP:
        v = Vector3Dd(0, 0, 1);
        technique = MOVE_OVER_PLANE;
        break;
      case TranslateGizmo::YZ_PLANE_GROUP:
        v = Vector3Dd(1, 0, 0);
        technique = MOVE_OVER_PLANE;
        break;
      case TranslateGizmo::XZ_PLANE_GROUP:
        v = Vector3Dd(0, 1, 0);
        technique = MOVE_OVER_PLANE;
        break;
      default:
        hasDirection = false;
        break;
    }

    if ( !hasDirection || cameraRef == nullptr ) {
        return false;
    }

    Vector3Dd o = gizmoRef->getPosition();
    int mouseX = e.getX();
    int mouseY = e.getY();

    cameraRef->updateVectors();

    if ( technique == MOVE_OVER_PLANE ) {
        Ray r = CameraRaySampler(*cameraRef).generateRay(mouseX, mouseY);

        if ( r.getDirection().dotProduct(v) > 0 ) {
            v = v.multiply(-1);
        }
        InfinitePlane plane(v, o);
        /// OWN: deleted in this function.
        Ray* hit = plane.doIntersectionFirstHit(r);

        if ( hit == nullptr ) {
            *outPointRef = o;
            return true;
        }
        *outPointRef = hit->getDirection().multiply(hit->getT()).add(hit->getOrigin());
        delete hit;
        return true;
    }

    // Move along an axis: closest point of the axis line to the cursor's
    // projector ray. It depends only on the cursor position (never on its
    // last movement), so it is continuous for perspective and orthogonal
    // cameras alike.
    Ray r = CameraRaySampler(*cameraRef).generateRay(mouseX, mouseY);
    Vector3Dd axis = v.normalized();
    Vector3Dd rayDirection = r.getDirection().normalized();
    Vector3Dd w0 = o.subtract(r.getOrigin());
    double b = axis.dotProduct(rayDirection);
    double denominator = 1.0 - b * b;

    if ( denominator < AXIS_PARALLEL_TO_RAY_LIMIT ) {
        // Looking (almost) along the axis: cursor does not define a point
        return false;
    }

    double s = (b * rayDirection.dotProduct(w0) - axis.dotProduct(w0)) /
        denominator;

    *outPointRef = o.add(axis.multiply(s));
    return true;
}
