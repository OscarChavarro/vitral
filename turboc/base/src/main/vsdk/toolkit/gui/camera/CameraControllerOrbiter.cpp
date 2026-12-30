#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/camera/CameraControllerOrbiter.h"

CameraControllerOrbiter::CameraControllerOrbiter(Camera* cameraRef)
    : cameraRef(cameraRef), oldMouseX(0), oldMouseY(0), deltaMovement(0.25),
      pointOfInterest(0, 0, 0)
{
}

double CameraControllerOrbiter::getDeltaMovement() const
{
    return deltaMovement;
}

void CameraControllerOrbiter::setDeltaMovement(double val)
{
    deltaMovement = val;
}

Vector3Dd CameraControllerOrbiter::getPointOfInterest() const
{
    return pointOfInterest;
}

void CameraControllerOrbiter::setPointOfInterest(const Vector3Dd& pointOfInterest)
{
    this->pointOfInterest = pointOfInterest;
}

/**
Turns the camera position around the point of interest: by the pitch
change around its left axis, then by the yaw change around its up axis,
and makes it look at the point.
@return FALSE, changing nothing, when the camera is at the point of
interest or would look along its up axis
*/
BOOLEAN CameraControllerOrbiter::orbitAroundPointOfInterest(double yawDelta, double pitchDelta)
{
    Vector3Dd eyePosition = cameraRef->getPosition();
    Vector3Dd offset = eyePosition.subtract(pointOfInterest);

    if ( offset.length() < 1e-9 ) {
        return FALSE;
    }

    Matrix4x4d R = cameraRef->getRotation();
    Vector3Dd axisLeft = axis(R, 1).normalized();
    Vector3Dd axisUp = axis(R, 2).normalized();

    if ( fabs(pitchDelta) > 0 ) {
        offset = Matrix4x4d().axisRotation(pitchDelta,
            axisLeft.x(), axisLeft.y(), axisLeft.z()).multiply(offset);
    }
    if ( fabs(yawDelta) > 0 ) {
        offset = Matrix4x4d().axisRotation(yawDelta,
            axisUp.x(), axisUp.y(), axisUp.z()).multiply(offset);
    }

    Vector3Dd newEyePosition = pointOfInterest.add(offset);
    Vector3Dd newFrontDirection =
        pointOfInterest.subtract(newEyePosition).normalized();
    if ( fabs(newFrontDirection.dotProduct(cameraRef->getUp())) > 0.99999 ) {
        return FALSE;
    }

    cameraRef->setPosition(newEyePosition);
    cameraRef->setFocusedPositionMaintainingOrthogonality(pointOfInterest);
    return TRUE;
}

/**
Moves the camera by the given distances along the axes, and the point of
interest to its new focused position.
*/
void CameraControllerOrbiter::translateWithPointOfInterest(double dx, double dy, double dz)
{
    pointOfInterest = translate(cameraRef, dx, dy, dz);
}

BOOLEAN CameraControllerOrbiter::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(cameraRef->getFov());

    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_UP:
        return orbitAroundPointOfInterest(0, -angleStep);
      case KeyEvent::KEY_DOWN:
        return orbitAroundPointOfInterest(0, angleStep);
      case KeyEvent::KEY_LEFT:
        return orbitAroundPointOfInterest(angleStep, 0);
      case KeyEvent::KEY_RIGHT:
        return orbitAroundPointOfInterest(-angleStep, 0);
      case KeyEvent::KEY_S:
        setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(),
            turned(cameraRef->getRotation(), 0, 0, -Math::toRadians(5)));
        return TRUE;
      case KeyEvent::KEY_s:
        setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(),
            turned(cameraRef->getRotation(), 0, 0, Math::toRadians(5)));
        return TRUE;

      case KeyEvent::KEY_x:
        translateWithPointOfInterest(-deltaMovement, 0, 0);
        return TRUE;
      case KeyEvent::KEY_X:
        translateWithPointOfInterest(deltaMovement, 0, 0);
        return TRUE;
      case KeyEvent::KEY_y:
        translateWithPointOfInterest(0, -deltaMovement, 0);
        return TRUE;
      case KeyEvent::KEY_Y:
        translateWithPointOfInterest(0, deltaMovement, 0);
        return TRUE;
      case KeyEvent::KEY_z:
        translateWithPointOfInterest(0, 0, -deltaMovement);
        return TRUE;
      case KeyEvent::KEY_Z:
        translateWithPointOfInterest(0, 0, deltaMovement);
        return TRUE;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", cameraRef->toString().c_str());
        return FALSE;

      default:
        return changeViewVolumeWithKey(cameraRef, keyEvent.getKeycode());
    }
}

BOOLEAN CameraControllerOrbiter::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMousePressedEvent(const MouseEvent& e)
{
    oldMouseX = e.getX();
    oldMouseY = e.getY();
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMouseReleasedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMouseClickedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMouseMovedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMouseDraggedEvent(const MouseEvent& e)
{
    int deltaX = clampDragDelta(e.getX() - oldMouseX);
    int deltaY = clampDragDelta(e.getY() - oldMouseY);
    int modifiers = e.getModifiers();

    oldMouseX = e.getX();
    oldMouseY = e.getY();

    if ( (modifiers & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        return orbitAroundPointOfInterest(-0.01 * deltaX, 0.01 * deltaY);
    }
    if ( (modifiers & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        pointOfInterest = moveWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
        return TRUE;
    }
    if ( (modifiers & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        advanceWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
        return TRUE;
    }
    return FALSE;
}

BOOLEAN CameraControllerOrbiter::processMouseWheelEvent(const MouseEvent& e)
{
    changeViewVolume(cameraRef, e.getClicks());
    return e.getClicks() != 0;
}

Camera* CameraControllerOrbiter::getCamera()
{
    return cameraRef;
}

void CameraControllerOrbiter::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

const Class CameraControllerOrbiter::CLASS = { "CameraControllerOrbiter", &CameraController::CLASS };

const Class *
CameraControllerOrbiter::getClass() const
{
    return &CLASS;
}
