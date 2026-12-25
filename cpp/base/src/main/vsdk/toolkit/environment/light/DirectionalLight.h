#ifndef __DIRECTIONAL_LIGHT__
#define __DIRECTIONAL_LIGHT__

#include "vsdk/toolkit/environment/light/Light.h"

class DirectionalLight : public Light {
  public:
    DirectionalLight(const Vector3Dd &direction, const ColorRgb &emission);
    DirectionalLight(const DirectionalLight &other);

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
