#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"

const double CameraController::EPSILON = 0.0001;

double CameraController::angleStepForFov(double fov)
{
    if ( fov > 90 ) return Math::toRadians(10);
    if ( fov > 45 ) return Math::toRadians(5);
    if ( fov > 15 ) return Math::toRadians(2.5);
    if ( fov > 5 ) return Math::toRadians(1);
    return Math::toRadians(0.1);
}

double CameraController::augmentLogarithmic(double val)
{
    if ( val < 0.001 ) return val + 0.0001;
    if ( val < 0.01 ) return val + 0.001;
    if ( val < 0.1 - EPSILON ) return val + 0.01;
    if ( val < 1 - EPSILON ) return val + 0.1;
    if ( val < 10 - EPSILON ) return val + 1;
    if ( val < 100 - EPSILON ) return val + 10;
    if ( val < 1000 - EPSILON ) return val + 100;
    if ( val < 10000 - EPSILON ) return val + 1000;
    if ( val < 100000 - EPSILON ) return val + 10000;
    if ( val < 1000000 - EPSILON ) return val + 100000;
    if ( val < 10000000 - EPSILON ) return val * 2;
    return 10000000;
}

double CameraController::diminishLogarithmic(double val)
{
    if ( val > 10000000 + EPSILON ) return val / 2;
    if ( val > 1000000 + EPSILON ) return val - 1000000;
    if ( val > 100000 + EPSILON ) return val - 100000;
    if ( val > 10000 + EPSILON ) return val - 10000;
    if ( val > 1000 + EPSILON ) return val - 1000;
    if ( val > 100 + EPSILON ) return val - 100;
    if ( val > 10 + EPSILON ) return val - 10;
    if ( val > 1 + EPSILON ) return val - 1;
    if ( val > 0.1 + EPSILON ) return val - 0.1;
    if ( val > 0.01 + EPSILON ) return val - 0.01;
    if ( val > 0.001 + EPSILON ) return val - 0.001;
    if ( val > 0.0001 + EPSILON ) return val - 0.0001;
    return 0.0001;
}

double CameraController::widenFov(double fov, int steps)
{
    if ( fov < 0.1 - EPSILON ) return fov + 0.1 * steps;
    if ( fov < 1 - EPSILON ) return fov + steps;
    if ( fov < 175 - EPSILON ) return fov + 5 * steps;
    return fov;
}

double CameraController::narrowFov(double fov, int steps)
{
    if ( fov > 5 + EPSILON ) return fov - 5 * steps;
    if ( fov > 1 + EPSILON ) return fov - steps;
    if ( fov > 0.1 + EPSILON ) return fov - 0.1 * steps;
    return fov;
}

void CameraController::changeViewVolume(Camera* cameraRef, int clicks)
{
    BOOLEAN orthogonal =
        cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;
    if ( clicks > 0 ) {
        if ( orthogonal ) {
            cameraRef->setOrthogonalZoom(cameraRef->getOrthogonalZoom() / (2 * clicks));
        }
        else {
            cameraRef->setFov(widenFov(cameraRef->getFov(), clicks));
        }
    }
    else if ( clicks < 0 ) {
        if ( orthogonal ) {
            cameraRef->setOrthogonalZoom(cameraRef->getOrthogonalZoom() * (-2 * clicks));
        }
        else {
            cameraRef->setFov(narrowFov(cameraRef->getFov(), -clicks));
        }
    }
}

BOOLEAN CameraController::changeViewVolumeWithKey(Camera* cameraRef, int keycode)
{
    switch ( keycode ) {
      case KeyEvent::KEY_A:
        changeViewVolume(cameraRef, 1);
        return TRUE;
      case KeyEvent::KEY_a:
        changeViewVolume(cameraRef, -1);
        return TRUE;
      case KeyEvent::KEY_N:
        cameraRef->setNearPlaneDistance(augmentLogarithmic(cameraRef->getNearPlaneDistance()));
        return TRUE;
      case KeyEvent::KEY_n:
        cameraRef->setNearPlaneDistance(diminishLogarithmic(cameraRef->getNearPlaneDistance()));
        return TRUE;
      case KeyEvent::KEY_F:
        cameraRef->setFarPlaneDistance(augmentLogarithmic(cameraRef->getFarPlaneDistance()));
        return TRUE;
      case KeyEvent::KEY_f:
        cameraRef->setFarPlaneDistance(diminishLogarithmic(cameraRef->getFarPlaneDistance()));
        return TRUE;
      case KeyEvent::KEY_p:
        cameraRef->setProjectionMode(otherProjectionMode(cameraRef->getProjectionMode()));
        return TRUE;
      default:
        return FALSE;
    }
}

int CameraController::otherProjectionMode(int projectionMode)
{
    if ( projectionMode == Camera::PROJECTION_MODE_PERSPECTIVE ) {
        return Camera::PROJECTION_MODE_ORTHOGONAL;
    }
    return Camera::PROJECTION_MODE_PERSPECTIVE;
}

Matrix4x4d CameraController::turned(const Matrix4x4d& R,
    double yawChange, double pitchChange, double rollChange)
{
    double yaw = R.obtainEulerYawAngle() + yawChange;
    double pitch = R.obtainEulerPitchAngle() + pitchChange;
    double roll = R.obtainEulerRollAngle() + rollChange;

    if ( pitch < Math::toRadians(-90) ) {
        pitch = Math::toRadians(-90);
    }
    if ( pitch > Math::toRadians(90) ) {
        pitch = Math::toRadians(90);
    }
    return R.eulerAnglesRotation(yaw, pitch, roll);
}

Vector3Dd CameraController::axis(const Matrix4x4d& R, int column)
{
    return Vector3Dd(R.get(0, column), R.get(1, column), R.get(2, column));
}

void CameraController::setPose(Camera* cameraRef, const Vector3Dd& eyePosition,
    const Vector3Dd& focusedPosition, const Matrix4x4d& R)
{
    cameraRef->setPosition(eyePosition);
    cameraRef->setFocusedPositionMaintainingOrthogonality(focusedPosition);
    cameraRef->setRotation(R);
}

Vector3Dd CameraController::translate(Camera* cameraRef, double dx, double dy, double dz)
{
    Vector3Dd eyePosition = cameraRef->getPosition();
    Vector3Dd focusedPosition = cameraRef->getFocusedPosition();
    eyePosition = Vector3Dd(eyePosition.x() + dx,
        eyePosition.y() + dy, eyePosition.z() + dz);
    focusedPosition = Vector3Dd(focusedPosition.x() + dx,
        focusedPosition.y() + dy, focusedPosition.z() + dz);
    setPose(cameraRef, eyePosition, focusedPosition, cameraRef->getRotation());
    return focusedPosition;
}

int CameraController::clampDragDelta(int delta)
{
    if ( delta > MAXIMUM_DRAG_DELTA ) return MAXIMUM_DRAG_DELTA;
    if ( delta < -MAXIMUM_DRAG_DELTA ) return -MAXIMUM_DRAG_DELTA;
    return delta;
}

Vector3Dd CameraController::moveWithDrag(Camera* cameraRef, int deltaX, int deltaY, double step)
{
    Matrix4x4d R = cameraRef->getRotation();
    Vector3Dd left = axis(R, 1);
    Vector3Dd up = axis(R, 2);
    Vector3Dd eyePosition = cameraRef->getPosition()
        .subtract(left.multiply(step * deltaX))
        .subtract(up.multiply(step * deltaY));
    Vector3Dd focusedPosition = cameraRef->getFocusedPosition()
        .subtract(left.multiply(step * deltaX))
        .subtract(up.multiply(step * deltaY));
    setPose(cameraRef, eyePosition, focusedPosition, R);
    return focusedPosition;
}

void CameraController::advanceWithDrag(Camera* cameraRef, int deltaX, int deltaY, double step)
{
    Matrix4x4d R = cameraRef->getRotation();
    Vector3Dd front = axis(R, 0);
    Vector3Dd eyePosition = cameraRef->getPosition()
        .subtract(front.multiply(step * deltaY));
    Matrix4x4d roll = Matrix4x4d().axisRotation(0.01 * deltaX,
        front.x(), front.y(), front.z());
    setPose(cameraRef, eyePosition, cameraRef->getFocusedPosition(),
        roll.multiply(R));
}

const Class CameraController::CLASS = { "CameraController", &Controller::CLASS };

const Class *
CameraController::getClass() const
{
    return &CLASS;
}
