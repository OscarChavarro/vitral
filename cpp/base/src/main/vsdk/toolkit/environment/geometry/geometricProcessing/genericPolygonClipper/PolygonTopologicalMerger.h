#ifndef __POLYGON_TOPOLOGICAL_MERGER__
#define __POLYGON_TOPOLOGICAL_MERGER__

#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
class PolygonTopologicalMerger {
public:
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    void mergeInPlace(Polygon2D* polygonRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    void mergeInPlace(Polygon2D* polygonRef, double epsilon);
};

#endif
