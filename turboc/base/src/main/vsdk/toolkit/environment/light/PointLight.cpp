#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/light/PointLight.h"

PointLight::PointLight(const Vector3Dd &position, const ColorRgb &emission) :
    Light(position, emission)
{
}

PointLight::PointLight(const PointLight &other) :
    Light(other)
{
}

void
PointLight::getDirectionAndDistance(const Vector3Dd &surfacePoint,
    Vector3Dd *directionOutRef, double *maxShadowDistanceOutRef) const
{
    Vector3Dd toLight = getPosition().subtract(surfacePoint);
    double distance = toLight.length();
    if ( distance <= VSDK::EPSILON ) {
        *directionOutRef = Vector3Dd(0, 0, 0);
        *maxShadowDistanceOutRef = 0.0;
        return;
    }
    *directionOutRef = Vector3Dd(toLight.x() / distance, toLight.y() / distance, toLight.z() / distance);
    *maxShadowDistanceOutRef = distance - VSDK::EPSILON;
}

double
PointLight::evaluateLightResponseFactor(const Ray *lightSourceRayRef) const
{
    (void)lightSourceRayRef;
    return 1.0;
}

Light *
PointLight::copy() const
{
    return new PointLight(*this);
}

const Class PointLight::CLASS = { "PointLight", &Light::CLASS };

const Class *
PointLight::getClass() const
{
    return &CLASS;
}
