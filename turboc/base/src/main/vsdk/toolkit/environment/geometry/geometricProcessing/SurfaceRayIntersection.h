#ifndef __SURFACE_RAY_INTERSECTION__
#define __SURFACE_RAY_INTERSECTION__

#include "vsdk/toolkit/common/VSDK.h"

class Geometry;
class Ray;
class RayHit;
class RayQueryWorkspace;

class SurfaceRayIntersection {
public:
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call; never deleted here.
    static BOOLEAN doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef);
    /** The query with the scratch of the calling thread, or NULL */
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    static BOOLEAN doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef);
    /** Whether the query of a geometry starts with a test of its box */
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    static BOOLEAN testsBounds(const Geometry* geometryRef);
    /** The query with the answer of `testsBounds`, that the caller keeps */
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    static BOOLEAN doIntersectionFirstHit(Geometry* geometryRef, BOOLEAN withBoundsTest, const Ray& inRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef);
};

#endif
