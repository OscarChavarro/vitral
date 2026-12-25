#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
Ray* Curve::doIntersectionFirstHit(const Ray&) const
{
    return NULL;
}

BOOLEAN Curve::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    /// BORROW: result of `Curve::doIntersectionFirstHit`; valid in this function; never deleted
    /// here.
    Ray* hitRef = doIntersectionFirstHit(inRay);
    if ( hitRef == NULL ) {
        return FALSE;
    }

    if ( outHitRef != NULL ) {
        outHitRef->setRay(*hitRef);
        doExtraInformation(*hitRef, hitRef->getT(), outHitRef);
    }
    return TRUE;
}

void Curve::doExtraInformation(const Ray&, double, RayHit*) const
{
}

const Class Curve::CLASS = { "Curve", &Geometry::CLASS };

const Class *
Curve::getClass() const
{
    return &CLASS;
}
