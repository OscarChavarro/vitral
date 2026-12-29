#ifndef __SPHERE__
#define __SPHERE__

#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include <cmath>
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class Ray;
class RayHit;
class PolyhedralBoundedSolid;

class Sphere : public Solid, public IntervalField {
private:
    double radius;
    double radiusSquared;

    static const int DEFAULT_PARALLELS = 8;
    static const int DEFAULT_MERIDIANS = 16;
    static const int MIN_PARALLELS = 2;
    static const int MIN_MERIDIANS = 3;

    static Vector3Dd spherePosition(double theta, double t, double r);
    bool validateSurfaceQuery(const Ray& ray, const RayCrossingQuery& query,
        RayFirstHitStatus& failure) const;
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void fillSurfaceDetail(const Ray& ray, double t, RayHit* resultRef) const;
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* buildPolyhedralBoundedSolid(int nmeridians, int nparalels);

public:
    explicit Sphere(double r);
    /// OWN (return): new object; the caller deletes it.
    Geometry* copyGeometry() const override { return new Sphere(radius); }
    RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;

    RaySolidQueryStatus classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const override;

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* resultRef, RayBoundary* boundaryRef = nullptr) const override;

    // Returns zero, one or two roots in increasing order without allocation.
    static int intersectionRoots(const Vector3Dd& origin, const Vector3Dd& direction,
        double radius, const RayCrossingQuery& query, double& nearT, double& farT);

    virtual ~Sphere() {}

    // The other overloads of the base (the one with the workspace) stay visible
    using Solid::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inoutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const override;
    // Explicit inclusive interval; the legacy overload queries [0,+infinity).
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inRay, const RayCrossingQuery& query,
        RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;
    GeometryContainment classifyPoint(const Vector3Dd& p, double distanceTolerance) const override;
    GeometryContainment classifyPointCertified(const Vector3Dd& p, double distanceTolerance) const override;
    GeometryContainment classifyBoxCertified(const Vector3Dd& center, const Vector3Dd& halfWidths) const override;
    int doContainmentTest(const Vector3Dd& p, double distanceTolerance) override;
    void getBounds(GeometryBounds& result) const override;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const override;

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
    void sampleSegment(const Vector3Dd& origin, const Vector3Dd& direction, double t, double length,
        double& outValue, double& outLowestSlope, double& outHighestSlope) const override;
    /// BORROW (return): this geometry; never deleted by the caller.
    const IntervalField* getIntervalField() const override { return this; }
    FloatingInterval encloseField(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z) const override;
    bool encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y, const FloatingInterval& z,
        FloatingInterval& gx, FloatingInterval& gy, FloatingInterval& gz) const override;
    double getRadius() const;
    // Borrowed reference to this object's intrinsic radius; valid while it lives.
    const double& getRadiusReference() const { return radius; }
    // Signed squared implicit function: negative inside, positive outside.
    double implicitValue(const Vector3Dd& point) const { return point.dotProduct(point) - radiusSquared; }
    // Fast normal for a known nonzero surface point in local coordinates.
    Vector3Dd surfaceNormalAtNonzeroPoint(const Vector3Dd& point) const { return point.normalizedFast(); }
    double getRadiusSquared() const;
    void setRadius(double value);

    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;

    /**
    Boundary representation of the sphere, centered at the origin with its
    poles on the Z axis: `parallels` bands of equal latitude step between the
    poles, each one cut into `meridians` sectors starting at +X. The faces
    touching the poles are triangles (a fan around each pole); the faces of
    the other bands are the planar quadrilaterals between two parallels and
    two meridians (two points of each parallel, at the same longitudes).
    @param meridians number of sectors around the Z axis (at least 3)
    @param parallels number of bands from pole to pole (at least 2)
    @return a new boundary representation, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(int meridians, int parallels);

    Vector3Dd spherePosition(double theta, double phi);
    Vector3Dd sphereNormal(double theta, double phi);
    Vector3Dd sphereTangent(double theta, double phi);
    Vector3Dd sphereBinormal(double theta, double phi);
};

inline int Sphere::intersectionRoots(const Vector3Dd& p, const Vector3Dd& d,
    double radius, const RayCrossingQuery& query, double& nearT, double& farT)
{
    const double lengthSquared = d.dotProduct(d);
    if (!(lengthSquared > 0.0) || query.getMinT() > query.getMaxT()) return 0;
    const double directionLength = std::sqrt(lengthSquared);
    const Vector3Dd unitDirection = d.multiply(1.0 / directionLength);
    const double radiusSquared = radius * radius;
    const double ocSquared = p.dotProduct(p);
    const bool inside = ocSquared < radiusSquared;
    const double closest = -p.dotProduct(unitDirection);
    if (!inside && closest < query.getMinimumExteriorApproach()) return 0;
    const double chordSquared = radiusSquared - ocSquared + closest * closest;
    if (chordSquared < query.getMinimumChordSquared()) return 0;
    const double halfChord = std::sqrt(chordSquared);
    farT = (closest + halfChord) / directionLength;
    nearT = (closest - halfChord) / directionLength;
    const bool nearValid = nearT >= query.getMinT() && nearT <= query.getMaxT();
    const bool farValid = farT >= query.getMinT() && farT <= query.getMaxT();
    if (!nearValid && !farValid) return 0;
    if (!nearValid) nearT = farT;
    if (!farValid) farT = nearT;
    return nearT == farT ? 1 : 2;
}

#endif
