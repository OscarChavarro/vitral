#include "java/lang/IllegalArgumentException.h"
#include <math.h>

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

DepthBufferEncoder::DepthBufferEncoder(DepthBufferMode mode, const CameraSnapshot* cameraRef)
{
    init(mode, cameraRef, 0.0, 1.0);
}

DepthBufferEncoder::DepthBufferEncoder(DepthBufferMode mode, const CameraSnapshot* cameraRef,
                                       double depthRangeNear, double depthRangeFar)
{
    init(mode, cameraRef, depthRangeNear, depthRangeFar);
}

void DepthBufferEncoder::init(DepthBufferMode modeIn, const CameraSnapshot* cameraRef,
                              double depthRangeNearIn, double depthRangeFarIn)
{
    if ( cameraRef == 0 ) {
        Logger::reportMessage("DepthBufferEncoder", Logger::ERROR, "DepthBufferEncoder",
            "camera can not be null");
        throw IllegalArgumentException("camera can not be null");
    }
    if ( modeIn == DepthBufferMode::OPENGL_DEPTH &&
         !(cameraRef->getNearPlaneDistance() < cameraRef->getFarPlaneDistance()) ) {
        Logger::reportMessage("DepthBufferEncoder", Logger::ERROR, "DepthBufferEncoder",
            "OPENGL_DEPTH needs a camera with near plane distance < far plane distance");
        throw IllegalArgumentException(
            "OPENGL_DEPTH needs a camera with near plane distance < far plane distance");
    }
    mode = modeIn;
    projectionMode = cameraRef->getProjectionMode();
    nearPlaneDistance = cameraRef->getNearPlaneDistance();
    farPlaneDistance = cameraRef->getFarPlaneDistance();
    depthRangeNear = depthRangeNearIn;
    depthRangeFar = depthRangeFarIn;
    eyePosition = cameraRef->getEyePosition();
    front = cameraRef->getFront();
}

DepthBufferMode DepthBufferEncoder::getMode() const
{
    return mode;
}

float DepthBufferEncoder::encode(const Vector3Dd& origin, const Vector3Dd& unitDirection,
                                 double distance) const
{
    if ( mode != DepthBufferMode::OPENGL_DEPTH ) {
        return (float)distance;
    }
    if ( Cpp98Support::isInfinite(distance) || Cpp98Support::isNaN(distance) ) {
        return (float)depthRangeFar;
    }
    double eyeDepth =
        (origin.x() - eyePosition.x()) * front.x() +
        (origin.y() - eyePosition.y()) * front.y() +
        (origin.z() - eyePosition.z()) * front.z() +
        distance * unitDirection.dotProduct(front);
    return (float)eyeDepthToWindowDepth(eyeDepth);
}

double DepthBufferEncoder::eyeDepthToWindowDepth(double eyeDepth) const
{
    double n = nearPlaneDistance;
    double f = farPlaneDistance;
    double ndcZ;

    if ( projectionMode == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        // Row 3 of glOrtho applied to eye space z = -eyeDepth, w = 1
        ndcZ = (2.0 * eyeDepth - (f + n)) / (f - n);
    }
    else {
        // Row 3 of glFrustum over w = eyeDepth
        if ( eyeDepth <= 0.0 ) {
            return depthRangeNear;
        }
        ndcZ = ((f + n) / (f - n)) - (2.0 * f * n) / ((f - n) * eyeDepth);
    }
    if ( ndcZ < -1.0 ) {
        ndcZ = -1.0;
    }
    if ( ndcZ > 1.0 ) {
        ndcZ = 1.0;
    }
    return depthRangeNear + (depthRangeFar - depthRangeNear) * (ndcZ + 1.0) / 2.0;
}
