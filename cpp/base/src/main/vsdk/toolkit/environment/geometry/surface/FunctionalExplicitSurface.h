#ifndef __FUNCTIONAL_EXPLICIT_SURFACE__
#define __FUNCTIONAL_EXPLICIT_SURFACE__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class QuadMesh;
class AlgebraicExpression;
class TriangleMesh;
class Ray;
class RayHit;

class FunctionalExplicitSurface : public Surface {
private:
    java::String functionExpression;
    /// OWN: deleted in `FunctionalExplicitSurface::init`,
    /// `FunctionalExplicitSurface::~FunctionalExplicitSurface`.
    AlgebraicExpression* xyFunction;
    double minXBound;
    double minYBound;
    double minZBound;
    double maxXBound;
    double maxYBound;
    double maxZBound;
    int tesselationHintX;
    int tesselationHintY;
    /// OWN: deleted in `FunctionalExplicitSurface::updateInternalGeometry`,
    /// `FunctionalExplicitSurface::~FunctionalExplicitSurface`.
    TriangleMesh* internalTriangleMesh;

    void init(const java::String& fxy);
    int coord(int tesselationHintX, int tesselationHintY, int ix, int iy);
    void updateInternalGeometry();

public:
    FunctionalExplicitSurface(const java::String& fxy);
    FunctionalExplicitSurface(const FunctionalExplicitSurface&) = delete;
    FunctionalExplicitSurface& operator=(const FunctionalExplicitSurface&) = delete;
    virtual ~FunctionalExplicitSurface();

    java::String getFunctionExpression() const;

    void setBounds(double minXBound, double minYBound, double minZBound,
                   double maxXBound, double maxYBound, double maxZBound);
    void setTesselationHint(int tesx, int tesy);

    int getTesselationHintX() const;
    int getTesselationHintY() const;

    double getMinXBound() const;
    double getMinYBound() const;
    double getMinZBound() const;
    double getMaxXBound() const;
    double getMaxYBound() const;
    double getMaxZBound() const;

    /// BORROW (return): attribute `internalTriangleMesh`; never deleted by the caller.
    TriangleMesh* getInternalTriangleMesh() const;

    /**
    Exports the tessellation of the surface as a mesh of quadrilaterals: the
    same grid of `getTesselationHintX()` x `getTesselationHintY()` cells of
    the internal triangle mesh, without the diagonals that split each cell
    in two triangles, so the lines of the mesh are the lines of constant x
    and y of the surface.
    @return a new mesh (owned by the caller), or null if the surface has no
    valid tessellation (i.e. its function could not be evaluated)
    */
    /// OWN (return): new object; the caller deletes it.
    QuadMesh* exportToQuadMesh();

    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    // The other overloads of the base (the one with the workspace) stay visible
    using Surface::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
};

#endif
