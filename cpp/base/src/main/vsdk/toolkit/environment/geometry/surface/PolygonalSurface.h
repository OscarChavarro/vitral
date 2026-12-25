#ifndef __POLYGONAL_SURFACE__
#define __POLYGONAL_SURFACE__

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
    virtual void refineDetail(int face, bool normalReversed, RayHit* hitRef) const;

public:
    virtual ~PolygonalSurface() {}

    int getPolygonCount() const;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const override;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const override;
    RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;
    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* resultRef,
        RayBoundary* boundaryRef = nullptr) const override;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    RayFirstHitStatus querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hitRef) const override;
    void getBounds(GeometryBounds& result) const override;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const override;

    /**
    @return the boundary representation of the mesh (see
    `PolygonMesh::exportToPolyhedralBoundedSolid`), owned by the caller, or
    nullptr
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
