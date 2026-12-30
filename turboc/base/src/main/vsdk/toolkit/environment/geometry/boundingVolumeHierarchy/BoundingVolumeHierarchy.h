#ifndef __BOUNDING_VOLUME_HIERARCHY__
#define __BOUNDING_VOLUME_HIERARCHY__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/PreRayHitElement.h"

class AxisAlignedBoundingBox;

/**
Bounding volume of a geometry or of a group of geometries. All queries are
conservative: false positives are allowed, false negatives are not.
*/
class BoundingVolumeHierarchy : public PreRayHitElement {
  public:
    virtual ~BoundingVolumeHierarchy();

    virtual BOOLEAN containsPoint(const Vector3Dd &point, double tolerance) const = 0;
    virtual BOOLEAN isUnbounded() const = 0;

    /** Conservative axis aligned extent of the whole volume. */
    virtual AxisAlignedBoundingBox axisAlignedExtent() const = 0;

    /** Caller owns the returned copy. */
    /// OWN (return): new object; the caller deletes it.
    virtual BoundingVolumeHierarchy *copy() const = 0;
};

#endif
