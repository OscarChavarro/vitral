#include "java/lang/RuntimeException.h"

#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"

const double InfinitePlaneGizmo::DEFAULT_DISABLE_TIME = 2.0;
const ColorRgb InfinitePlaneGizmo::DEFAULT_FRAME_COLOR = ColorRgb(1, 1, 1);
const double InfinitePlaneGizmo::VIEWPORT_AREA_FRACTION = 0.125;
const double InfinitePlaneGizmo::MIN_PROJECTED_COSINE = 0.10;

InfinitePlaneGizmo::PlaneSnapshot::PlaneSnapshot()
    : plane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0)),
      point(0, 0, 0),
      normal(0, 0, 1)
{
}

InfinitePlaneGizmo::PlaneSnapshot::PlaneSnapshot(
    const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal)
    : plane(plane),
      point(point),
      normal(normal.normalized())
{
    if ( normal.length() < VSDK::EPSILON ) {
        throw java::RuntimeException("normal cannot be null or zero");
    }
}

InfinitePlaneGizmo::InfinitePlaneGizmo()
    : pendingSnapshot(0),
      currentSnapshot(0),
      currentPlane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0)),
      currentPoint(0, 0, 0),
      currentNormal(0, 0, 1),
      lastDataTime(std::time(0)),
      previousDataTime(std::time(0)),
      visible(true),
      disableAfterElapsedSeconds(DEFAULT_DISABLE_TIME),
      frameColor(DEFAULT_FRAME_COLOR)
{
    pthread_mutex_init(&pendingMutex, 0);
}

InfinitePlaneGizmo::~InfinitePlaneGizmo()
{
    pthread_mutex_lock(&pendingMutex);
    delete pendingSnapshot;
    pendingSnapshot = 0;
    pthread_mutex_unlock(&pendingMutex);
    pthread_mutex_destroy(&pendingMutex);
    delete currentSnapshot;
}

void InfinitePlaneGizmo::setPlane(const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal)
{
    if ( normal.length() < VSDK::EPSILON ) {
        return;
    }

    /// OWN: handed to `pendingSnapshot`.
    PlaneSnapshot* snap = new PlaneSnapshot(plane, point, normal);
    pthread_mutex_lock(&pendingMutex);
    delete pendingSnapshot;
    pendingSnapshot = snap;
    pthread_mutex_unlock(&pendingMutex);
    visible = true;
    recordDataArrival();
}

void InfinitePlaneGizmo::setPlane(const Vector3Dd& point, const Vector3Dd& normal)
{
    if ( normal.length() < VSDK::EPSILON ) {
        return;
    }
    setPlane(InfinitePlane(normal, point), point, normal);
}

InfinitePlaneGizmo::PlaneSnapshot* InfinitePlaneGizmo::acquireSnapshot()
{
    pthread_mutex_lock(&pendingMutex);
    /// OWN: taken from `pendingSnapshot`; handed to `currentSnapshot`.
    PlaneSnapshot* snap = pendingSnapshot;
    pendingSnapshot = 0;
    pthread_mutex_unlock(&pendingMutex);

    if ( snap == 0 ) {
        return 0;
    }

    currentPlane = InfinitePlane(snap->getPlane());
    currentPoint = snap->getPoint();
    currentNormal = snap->getNormal().normalized();
    delete currentSnapshot;
    currentSnapshot = snap;
    return currentSnapshot;
}

void InfinitePlaneGizmo::update()
{
    if ( inactivityThresholdExceeded() ) {
        visible = false;
    }
    previousDataTime = lastDataTime;
}

InfinitePlane InfinitePlaneGizmo::getPlane() const
{
    return currentPlane;
}

Vector3Dd InfinitePlaneGizmo::getPoint() const
{
    return currentPoint;
}

Vector3Dd InfinitePlaneGizmo::getNormal() const
{
    return currentNormal;
}

bool InfinitePlaneGizmo::isVisible() const
{
    return visible;
}

void InfinitePlaneGizmo::setVisible(bool visible)
{
    this->visible = visible;
}

double InfinitePlaneGizmo::getDisableAfterElapsedSeconds() const
{
    return disableAfterElapsedSeconds;
}

void InfinitePlaneGizmo::setDisableAfterElapsedSeconds(double disableAfterElapsedSeconds)
{
    this->disableAfterElapsedSeconds = disableAfterElapsedSeconds;
}

std::time_t InfinitePlaneGizmo::getLastDataTime() const
{
    return lastDataTime;
}

std::time_t InfinitePlaneGizmo::getPreviousDataTime() const
{
    return previousDataTime;
}

ColorRgb InfinitePlaneGizmo::getFrameColor() const
{
    return frameColor;
}

bool InfinitePlaneGizmo::buildFrameCorners(Camera* cameraRef,
                                           Vector3Dd outCornersRef[4]) const
{
    if ( cameraRef == nullptr || currentNormal.length() < VSDK::EPSILON ) {
        return false;
    }

    cameraRef->updateVectors();

    Vector3Dd n = currentNormal.normalized();
    Vector3Dd u = buildTangent(n, cameraRef);
    Vector3Dd v = n.crossProduct(u).normalized();
    double halfSide = calculateHalfSide(cameraRef, currentPoint, n);

    outCornersRef[0] = currentPoint.add(u.multiply(-halfSide))
        .add(v.multiply(-halfSide));
    outCornersRef[1] = currentPoint.add(u.multiply( halfSide))
        .add(v.multiply(-halfSide));
    outCornersRef[2] = currentPoint.add(u.multiply( halfSide))
        .add(v.multiply( halfSide));
    outCornersRef[3] = currentPoint.add(u.multiply(-halfSide))
        .add(v.multiply( halfSide));
    return true;
}

/**
@param normal normal of the plane, normalized
@param cameraRef camera that views the gizmo
@return a unit vector contained in the plane, as aligned with the screen as
the orientation of the plane allows
*/
Vector3Dd InfinitePlaneGizmo::buildTangent(const Vector3Dd& normal,
                                           const Camera* cameraRef)
{
    Vector3Dd tangent = normal.crossProduct(cameraRef->getFront());

    if ( tangent.length() < VSDK::EPSILON ) {
        tangent = normal.crossProduct(cameraRef->getUp());
    }
    if ( tangent.length() < VSDK::EPSILON ) {
        tangent = normal.crossProduct(cameraRef->getLeft());
    }
    if ( tangent.length() < VSDK::EPSILON ) {
        tangent = Vector3Dd(1, 0, 0);
    }
    return tangent.normalized();
}

double InfinitePlaneGizmo::calculateHalfSide(const Camera* cameraRef,
    const Vector3Dd& center, const Vector3Dd& normal)
{
    double aspect = std::fmax(1.0e-6,
        cameraRef->getViewportXSize() / cameraRef->getViewportYSize());
    double visibleHeight;
    double visibleWidth;

    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        visibleHeight = 2.0 / std::fmax(cameraRef->getOrthogonalZoom(), 1.0e-6);
    }
    else {
        double depth = center.subtract(cameraRef->getPosition())
            .dotProduct(cameraRef->getFront());

        depth = std::fmax(cameraRef->getNearPlaneDistance(), std::fabs(depth));
        visibleHeight = 2.0 * depth *
            std::tan(java::Math::toRadians(cameraRef->getFov()) / 2.0);
    }
    visibleWidth = visibleHeight * aspect;

    double projectedCosine = std::fabs(normal.dotProduct(
        cameraRef->getFront().normalized()));

    projectedCosine = std::fmax(MIN_PROJECTED_COSINE, projectedCosine);

    double side = std::sqrt(visibleWidth * visibleHeight *
        VIEWPORT_AREA_FRACTION / projectedCosine);

    return side * 0.5;
}

void InfinitePlaneGizmo::setFrameColor(const ColorRgb& frameColor)
{
    this->frameColor = frameColor;
}

void InfinitePlaneGizmo::recordDataArrival()
{
    previousDataTime = lastDataTime;
    lastDataTime = std::time(0);
}

bool InfinitePlaneGizmo::inactivityThresholdExceeded() const
{
    double elapsed = std::difftime(std::time(0), lastDataTime);
    return disableAfterElapsedSeconds > 0.0 && elapsed > disableAfterElapsedSeconds;
}
