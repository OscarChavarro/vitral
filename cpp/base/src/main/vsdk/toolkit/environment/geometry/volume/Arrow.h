#ifndef __ARROW__
#define __ARROW__

#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class Cone;
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

class Arrow : public Solid {
private:
    static const double NO_HIT;
    static const int DEFAULT_CIRCUMFERENCE_DIVISIONS = 36 / 4;
    static const int DEFAULT_HEIGHT_DIVISIONS = 1;
    static const int MIN_CIRCUMFERENCE_DIVISIONS = 3;
    static const int MIN_HEIGHT_DIVISIONS = 1;

    double baseLength;
    double headLength;
    double baseRadius;
    double headRadius;

    /// OWN: deleted in `Arrow::~Arrow`.
    Cone* baseCylinder;
    /// OWN: deleted in `Arrow::~Arrow`.
    Cone* headCone;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionDistanceOnly(const Ray& inRay, RayHit* outHitRef) const;
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* buildPolyhedralBoundedSolid(
        int nsides, int heightDivisions);

public:
    Arrow(double baseLength, double headLength, double baseRadius, double headRadius);
    Arrow(const Arrow&) = delete;
    Arrow& operator=(const Arrow&) = delete;
    virtual ~Arrow();

    double getBaseLength() const;
    void setBaseLength(double val);
    double getHeadLength() const;
    void setHeadLength(double val);
    double getBaseRadius() const;
    void setBaseRadius(double val);
    double getHeadRadius() const;
    void setHeadRadius(double val);

    // The other overloads of the base (the one with the workspace) stay visible
    using Solid::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const override;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;
    virtual void getBounds(GeometryBounds& result) const override;
    SignedDistanceQuality getSignedDistanceQuality() const override;
    double signedDistance(const Vector3Dd& point) const override;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const override;
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions);
};

#endif
