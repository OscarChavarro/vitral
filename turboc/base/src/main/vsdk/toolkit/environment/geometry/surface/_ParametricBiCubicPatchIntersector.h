//= References:                                                             =
//= [WAYN1990] Knapp Wayne. "Ray with Bicubic Patch Intersection Problem",  =
//=            Ray Tracing News, volume 3, number 3, july 13 1990.          =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics, princi-   =
//=            ples and practice" - second edition, Addison Wesley, 1992.   =
//= [POVR1993] POV-Ray 1.0/2.x "bezier.c" bicubic_patch implementation.     =

#ifndef __PRMTRC_B_CBC_PTCH_INTRSCTR__
#define __PRMTRC_B_CBC_PTCH_INTRSCTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class GeometryBounds;
class Matrix4x4d;
class Ray;
struct _ParametricBiCubicPatchNode;

/**
Ray / bicubic patch intersection support for `ParametricBiCubicPatch`.

This follows the "subdivision tree" strategy (POV-Ray bicubic_patch type 1/3,
as replicated on povCpp) discussed in [WAYN1990]: the patch is converted to
its Bezier control net, the net is recursively split by de Casteljau
subdivision until every sub-patch is flat enough, and a tree of bounding
spheres around the sub-patch control nets is built. Each ray walks the tree,
discarding sub-trees whose bounding sphere is missed, and leaf sub-patches are
tested as two triangles built from their corners.

Differences with respect to the povCpp version, aimed at rendering quality:
<UL>
  <LI> All leaves are at the same subdivision depth, so neighboring leaves
  share their corner points and the triangle approximation has no cracks
  (T-junctions) that would let rays leak through the surface.
  <LI> The flatness criterion measures the distance from the control net to
  the bilinear interpolation of the sub-patch corners. That bounds both the
  out of plane bending (as in povCpp) and the in plane curvature of the
  sub-patch borders.
  <LI> The (u, v) parameters of the triangle hit are refined with a few Newton
  iterations on the exact surface, so the reported point, normal, tangent and
  texture coordinates are the ones of the true bicubic surface.
</UL>

Instances are immutable after construction, so they can be shared by
multiple raytracing threads.
*/
class _ParametricBiCubicPatchIntersector {
public:
    /**
    Result of a ray/patch query, in patch parameter space.
    */
    struct PatchHit {
    private:
        double t;
        double u;
        double v;
        double pointX;
        double pointY;
        double pointZ;
        double triangleNx;
        double triangleNy;
        double triangleNz;

    public:
        PatchHit();

        double getT() const { return t; }
        void setT(double value) { t = value; }
        double getU() const { return u; }
        void setU(double value) { u = value; }
        double getV() const { return v; }
        void setV(double value) { v = value; }
        double getPointX() const { return pointX; }
        void setPointX(double value) { pointX = value; }
        double getPointY() const { return pointY; }
        void setPointY(double value) { pointY = value; }
        double getPointZ() const { return pointZ; }
        void setPointZ(double value) { pointZ = value; }
        double getTriangleNx() const { return triangleNx; }
        void setTriangleNx(double value) { triangleNx = value; }
        double getTriangleNy() const { return triangleNy; }
        void setTriangleNy(double value) { triangleNy = value; }
        double getTriangleNz() const { return triangleNz; }
        void setTriangleNz(double value) { triangleNz = value; }
    };

    /**
    Builds the intersection structures for the patch with the given power
    basis coefficient matrices (`M * G * Mt` for each coordinate).
    @param coefficientMatrixX x coordinate coefficients
    @param coefficientMatrixY y coordinate coefficients
    @param coefficientMatrixZ z coordinate coefficients
    */
    _ParametricBiCubicPatchIntersector(const Matrix4x4d& coefficientMatrixX,
                                       const Matrix4x4d& coefficientMatrixY,
                                       const Matrix4x4d& coefficientMatrixZ);
    ~_ParametricBiCubicPatchIntersector();

    /**
    @param i control point index on the s (u) direction, in [0, 3]
    @param j control point index on the t (v) direction, in [0, 3]
    @return the Bezier control point (i, j) equivalent to current patch
    */
    Vector3Dd getBezierControlPoint(int i, int j) const;

    /**
    The box of the Bezier control net, which contains the whole patch.
    @param result Indeterminate if a control point is not finite
    */
    void getBounds(GeometryBounds& result) const;

    /**
    Bounding box of the Bezier control net. By the convex hull property it
    contains the whole patch.
    @param outMinMaxRef receives the min-max array as specified by
    `Geometry::getMinMax`
    */
    /// BORROW: `outMinMaxRef`: valid during the call; never deleted here.
    void getMinMax(double outMinMaxRef[6]) const;

    /**
    Finds the nearest intersection of the ray with the patch.
    @param ray ray to test, its direction does not need to be normalized
    @param outHit receives the nearest hit with positive ray parameter
    @return false if the ray misses the patch (Java returns null)
    */
    BOOLEAN intersect(const Ray& ray, PatchHit& outHit) const;

    /**
    Evaluates the patch and its first partial derivatives.
    @param u parameter in the s direction
    @param v parameter in the t direction
    @param outRef receives point (0..2), dS/du (3..5) and dS/dv (6..8)
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    void evaluate(double u, double v, double outRef[9]) const;

private:
    typedef _ParametricBiCubicPatchNode PatchNode;

    /// Bezier control net, stored as 16 points of 3 coordinates, with point
    /// (i, j) at index 3*(4*i + j). Index i follows the s (u) parameter and
    /// index j the t (v) parameter of `ParametricBiCubicPatch::evaluate`.
    double bezierNet[48];
    /// OWN: deleted in `_ParametricBiCubicPatchIntersector::~_ParametricBiCubicPatchIntersector`.
    PatchNode* root;
    int subdivisionDepth;

    _ParametricBiCubicPatchIntersector(const _ParametricBiCubicPatchIntersector&);
    _ParametricBiCubicPatchIntersector& operator=(
        const _ParametricBiCubicPatchIntersector&);

    void storeBezierCoordinate(const Matrix4x4d& coefficients, int coordinate);
    /// BORROW: `netRef`: valid during the call; never deleted here.
    static int requiredSubdivisionDepth(const double netRef[48], int depth,
                                        double tolerance);
    /// BORROW: `netRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    PatchNode* buildTree(const double netRef[48], int depth,
                         double u0, double u1, double v0, double v1) const;
    /// BORROW: `netRef`, `quartersRef`: valid during the call; never deleted here.
    static void splitInFour(const double netRef[48], double quartersRef[4][48]);
    /// BORROW: `netRef`, `lowRef`, `highRef`: valid during the call; never deleted here.
    static void splitU(const double netRef[48], double lowRef[48], double highRef[48]);
    /// BORROW: `netRef`, `lowRef`, `highRef`: valid during the call; never deleted here.
    static void splitV(const double netRef[48], double lowRef[48], double highRef[48]);
    /// BORROW: `lowRef`, `highRef`: valid during the call; never deleted here.
    static void deCasteljau(double p0, double p1, double p2, double p3,
                            double lowRef[], double highRef[],
                            int start, int stride);
    /// BORROW: `netRef`: valid during the call; never deleted here.
    static double subPatchFlatness(const double netRef[48]);
public:
    // C++ port note: public for the top level _ParametricBiCubicPatchNode (a
    // nested class reads no private member of its enclosing one in Turbo C++).
    /// BORROW: `netRef`, `outSphereRef`: valid during the call; never deleted here.
    static void boundingSphere(const double netRef[48], double outSphereRef[4]);
    /// BORROW: `netRef`, `targetRef`: valid during the call; never deleted here.
    static void copyPoint(const double netRef[48], int i, int j,
                          double targetRef[], int targetIndex);
private:
    /// BORROW: `nodeRef`, `oRef`, `dRef`: valid during the call; never deleted here.
    void walkTree(const PatchNode* nodeRef, const double oRef[3], const double dRef[3],
                  double directionLengthSquared, PatchHit& best) const;
    /// BORROW: `nodeRef`, `oRef`, `dRef`: valid during the call; never deleted here.
    static BOOLEAN sphericalBoundsCheck(const PatchNode* nodeRef, const double oRef[3],
                                     const double dRef[3],
                                     double directionLengthSquared,
                                     double maxT);
    /// BORROW: `oRef`, `dRef`, `cornersRef`, `resultRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN intersectTriangle(const double oRef[3], const double dRef[3],
                                  const double cornersRef[12],
                                  int a, int b, int c, double resultRef[3]);
    /// BORROW: `nodeRef`, `oRef`, `dRef`, `cornersRef`: valid during the call; never deleted here.
    void acceptHit(const PatchNode* nodeRef, const double oRef[3], const double dRef[3],
                   const double cornersRef[12], int a, int b, int c,
                   double t, double u, double v, PatchHit& best) const;
    /// BORROW: `oRef`, `dRef`, `uvtRef`: valid during the call; never deleted here.
    BOOLEAN refineOnSurface(const double oRef[3], const double dRef[3],
                         double uvtRef[3]) const;
    static double determinant3x3(double a, double b, double c,
                                 double d, double e, double f,
                                 double g, double h, double i);
    /// BORROW: `bRef`, `dbRef`: valid during the call; never deleted here.
    static void bernstein(double t, double bRef[4], double dbRef[4]);
    static double clamp01(double value);
};

#endif
