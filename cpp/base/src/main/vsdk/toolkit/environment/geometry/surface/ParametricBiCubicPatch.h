#ifndef __PARAMETRIC_BI_CUBIC_PATCH__
#define __PARAMETRIC_BI_CUBIC_PATCH__


#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class QuadMesh;
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"
#include "vsdk/toolkit/environment/geometry/surface/_ParametricBiCubicPatchIntersector.h"
class ParametricCurve;
class Ray;
class RayHit;

class ParametricBiCubicPatch : public Surface {
private:
    Matrix4x4d geometryMatrixX;
    Matrix4x4d geometryMatrixY;
    Matrix4x4d geometryMatrixZ;

public:

    static const int FERGUSON = 7;

private:
    /// Note that the contourCurve must have 4 points with its respective
    /// control parameters.
    /// OWN: deleted in the destructor and when it is replaced; may be null.
    ParametricCurve* contourCurve;

private:
    Matrix4x4d sParameterMatrix;
    Matrix4x4d tParameterMatrix;
    Matrix4x4d sDerivativeParameterMatrix;
    Matrix4x4d tDerivativeParameterMatrix;
    Matrix4x4d basisMatrix;
    Matrix4x4d transposedBasisMatrix;
    Matrix4x4d coefficientMatrixX;
    Matrix4x4d coefficientMatrixY;
    Matrix4x4d coefficientMatrixZ;

    Vector3Dd controlMeshPoints[4][4];
    bool hasControlMeshPoints;
    /// C++ port note: the coefficient matrices are values, so this tells
    /// when they were built (Java checks for null matrices)
    bool hasCoefficientMatrices;

    int approximationSteps;

    // Ray intersection structures, built with the patch matrices (never by a
    // query: queries only read the patch). Shared by the copies of the
    // patch, as it is immutable
    SharedPointer<const _ParametricBiCubicPatchIntersector> rayIntersector;

    /// BORROW (return): result of `SharedPointer::get`; never deleted by the caller.
    const _ParametricBiCubicPatchIntersector* getRayIntersector() const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    static void fillHitInformation(
        const _ParametricBiCubicPatchIntersector& intersector,
        const _ParametricBiCubicPatchIntersector::PatchHit& hit,
        const Ray& inRay, RayHit* outDataRef);

private:
    int type;

public:

    ParametricBiCubicPatch();
    ParametricBiCubicPatch(const ParametricBiCubicPatch&) = delete;
    ParametricBiCubicPatch& operator=(const ParametricBiCubicPatch&) = delete;
    virtual ~ParametricBiCubicPatch();

    /// OWN: `curve`: kept in attribute `contourCurve`; deleted by this patch.
    void buildFergusonPatch(ParametricCurve* curve);
    /// BORROW: `controlMeshPointsRef`: valid during the call; never deleted here.
    void buildBezierPatch(const Vector3Dd controlMeshPointsRef[4][4]);

    /**
    Returns the control point of the Bezier patch equivalent to current
    patch (for Bezier patches, this is the original control mesh point).
    PRE: Some of the "build*Patch" methods should be called before calling
    this method.
    @param i control point index on the s direction, in [0, 3]
    @param j control point index on the t direction, in [0, 3]
    @param outPoint receives the Bezier control point (i, j)
    @return false if the patch has not been built (Java returns null)
    */
    bool getBezierControlPoint(int i, int j, Vector3Dd& outPoint) const;

    int getApproximationSteps() const;
    void setApproximationSteps(int n);

    int getType() const;
    void setType(int type);

    void printGeometryMatrices() const;

    void evaluate(Vector3Dd& p, double s, double t);
    Vector3Dd evaluateTangent(double s, double t);
    Vector3Dd evaluateBinormal(double s, double t);
    Vector3Dd evaluateNormal(double s, double t);

    // The other overloads of the base (the one with the workspace) stay visible
    using Surface::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& r) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double intT, RayHit* outDataRef) const;
    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    /**
    Exports an approximation of the patch as a mesh of quadrilaterals: the
    patch is evaluated on a grid of `getApproximationSteps()` x
    `getApproximationSteps()` cells of its parameters (s, t) in [0, 1] x
    [0, 1], so the lines of the mesh are isoparametric lines of the patch.
    @return a new mesh (owned by the caller)
    */
    /// OWN (return): new object; the caller deletes it.
    QuadMesh* exportToQuadMesh();

private:
    static const int INITIAL_APPROXIMATION_STEPS = 12;

    void calculateMatrices();
    void buildGeometryMatricesXYZ_Bezier();
    void buildGeometryMatricesXYZ_Hermite();
    void buildGeometryMatricesXYZ_Ferguson();

public:
    const Matrix4x4d &getGeometryMatrixX() const { return geometryMatrixX; }
    const Matrix4x4d &getGeometryMatrixY() const { return geometryMatrixY; }
    const Matrix4x4d &getGeometryMatrixZ() const { return geometryMatrixZ; }
    /// BORROW (return): attribute `contourCurve`; never deleted by the caller.
    ParametricCurve *getContourCurve() const { return contourCurve; }
    /**
    Replaces the contour curve and deletes the previous one, unless it is the
    same curve.
    */
    /// OWN: `value`: kept in attribute `contourCurve`; deleted by this patch; may be null.
    void setContourCurve(ParametricCurve *value);
};

#endif
