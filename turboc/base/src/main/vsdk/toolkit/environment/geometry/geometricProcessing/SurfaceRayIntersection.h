#ifndef __SURFACE_RAY_INTERSECTION__
#define __SURFACE_RAY_INTERSECTION__

#include "vsdk/toolkit/common/VSDK.h"

class Geometry;
class Ray;
class RayHit;
class RayQueryWorkspace;

class SurfaceRayIntersection {
public:
    static BOOLEAN doIntersectionFirstHit(Geometry* geometry, const Ray& inRay, RayHit* outHit);
    /** The query with the scratch of the calling thread, or NULL */
    static BOOLEAN doIntersectionFirstHit(Geometry* geometry, const Ray& inRay, RayHit* outHit,
        RayQueryWorkspace* workspace);
    /** Whether the query of a geometry starts with a test of its box */
    static BOOLEAN testsBounds(const Geometry* geometry);
    /** The query with the answer of `testsBounds`, that the caller keeps */
    static BOOLEAN doIntersectionFirstHit(Geometry* geometry, BOOLEAN withBoundsTest, const Ray& inRay, RayHit* outHit,
        RayQueryWorkspace* workspace);
};

#endif
