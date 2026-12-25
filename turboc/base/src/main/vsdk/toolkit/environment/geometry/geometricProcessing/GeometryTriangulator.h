#ifndef __GEOMETRY_TRIANGULATOR__
#define __GEOMETRY_TRIANGULATOR__

#include "vsdk/toolkit/common/VSDK.h"

class Geometry;
class TriangleMeshGroup;

class GeometryTriangulator {
public:
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    static BOOLEAN exportToTriangleMeshGroup(Geometry* geometryRef, TriangleMeshGroup& outGroup);
};

#endif
