#ifndef __PLANAR_HALF_SPACE__
#define __PLANAR_HALF_SPACE__

#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
class PolyhedralBoundedSolid;

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

// The closed solid n dot p + d <= 0. The plane owns its mathematical
// coefficients; placement and complement are independent scene operations.
class PlanarHalfSpace : public Solid, public IntervalField {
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
    static constexpr double DEFAULT_EXPORT_HALF_SIZE = 2.0;
    /// Default thickness of the slab kept by the export
    static constexpr double DEFAULT_EXPORT_DEPTH = 0.5;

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
    Geometry* copyGeometry() const override;
    SignedDistanceQuality getSignedDistanceQuality() const override;
    double signedDistance(const Vector3Dd& point) const override;
    bool isSignedDistanceConvex() const override { return true; }

    // Bounds of the field, see `LipschitzField` and `IntervalField`
    /// BORROW (return): this geometry; never deleted by the caller.
    const LipschitzField* getLipschitzField() const override { return this; }
    double fieldAt(const Vector3Dd& point) const override;
    Vector3Dd fieldGradientAt(const Vector3Dd& point) const override;
    double lipschitzConstant(const Vector3Dd& center, double radius) const override;
    double gradientLipschitzConstant(const Vector3Dd& center, double radius) const override;
    /// BORROW (return): this geometry; never deleted by the caller.
    const IntervalField* getIntervalField() const override { return this; }
    FloatingInterval encloseField(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z) const override;
    bool encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y, const FloatingInterval& z,
        FloatingInterval& gx, FloatingInterval& gy, FloatingInterval& gz) const override;
    const InfinitePlane& getBoundaryPlane() const { return plane; }
    InfinitePlane& getBoundaryPlane() { return plane; }
    void getBounds(GeometryBounds& result) const override;
    GeometryContainment classifyPoint(const Vector3Dd& point, double tolerance) const override;
    GeometryContainment classifyPointCertified(const Vector3Dd& point, double tolerance) const override;
    GeometryContainment classifyBoxCertified(const Vector3Dd& center, const Vector3Dd& halfWidths) const override;
    int doContainmentTest(const Vector3Dd& point, double tolerance) override;
    RayCrossingSupport emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
        RayCrossingSink& sink) const override;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    RayFirstHitStatus querySurfaceDetail(const Ray& ray, const RayBoundary& boundary, RayHit* hitRef) const override;
    /// BORROW: `hitRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* hitRef, RayBoundary* boundaryRef = nullptr) const override;
    RaySolidQueryStatus classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const override;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& ray, RayHit* hitRef) const override;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& ray, double t, RayHit* hitRef) const override;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const override;

    //= Boundary representation =============================================

    /**
    Bounded part of the half space with the default size (see
    `exportToPolyhedralBoundedSolid(double, double)`).
    */
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;

    /**
    The half space is unbounded, so its boundary representation is a bounded
    part of it: the slab under a square of its plane, centered at the point
    of the plane nearest to the origin. It is the boundary representation of
    a `Box` (built with Euler operators, [MANT1988].12.4) placed in the frame
    of the plane: its top face on the plane, its outward normal along the
    normal of the plane.
    @param halfSize half the side of the square of the plane
    @param depth thickness of the slab, below the plane
    @return a new polyhedral solid, or null if the plane is not valid
    */
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(double halfSize,
        double depth);
};
#endif
