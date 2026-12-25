//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef __PLANAR_HALF_SPACE__
#define __PLANAR_HALF_SPACE__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

// The closed solid n dot p + d <= 0. The plane owns its mathematical
// coefficients; placement and complement are independent scene operations.
class PlanarHalfSpace : public Solid {
private:
    InfinitePlane plane;

    /**
    The state is the equation ax + by + cz + d = 0 of the boundary plane, with
    its raw (not normalized) coefficients. Any real value is valid for each
    one, but (a, b, c) must not be all zero.
    */
    void addControlSpecifications();
public:
    /// Default half side of the square of the plane kept by the export
    static const double DEFAULT_EXPORT_HALF_SIZE;
    /// Default thickness of the slab kept by the export
    static const double DEFAULT_EXPORT_DEPTH;

    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    PlanarHalfSpace(double a, double b, double c, double d);
    explicit PlanarHalfSpace(const InfinitePlane& boundary);

    double getA() const { return plane.getA(); }
    double getB() const { return plane.getB(); }
    double getC() const { return plane.getC(); }
    double getD() const { return plane.getD(); }
    void setA(double a) { plane.setA(a); }
    void setB(double b) { plane.setB(b); }
    void setC(double c) { plane.setC(c); }
    void setD(double d) { plane.setD(d); }
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const;
    const InfinitePlane& getBoundaryPlane() const { return plane; }
    InfinitePlane& getBoundaryPlane() { return plane; }
    virtual void getBounds(GeometryBounds& result) const;
    virtual GeometryContainment::Value classifyPoint(const Vector3Dd& point, double tolerance) const;
    virtual GeometryContainment::Value classifyPointCertified(const Vector3Dd& point, double tolerance) const;
    virtual GeometryContainment::Value classifyBoxCertified(const Vector3Dd& center, const Vector3Dd& halfWidths) const;
    virtual int doContainmentTest(const Vector3Dd& point, double tolerance);
    virtual RayCrossingSupport::Value emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
        RayCrossingSink& sink) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray, const RayBoundary& boundary, RayHit* hitRef) const;
    /// BORROW: `hitRef`, `boundaryRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus::Value queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* hitRef, RayBoundary* boundaryRef = NULL) const;
    virtual RaySolidQueryStatus::Value classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& ray, RayHit* hitRef) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& ray, double t, RayHit* hitRef) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    /**
    Bounded part of the half space with the default size (see
    `exportToPolyhedralBoundedSolid(double, double)`).
    */
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();

    /**
    The half space is unbounded, so its boundary representation is a bounded
    part of it: the slab under a square of its plane, centered at the point
    of the plane nearest to the origin. It is the boundary representation of
    a `Box` (built with Euler operators, [MANT1988].12.4) placed in the frame
    of the plane: its top face on the plane, its outward normal along the
    normal of the plane.
    @param halfSize half the side of the square of the plane
    @param depth thickness of the slab, below the plane
    @return a new polyhedral solid, owned by the caller, or null if the plane
    is not valid
    */
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(double halfSize,
        double depth);
};
#endif
