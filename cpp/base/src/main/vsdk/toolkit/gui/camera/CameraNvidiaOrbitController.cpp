#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/camera/CameraNvidiaOrbitController.h"

const double CameraNvidiaOrbitController::LARGEST_PITCH = 1.55;

/**
@return the rotation of a camera with those angles, with its front, left and
up axes as columns
*/
static Matrix4x4d rotationOf(double yaw, double pitch)
{
    double sy = std::sin(yaw);
    double cy = std::cos(yaw);
    double sp = std::sin(pitch);
    double cp = std::cos(pitch);

    return Matrix4x4d()
        .withVal(0, 0, -sy * cp).withVal(0, 1, -cy).withVal(0, 2, sy * sp)
        .withVal(1, 0, sp).withVal(1, 1, 0).withVal(1, 2, cp)
        .withVal(2, 0, -cy * cp).withVal(2, 1, sy).withVal(2, 2, cy * sp);
}

CameraNvidiaOrbitController::CameraNvidiaOrbitController(Camera* cameraRef,
    const Vector3Dd& target, double distance)
    : cameraRef(cameraRef), target(target), startTarget(target), yaw(0), pitch(0),
      distance(distance), startDistance(distance), closestDistance(60),
      furthestDistance(3000), oldMouseX(0), oldMouseY(0)
{
    updateCamera();
}

void CameraNvidiaOrbitController::placeCamera(Camera* cameraRef, const Vector3Dd& position,
    double yaw, double pitch)
{
    cameraRef->setPosition(position);
    cameraRef->setRotation(rotationOf(yaw, pitch));
}

void CameraNvidiaOrbitController::updateCamera()
{
    Matrix4x4d R = rotationOf(yaw, pitch);
    setPose(cameraRef, target.subtract(axis(R, 0).multiply(distance)), target, R);
}

void CameraNvidiaOrbitController::restart()
{
    target = startTarget;
    yaw = 0;
    pitch = 0;
    distance = startDistance;
    updateCamera();
}

void CameraNvidiaOrbitController::rotate(double right, double down)
{
    yaw = std::fmod(yaw - right * java::Math::PI, 2 * java::Math::PI);
    pitch = java::Math::max(-LARGEST_PITCH,
        java::Math::min(LARGEST_PITCH, pitch - down * java::Math::PI));
    updateCamera();
}

void CameraNvidiaOrbitController::approach(double down)
{
    distance = java::Math::max(closestDistance,
        java::Math::min(furthestDistance, distance * std::exp(2 * down)));
    updateCamera();
}

void CameraNvidiaOrbitController::slide(double right, double down, double aspect)
{
    double height = 2 * distance * std::tan(java::Math::toRadians(cameraRef->getFov()) / 2);
    Matrix4x4d R = rotationOf(yaw, pitch);
    target = target.add(axis(R, 1).multiply(right * height * aspect))
        .add(axis(R, 2).multiply(down * height));
    updateCamera();
}

Vector3Dd CameraNvidiaOrbitController::getTarget() const
{
    return target;
}

double CameraNvidiaOrbitController::getDistance() const
{
    return distance;
}

double CameraNvidiaOrbitController::getYaw() const
{
    return yaw;
}

double CameraNvidiaOrbitController::getPitch() const
{
    return pitch;
}

void CameraNvidiaOrbitController::setDistanceLimits(double closest, double furthest)
{
    closestDistance = closest;
    furthestDistance = furthest;
}

bool CameraNvidiaOrbitController::processKeyPressedEvent(const KeyEvent&)
{
    return false;
}

bool CameraNvidiaOrbitController::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}

bool CameraNvidiaOrbitController::processMousePressedEvent(const MouseEvent& e)
{
    oldMouseX = e.getX();
    oldMouseY = e.getY();
    return false;
}

bool CameraNvidiaOrbitController::processMouseReleasedEvent(const MouseEvent&)
{
    return false;
}

bool CameraNvidiaOrbitController::processMouseClickedEvent(const MouseEvent&)
{
    return false;
}

bool CameraNvidiaOrbitController::processMouseMovedEvent(const MouseEvent&)
{
    return false;
}

bool CameraNvidiaOrbitController::processMouseDraggedEvent(const MouseEvent& e)
{
    // An empty viewport (i.e. a minimized window) is taken as one pixel
    double width = java::Math::max(1.0, cameraRef->getViewportXSize());
    double height = java::Math::max(1.0, cameraRef->getViewportYSize());
    double right = (e.getX() - oldMouseX) / width;
    double down = (e.getY() - oldMouseY) / height;
    int modifiers = e.getModifiers();

    oldMouseX = e.getX();
    oldMouseY = e.getY();

    if ( (modifiers & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        rotate(right, down);
        return true;
    }
    if ( (modifiers & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        slide(right, down, width / height);
        return true;
    }
    if ( (modifiers & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        approach(down);
        return true;
    }
    return false;
}

bool CameraNvidiaOrbitController::processMouseWheelEvent(const MouseEvent&)
{
    return false;
}

Camera* CameraNvidiaOrbitController::getCamera()
{
    return cameraRef;
}

void CameraNvidiaOrbitController::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
    updateCamera();
}

void CameraNvidiaOrbitController::setDeltaMovement(double)
{
}
