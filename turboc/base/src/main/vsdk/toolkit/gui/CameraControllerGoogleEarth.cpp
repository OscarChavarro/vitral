#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/gui/CameraControllerGoogleEarth.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

const double CameraControllerGoogleEarth::MINIMUM_HEIGHT = 12;
const double CameraControllerGoogleEarth::MAXIMUM_HEIGHT = 1.0e24;

CameraControllerGoogleEarth::CameraControllerGoogleEarth(Camera* camera)
    : camera(camera), jumpStep(0.00000000000000001), xOld(0), yOld(0)
{
}

double CameraControllerGoogleEarth::getJumpStep() const
{
    return jumpStep;
}

BOOLEAN CameraControllerGoogleEarth::processMousePressedEvent(const MouseEvent& e)
{
    xOld = e.getX();
    yOld = e.getY();
    camera->updateVectors();
    return FALSE;
}

BOOLEAN CameraControllerGoogleEarth::processMouseReleasedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerGoogleEarth::processMouseClickedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN CameraControllerGoogleEarth::processMouseMovedEvent(const MouseEvent&)
{
    return FALSE;
}

/**
Finds the point where the ray of the pixel hits the ground plane.
Turbo C++ port note: Java returns the point, or null if the ray does not hit;
here the point goes to `point` and the result tells if it hits.
*/
BOOLEAN CameraControllerGoogleEarth::groundPoint(int x, int y, Vector3Dd* point) const
{
    InfinitePlane ground(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0));
    Ray* hit = ground.doIntersectionFirstHit(CameraRaySampler(*camera).generateRay(x, y));
    if ( hit == NULL ) {
        return FALSE;
    }
    *point = hit->getOrigin().add(hit->getDirection().multiply(hit->getT()));
    delete hit;
    return TRUE;
}

BOOLEAN CameraControllerGoogleEarth::processMouseDraggedEvent(const MouseEvent& e)
{
    Vector3Dd pointA;
    Vector3Dd pointB;
    if ( !groundPoint(xOld, yOld, &pointA) ||
         !groundPoint(e.getX(), e.getY(), &pointB) ) {
        return FALSE;
    }

    Vector3Dd d = pointB.subtract(pointA);
    Vector3Dd currentPosition = camera->getPosition();
    camera->setPosition(Vector3Dd(
        currentPosition.x() - d.x(),
        currentPosition.y() - d.y(),
        currentPosition.z()));

    xOld = e.getX();
    yOld = e.getY();
    return TRUE;
}

/**
@return a tenth of the power of ten nearest to the height (which must be
positive)
*/
double CameraControllerGoogleEarth::heightStep(double height)
{
    return pow(10.0, floor(log10(height) + 0.5) - 1);
}

/**
Moves the camera, and its focused position, up by the given distance
(down for a negative one), and sets the near and far planes to 0.1 and 110
times the height before the change.
*/
void CameraControllerGoogleEarth::changeHeight(double change)
{
    Vector3Dd eyePosition = camera->getPosition();
    Vector3Dd focusedPosition = camera->getFocusedPosition();
    double height = eyePosition.z();

    camera->setNearPlaneDistance(height * 0.1);
    camera->setFarPlaneDistance(height * 110);
    setPose(camera, eyePosition.withZ(height + change),
        focusedPosition.withZ(focusedPosition.z() + change),
        camera->getRotation());
}

/**
Raises (for a positive direction) or lowers the camera by one height step.
@return FALSE, changing nothing, if the camera is not over the ground, or
if it would leave the range of heights
*/
BOOLEAN CameraControllerGoogleEarth::stepHeight(int direction)
{
    double height = camera->getPosition().z();
    if ( !(height > 0) ) {
        return FALSE;
    }
    jumpStep = heightStep(height);
    double newHeight = height + direction * jumpStep;
    if ( newHeight < MINIMUM_HEIGHT || newHeight >= MAXIMUM_HEIGHT ) {
        return FALSE;
    }
    changeHeight(direction * jumpStep);
    return TRUE;
}

BOOLEAN CameraControllerGoogleEarth::processMouseWheelEvent(const MouseEvent& e)
{
    if ( e.getClicks() > 0 ) {
        return stepHeight(1);
    }
    if ( e.getClicks() < 0 ) {
        return stepHeight(-1);
    }
    return FALSE;
}

Camera* CameraControllerGoogleEarth::getCamera()
{
    return camera;
}

void CameraControllerGoogleEarth::setCamera(Camera* camera)
{
    this->camera = camera;
}

/**
Turns the camera, in place, by the given changes of its Euler angles.
*/
void CameraControllerGoogleEarth::turn(double yawChange, double pitchChange, double rollChange)
{
    setPose(camera, camera->getPosition(), camera->getFocusedPosition(),
        turned(camera->getRotation(), yawChange, pitchChange, rollChange));
}

BOOLEAN CameraControllerGoogleEarth::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(camera->getFov());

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
        translate(camera, -jumpStep, 0, 0);
        return TRUE;
      case KeyEvent::KEY_X:
        translate(camera, jumpStep, 0, 0);
        return TRUE;
      case KeyEvent::KEY_y:
        translate(camera, 0, -jumpStep, 0);
        return TRUE;
      case KeyEvent::KEY_Y:
        translate(camera, 0, jumpStep, 0);
        return TRUE;
      case KeyEvent::KEY_z:
        return stepHeight(-1);
      case KeyEvent::KEY_Z:
        return stepHeight(1);

      case KeyEvent::KEY_N:
        camera->setNearPlaneDistance(camera->getNearPlaneDistance() + 0.5);
        return TRUE;
      case KeyEvent::KEY_n:
        camera->setNearPlaneDistance(camera->getNearPlaneDistance() - 0.5);
        return TRUE;
      case KeyEvent::KEY_F:
        camera->setFarPlaneDistance(camera->getFarPlaneDistance() + 0.5);
        return TRUE;
      case KeyEvent::KEY_f:
        camera->setFarPlaneDistance(camera->getFarPlaneDistance() - 0.5);
        return TRUE;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", camera->toString().c_str());
        return FALSE;

      default:
        return changeViewVolumeWithKey(camera, keyEvent.getKeycode());
    }
}

BOOLEAN CameraControllerGoogleEarth::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

void CameraControllerGoogleEarth::setDeltaMovement(double)
{
}

void CameraControllerGoogleEarth::zoomOut(double jumpValue)
{
    if ( camera->getPosition().z() + jumpValue < MAXIMUM_HEIGHT ) {
        changeHeight(jumpValue);
    }
}

void CameraControllerGoogleEarth::zoomIn(double jumpValue)
{
    if ( camera->getPosition().z() - jumpValue >= MINIMUM_HEIGHT ) {
        changeHeight(-jumpValue);
    }
}

const Class CameraControllerGoogleEarth::CLASS = { "CameraControllerGoogleEarth", &CameraController::CLASS };

const Class *
CameraControllerGoogleEarth::getClass() const
{
    return &CLASS;
}
