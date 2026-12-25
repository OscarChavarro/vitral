#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"

AmbientLight::AmbientLight(const ColorRgb &emission) :
    Light(Vector3Dd(0, 0, 0), emission)
{
}

AmbientLight::AmbientLight(const AmbientLight &other) :
    Light(other)
{
}

BOOLEAN
AmbientLight::isAmbient() const
{
    return TRUE;
}

void
AmbientLight::getDirectionAndDistance(const Vector3Dd &surfacePoint,
    Vector3Dd *directionOutRef, double *maxShadowDistanceOutRef) const
{
    (void)surfacePoint;
    // Never sampled: shaders resolve the ambient contribution from
    // getEmission() directly and skip the shadow ray entirely.
    *directionOutRef = Vector3Dd(0, 0, 0);
    *maxShadowDistanceOutRef = 0.0;
}

double
AmbientLight::evaluateLightResponseFactor(const Ray *lightSourceRayRef) const
{
    (void)lightSourceRayRef;
    return 0.0;
}

Light *
AmbientLight::copy() const
{
    return new AmbientLight(*this);
}

const Class AmbientLight::CLASS = { "AmbientLight", &Light::CLASS };

const Class *
AmbientLight::getClass() const
{
    return &CLASS;
}
