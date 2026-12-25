#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
Ray* Curve::doIntersectionFirstHit(const Ray&) const
{
    return nullptr;
}

bool Curve::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    /// BORROW: result of `Curve::doIntersectionFirstHit`; valid in this function; never deleted
    /// here.
    Ray* hitRef = doIntersectionFirstHit(inRay);
    if ( hitRef == nullptr ) {
        return false;
    }

    if ( outHitRef != nullptr ) {
        outHitRef->setRay(*hitRef);
        doExtraInformation(*hitRef, hitRef->getT(), outHitRef);
    }
    return true;
}

void Curve::doExtraInformation(const Ray&, double, RayHit*) const
{
}
