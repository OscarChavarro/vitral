#ifndef __DIRECTIONAL_LIGHT__
#define __DIRECTIONAL_LIGHT__

#include "vsdk/toolkit/environment/light/Light.h"

class DirectionalLight : public Light {
  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    DirectionalLight(const Vector3Dd &direction, const ColorRgb &emission);
    DirectionalLight(const DirectionalLight &other);

    /// BORROW: `directionOutRef`, `maxShadowDistanceOutRef`: valid during the call; never deleted
    /// here.
    void getDirectionAndDistance(const Vector3Dd &surfacePoint,
        Vector3Dd *directionOutRef, double *maxShadowDistanceOutRef) const;
    /// BORROW: `lightSourceRayRef`: valid during the call; never deleted here.
    double evaluateLightResponseFactor(const Ray *lightSourceRayRef) const;
    /// OWN (return): new object; the caller deletes it.
    Light *copy() const;
};

#endif
