#ifndef __CONSTRUCTIVE_POLYGON_GEOMETRY_PROCESSOR__
#define __CONSTRUCTIVE_POLYGON_GEOMETRY_PROCESSOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
class ConstructivePolygonGeometryProcessor {
public:
    ConstructivePolygonGeometryProcessor();
    ~ConstructivePolygonGeometryProcessor();

    /**
    Adds to `out`, a new polygon of the caller, the contours of the union of
    `polygons`; it stays empty when there is no area.
    */
    void execute(java::ArrayList<Polygon2D*>* polygons, Polygon2D& out) const;
};

#endif
