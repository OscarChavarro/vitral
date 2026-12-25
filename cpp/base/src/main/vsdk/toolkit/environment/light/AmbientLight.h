#ifndef __AMBIENT_LIGHT__
#define __AMBIENT_LIGHT__

#include "vsdk/toolkit/environment/light/Light.h"

class AmbientLight : public Light {
  public:
    explicit AmbientLight(const ColorRgb &emission);
    AmbientLight(const AmbientLight &other);

    bool isAmbient() const override;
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
