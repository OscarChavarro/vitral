#ifndef __VOLUME__
#define __VOLUME__

#include "vsdk/toolkit/environment/geometry/Geometry.h"
class PolyhedralBoundedSolid;

class Volume : public Geometry {
public:
    virtual ~Volume() {}
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();
};

#endif
