#ifndef __LIGHT__
#define __LIGHT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Entity.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

class Light : public Entity {
  private:
    Vector3Dd position;
    ColorRgb emission;
    int id;
    String name;

  protected:
    Light(const Vector3Dd &position, const ColorRgb &emission);
    Light(const Light &other);

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~Light() {}

    const String &getName() const;
    void setName(const String &name);
    int getId() const;
    void setId(int id);

    const Vector3Dd &getPosition() const;
    void setPosition(const Vector3Dd &position);
    const ColorRgb &getEmission() const;
    void setEmission(const ColorRgb &emission);

    virtual BOOLEAN isAmbient() const;

    /// BORROW: `directionOutRef`, `maxShadowDistanceOutRef`: valid during the call; never deleted
    /// here.
    virtual void getDirectionAndDistance(const Vector3Dd &surfacePoint,
        Vector3Dd *directionOutRef, double *maxShadowDistanceOutRef) const = 0;

    /// BORROW: `lightSourceRayRef`: valid during the call; never deleted here.
    virtual double evaluateLightResponseFactor(const Ray *lightSourceRayRef) const = 0;

    /// OWN (return): new object; the caller deletes it.
    virtual Light *copy() const = 0;
};

#endif
