#ifndef __ARROW__
#define __ARROW__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class Cone;
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

class Arrow : public Solid {
private:
    static const double NO_HIT;
    enum {
        DEFAULT_CIRCUMFERENCE_DIVISIONS = 36 / 4,
        DEFAULT_HEIGHT_DIVISIONS = 1,
        MIN_CIRCUMFERENCE_DIVISIONS = 3,
        MIN_HEIGHT_DIVISIONS = 1
    };

    double baseLength;
    double headLength;
    double baseRadius;
    double headRadius;

    /// OWN: deleted in `Arrow::~Arrow`.
    Cone* baseCylinder;
    /// OWN: deleted in `Arrow::~Arrow`.
    Cone* headCone;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN doIntersectionDistanceOnly(const Ray& inRay, RayHit* outHitRef) const;
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* buildPolyhedralBoundedSolid(
        int nsides, int heightDivisions);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    Arrow(double baseLength, double headLength, double baseRadius, double headRadius);
    virtual ~Arrow();

    double getBaseLength() const;
    void setBaseLength(double val);
    double getHeadLength() const;
    void setHeadLength(double val);
    double getBaseRadius() const;
    void setBaseRadius(double val);
    double getHeadRadius() const;
    void setHeadRadius(double val);

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions);
private:
    // Not copyable: declared and not defined
    Arrow(const Arrow&);
    Arrow& operator=(const Arrow&);
};

#endif
