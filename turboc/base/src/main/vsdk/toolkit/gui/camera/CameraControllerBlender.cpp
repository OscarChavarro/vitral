#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/camera/CameraControllerBlender.h"

const double CameraControllerBlender::STEP = 100.0;

CameraControllerBlender::CameraControllerBlender(Camera* cameraRef)
    : cameraRef(cameraRef)
{
}

/**
Turns the camera, and its position around the origin, by the angle
(radians) around the axis.
*/
void CameraControllerBlender::turnAroundOrigin(double angle, const Vector3Dd& rotationAxis)
{
    Matrix4x4d turn = Matrix4x4d().axisRotation(angle, rotationAxis);
    setPose(cameraRef, turn.multiply(cameraRef->getPosition()),
        cameraRef->getFocusedPosition(), turn.multiply(cameraRef->getRotation()));
}

/**
Moves the camera, and its focused position, by the given vector.
*/
void CameraControllerBlender::move(const Vector3Dd& translation)
{
    setPose(cameraRef, cameraRef->getPosition().add(translation),
        cameraRef->getFocusedPosition().add(translation), cameraRef->getRotation());
}

/**
Turns the camera by the angle around the axis, or with Ctrl moves it by
`STEP` along the direction.
*/
void CameraControllerBlender::turnOrMove(BOOLEAN control, double angle,
    const Vector3Dd& rotationAxis, const Vector3Dd& direction)
{
    if ( control ) {
        move(direction.multiply(STEP));
    }
    else {
        turnAroundOrigin(angle, rotationAxis);
    }
}

BOOLEAN CameraControllerBlender::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    Matrix4x4d R = cameraRef->getRotation();
    Vector3Dd front = axis(R, 0);
    Vector3Dd left = axis(R, 1);
    Vector3Dd up = axis(R, 2);
    Vector3Dd zAxis(0, 0, 1);
    double angle = Math::toRadians(5);
    BOOLEAN control = (keyEvent.getModifierMask() & KeyEvent::MASK_CTRL) != 0;

    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_NUM5:
        cameraRef->setProjectionMode(otherProjectionMode(cameraRef->getProjectionMode()));
        break;
      case KeyEvent::KEY_NUM4:
        turnOrMove(control, -angle, zAxis, left);
        break;
      case KeyEvent::KEY_NUM6:
        turnOrMove(control, angle, zAxis, left.multiply(-1));
        break;
      case KeyEvent::KEY_NUM2:
        turnOrMove(control, -angle, left, up.multiply(-1));
        break;
      case KeyEvent::KEY_NUM8:
        turnOrMove(control, angle, left, up);
        break;
      case KeyEvent::KEY_NUM1:
        setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(),
            Matrix4x4d());
        break;
      case KeyEvent::KEY_NUMPLUS:
        move(front.multiply(STEP));
        break;
      case KeyEvent::KEY_NUMMINUS:
        move(front.multiply(-STEP));
        break;
      default:
        return FALSE;
    }

    // Heuristic to simulate Blender's orthogonal behavior
    double distance = cameraRef->getPosition().length();
    if ( distance < 0.1 ) {
        cameraRef->setOrthogonalZoom(10);
    }
    else {
        cameraRef->setOrthogonalZoom(1 / distance);
    }
    return TRUE;
}

BOOLEAN CameraControllerBlender::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMousePressedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMouseReleasedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMouseClickedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMouseMovedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMouseDraggedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerBlender::processMouseWheelEvent(const MouseEvent&)
{
    return FALSE;
}

Camera* CameraControllerBlender::getCamera()
{
    return cameraRef;
}

void CameraControllerBlender::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

void CameraControllerBlender::setDeltaMovement(double)
{
}

const Class CameraControllerBlender::CLASS = { "CameraControllerBlender", &CameraController::CLASS };

const Class *
CameraControllerBlender::getClass() const
{
    return &CLASS;
}
