#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"

CameraControllerAquynza::CameraControllerAquynza(Camera* cameraRef)
    : cameraRef(cameraRef), oldMouseX(0), oldMouseY(0), deltaMovement(0.25)
{
}

double CameraControllerAquynza::getDeltaMovement() const
{
    return deltaMovement;
}

void CameraControllerAquynza::setDeltaMovement(double val)
{
    deltaMovement = val;
}

/**
Turns the camera, in place, by the given changes of its Euler angles.
*/
void CameraControllerAquynza::turn(double yawChange, double pitchChange, double rollChange)
{
    setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(),
        turned(cameraRef->getRotation(), yawChange, pitchChange, rollChange));
}

BOOLEAN CameraControllerAquynza::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(cameraRef->getFov());

    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_UP:
        turn(0, -angleStep, 0);
        return TRUE;
      case KeyEvent::KEY_DOWN:
        turn(0, angleStep, 0);
        return TRUE;
      case KeyEvent::KEY_LEFT:
        turn(angleStep, 0, 0);
        return TRUE;
      case KeyEvent::KEY_RIGHT:
        turn(-angleStep, 0, 0);
        return TRUE;
      case KeyEvent::KEY_S:
        turn(0, 0, -Math::toRadians(5));
        return TRUE;
      case KeyEvent::KEY_s:
        turn(0, 0, Math::toRadians(5));
        return TRUE;

      case KeyEvent::KEY_x:
        translate(cameraRef, -deltaMovement, 0, 0);
        return TRUE;
      case KeyEvent::KEY_X:
        translate(cameraRef, deltaMovement, 0, 0);
        return TRUE;
      case KeyEvent::KEY_y:
        translate(cameraRef, 0, -deltaMovement, 0);
        return TRUE;
      case KeyEvent::KEY_Y:
        translate(cameraRef, 0, deltaMovement, 0);
        return TRUE;
      case KeyEvent::KEY_z:
        translate(cameraRef, 0, 0, -deltaMovement);
        return TRUE;
      case KeyEvent::KEY_Z:
        translate(cameraRef, 0, 0, deltaMovement);
        return TRUE;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", cameraRef->toString().c_str());
        return FALSE;

      default:
        return changeViewVolumeWithKey(cameraRef, keyEvent.getKeycode());
    }
}

BOOLEAN CameraControllerAquynza::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerAquynza::processMousePressedEvent(const MouseEvent& e)
{
    oldMouseX = e.getX();
    oldMouseY = e.getY();
    return FALSE;
}

BOOLEAN CameraControllerAquynza::processMouseReleasedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerAquynza::processMouseClickedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerAquynza::processMouseMovedEvent(const MouseEvent&)
{
    return FALSE;
}

/**
Turns the camera around its up axis by -0.01 radians per unit of the
horizontal change of the mouse, after turning it around its left axis by
0.01 radians per unit of the vertical change.
*/
void CameraControllerAquynza::turnWithDrag(int deltaX, int deltaY)
{
    Matrix4x4d R = cameraRef->getRotation();
    Vector3Dd left = axis(R, 1);
    Vector3Dd up = axis(R, 2);

    R = Matrix4x4d().axisRotation(0.01 * deltaY,
        left.x(), left.y(), left.z()).multiply(R);
    R = Matrix4x4d().axisRotation(-0.01 * deltaX,
        up.x(), up.y(), up.z()).multiply(R);
    setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(), R);
}

BOOLEAN CameraControllerAquynza::processMouseDraggedEvent(const MouseEvent& e)
{
    int deltaX = clampDragDelta(e.getX() - oldMouseX);
    int deltaY = clampDragDelta(e.getY() - oldMouseY);
    int modifiers = e.getModifiers();

    oldMouseX = e.getX();
    oldMouseY = e.getY();

    if ( (modifiers & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        turnWithDrag(deltaX, deltaY);
        return TRUE;
    }
    if ( (modifiers & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        moveWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
        return TRUE;
    }
    if ( (modifiers & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        advanceWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
        return TRUE;
    }
    return FALSE;
}

BOOLEAN CameraControllerAquynza::processMouseWheelEvent(const MouseEvent& e)
{
    changeViewVolume(cameraRef, e.getClicks());
    return e.getClicks() != 0;
}

Camera* CameraControllerAquynza::getCamera()
{
    return cameraRef;
}

void CameraControllerAquynza::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

const Class CameraControllerAquynza::CLASS = { "CameraControllerAquynza", &CameraController::CLASS };

const Class *
CameraControllerAquynza::getClass() const
{
    return &CLASS;
}
