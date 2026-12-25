#ifndef __POLYGONAL_SURFACE__
#define __POLYGONAL_SURFACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
A surface given by parameters of its own (an elevation grid, an extrusion)
whose shape is a fixed mesh of planar polygons, generated once from them.
Ray queries and bounds are those of that mesh, reported as hits of this
surface; the surface index of a hit is the index of the polygon.

Subclasses generate the mesh and may refine the detail of a hit (i.e. a
normal per quadrilateral of the source).
*/
class PolygonalSurface : public Surface {
private:
    PolygonMesh mesh;

protected:
    explicit PolygonalSurface(const PolygonMesh& mesh);

    const PolygonMesh& getMesh() const;

    /**
    Changes the detail of a hit on polygon `face` after the mesh filled it.
    The default changes nothing.
    */
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    virtual void refineDetail(int face, BOOLEAN normalReversed, RayHit* hitRef) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~PolygonalSurface() {}

    int getPolygonCount() const;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const;
    RayCrossingSupport::Value emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;
    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus::Value queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* resultRef,
        RayBoundary* boundaryRef = NULL) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hitRef) const;
    void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const;

    /**
    @return the boundary representation of the mesh (see
    `PolygonMesh::exportToPolyhedralBoundedSolid`), owned by the caller, or
    nullptr
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
