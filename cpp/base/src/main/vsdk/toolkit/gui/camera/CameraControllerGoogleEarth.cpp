#include <cmath>
#include <cstdio>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/gui/camera/CameraControllerGoogleEarth.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

const double CameraControllerGoogleEarth::MINIMUM_HEIGHT = 12;
const double CameraControllerGoogleEarth::MAXIMUM_HEIGHT = 1.0e24;

CameraControllerGoogleEarth::CameraControllerGoogleEarth(Camera* cameraRef)
    : cameraRef(cameraRef), jumpStep(0.00000000000000001), xOld(0), yOld(0)
{
}

double CameraControllerGoogleEarth::getJumpStep() const
{
    return jumpStep;
}

bool CameraControllerGoogleEarth::processMousePressedEvent(const MouseEvent& e)
{
    xOld = e.getX();
    yOld = e.getY();
    cameraRef->updateVectors();
    return false;
}

bool CameraControllerGoogleEarth::processMouseReleasedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerGoogleEarth::processMouseClickedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerGoogleEarth::processMouseMovedEvent(const MouseEvent&)
{
    return false;
}

/**
Finds the point where the ray of the pixel hits the ground plane.
C++ port note: Java returns the point, or null if the ray does not hit;
here the point goes to `pointRef` and the result tells if it hits.
*/
bool CameraControllerGoogleEarth::groundPoint(int x, int y, Vector3Dd* pointRef) const
{
    InfinitePlane ground(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0));
    /// OWN: deleted in this function.
    Ray* hit = ground.doIntersectionFirstHit(CameraRaySampler(*cameraRef).generateRay(x, y));
    if ( hit == nullptr ) {
        return false;
    }
    *pointRef = hit->getOrigin().add(hit->getDirection().multiply(hit->getT()));
    delete hit;
    return true;
}

bool CameraControllerGoogleEarth::processMouseDraggedEvent(const MouseEvent& e)
{
    Vector3Dd pointA;
    Vector3Dd pointB;
    if ( !groundPoint(xOld, yOld, &pointA) ||
         !groundPoint(e.getX(), e.getY(), &pointB) ) {
        return false;
    }

    Vector3Dd d = pointB.subtract(pointA);
    Vector3Dd currentPosition = cameraRef->getPosition();
    cameraRef->setPosition(Vector3Dd(
        currentPosition.x() - d.x(),
        currentPosition.y() - d.y(),
        currentPosition.z()));

    xOld = e.getX();
    yOld = e.getY();
    return true;
}

/**
@return a tenth of the power of ten nearest to the height (which must be
positive)
*/
double CameraControllerGoogleEarth::heightStep(double height)
{
    return std::pow(10.0, std::floor(std::log10(height) + 0.5) - 1);
}

/**
Moves the camera, and its focused position, up by the given distance
(down for a negative one), and sets the near and far planes to 0.1 and 110
times the height before the change.
*/
void CameraControllerGoogleEarth::changeHeight(double change)
{
    Vector3Dd eyePosition = cameraRef->getPosition();
    Vector3Dd focusedPosition = cameraRef->getFocusedPosition();
    double height = eyePosition.z();

    cameraRef->setNearPlaneDistance(height * 0.1);
    cameraRef->setFarPlaneDistance(height * 110);
    setPose(cameraRef, eyePosition.withZ(height + change),
        focusedPosition.withZ(focusedPosition.z() + change),
        cameraRef->getRotation());
}

/**
Raises (for a positive direction) or lowers the camera by one height step.
@return false, changing nothing, if the camera is not over the ground, or
if it would leave the range of heights
*/
bool CameraControllerGoogleEarth::stepHeight(int direction)
{
    double height = cameraRef->getPosition().z();
    if ( !(height > 0) ) {
        return false;
    }
    jumpStep = heightStep(height);
    double newHeight = height + direction * jumpStep;
    if ( newHeight < MINIMUM_HEIGHT || newHeight >= MAXIMUM_HEIGHT ) {
        return false;
    }
    changeHeight(direction * jumpStep);
    return true;
}

bool CameraControllerGoogleEarth::processMouseWheelEvent(const MouseEvent& e)
{
    if ( e.getClicks() > 0 ) {
        return stepHeight(1);
    }
    if ( e.getClicks() < 0 ) {
        return stepHeight(-1);
    }
    return false;
}

Camera* CameraControllerGoogleEarth::getCamera()
{
    return cameraRef;
}

void CameraControllerGoogleEarth::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

/**
Turns the camera, in place, by the given changes of its Euler angles.
*/
void CameraControllerGoogleEarth::turn(double yawChange, double pitchChange, double rollChange)
{
    setPose(cameraRef, cameraRef->getPosition(), cameraRef->getFocusedPosition(),
        turned(cameraRef->getRotation(), yawChange, pitchChange, rollChange));
}

bool CameraControllerGoogleEarth::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(cameraRef->getFov());

    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_UP:
        turn(0, -angleStep, 0);
        return true;
      case KeyEvent::KEY_DOWN:
        turn(0, angleStep, 0);
        return true;
      case KeyEvent::KEY_LEFT:
        turn(angleStep, 0, 0);
        return true;
      case KeyEvent::KEY_RIGHT:
        turn(-angleStep, 0, 0);
        return true;
      case KeyEvent::KEY_S:
        turn(0, 0, -java::Math::toRadians(5));
        return true;
      case KeyEvent::KEY_s:
        turn(0, 0, java::Math::toRadians(5));
        return true;

      case KeyEvent::KEY_x:
        translate(cameraRef, -jumpStep, 0, 0);
        return true;
      case KeyEvent::KEY_X:
        translate(cameraRef, jumpStep, 0, 0);
        return true;
      case KeyEvent::KEY_y:
        translate(cameraRef, 0, -jumpStep, 0);
        return true;
      case KeyEvent::KEY_Y:
        translate(cameraRef, 0, jumpStep, 0);
        return true;
      case KeyEvent::KEY_z:
        return stepHeight(-1);
      case KeyEvent::KEY_Z:
        return stepHeight(1);

      case KeyEvent::KEY_N:
        cameraRef->setNearPlaneDistance(cameraRef->getNearPlaneDistance() + 0.5);
        return true;
      case KeyEvent::KEY_n:
        cameraRef->setNearPlaneDistance(cameraRef->getNearPlaneDistance() - 0.5);
        return true;
      case KeyEvent::KEY_F:
        cameraRef->setFarPlaneDistance(cameraRef->getFarPlaneDistance() + 0.5);
        return true;
      case KeyEvent::KEY_f:
        cameraRef->setFarPlaneDistance(cameraRef->getFarPlaneDistance() - 0.5);
        return true;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", cameraRef->toString().c_str());
        return false;

      default:
        return changeViewVolumeWithKey(cameraRef, keyEvent.getKeycode());
    }
}

bool CameraControllerGoogleEarth::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}

void CameraControllerGoogleEarth::setDeltaMovement(double)
{
}

void CameraControllerGoogleEarth::zoomOut(double jumpValue)
{
    if ( cameraRef->getPosition().z() + jumpValue < MAXIMUM_HEIGHT ) {
        changeHeight(jumpValue);
    }
}

void CameraControllerGoogleEarth::zoomIn(double jumpValue)
{
    if ( cameraRef->getPosition().z() - jumpValue >= MINIMUM_HEIGHT ) {
        changeHeight(-jumpValue);
    }
}
