#ifndef __POINT_LIGHT__
#define __POINT_LIGHT__

#include "vsdk/toolkit/environment/light/Light.h"

class PointLight : public Light {
  public:
    PointLight(const Vector3Dd &position, const ColorRgb &emission);
    PointLight(const PointLight &other);

    /// BORROW: `directionOutRef`, `maxShadowDistanceOutRef`: valid during the call; never deleted
    /// here.
    void getDirectionAndDistance(const Vector3Dd &surfacePoint,
        Vector3Dd *directionOutRef, double *maxShadowDistanceOutRef) const override;
    /// BORROW: `lightSourceRayRef`: valid during the call; never deleted here.
    double evaluateLightResponseFactor(const Ray *lightSourceRayRef) const override;
    /// OWN (return): new object; the caller deletes it.
    Light *copy() const override;
};

#endif
