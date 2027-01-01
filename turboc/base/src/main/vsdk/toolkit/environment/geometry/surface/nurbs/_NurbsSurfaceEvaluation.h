#ifndef __NURBS_SURFACE_EVALUATION__
#define __NURBS_SURFACE_EVALUATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"

/**
 * Answers questions about a NURBS surface from its data: points, derivatives and curves of constant parameter. It does not change
 * the data.
 *
 * The functions named `local` use the polynomial of the rectangle between the given knots, also at its sides and outside of it.
 */
class _NurbsSurfaceEvaluation {
public:
    /** Interval between two knots for each parameter. */
    class KnotRectangle {
    private:
        int firstU;
        int lastU;
        int firstV;
        int lastV;

    public:
        KnotRectangle(int firstU, int lastU, int firstV, int lastV)
            : firstU(firstU), lastU(lastU), firstV(firstV), lastV(lastV)
        {}

        int getFirst(const BOOLEAN inUDirection) const { return inUDirection ? firstU : firstV; }

        int getLast(const BOOLEAN inUDirection) const { return inUDirection ? lastU : lastV; }
    };

    /** Adds to the parameter the periods that take it inside of the domain; nothing if the basis is not periodic. */
    static void normalizeParameter(const BSplineBasis& basis, double& parameter);

    static Vector3Dd evaluatePoint(const _NurbsSurfaceData& surface, double uParameter, double vParameter);

    static DifferentiableSurface::ValuesUpToFirstDerivative evaluateUpToFirstDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter);

    static DifferentiableSurface::ValuesUpToSecondDerivative evaluateUpToSecondDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter);

    static DifferentiableSurface::ValuesUpToThirdDerivative evaluateUpToThirdDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter);

    /** Derivative of order nu in u and nv in v. */
    static Vector3Dd evaluateDerivative(const _NurbsSurfaceData& surface, double uParameter, double vParameter,
        int uDerivativeOrder, int vDerivativeOrder);

    static Vector3Dd evaluateLocalPoint(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots);

    static DifferentiableSurface::ValuesUpToFirstDerivative evaluateLocalUpToFirstDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots);

    static DifferentiableSurface::ValuesUpToSecondDerivative evaluateLocalUpToSecondDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots);

    static DifferentiableSurface::ValuesUpToThirdDerivative evaluateLocalUpToThirdDerivative(
        const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots);

    static Vector3Dd evaluateLocalDerivative(const _NurbsSurfaceData& surface, double uParameter, double vParameter,
        const KnotRectangle& knots, int uDerivativeOrder, int vDerivativeOrder);

    /**
     * The curve of the surface where u, or v, has a value. Its basis is the one of the other parameter.
     * @param checkRational if it is false, the curve of a rational surface is rational also when its weights are equal
     */
    static _NurbsCurveData extractIsoparametricCurve(
        const _NurbsSurfaceData& surface, BOOLEAN constantU, double parameter, BOOLEAN checkRational);

    /** Tells if the surface has the same curve at the start and at the end of a parameter. */
    static BOOLEAN isClosed(const _NurbsSurfaceData& surface, BOOLEAN inUDirection);

    /**
     * Inverse of the maximum length of each derivative: a tolerance in the space, multiplied by it, is one in the parameter.
     */
    static void computeResolution(const _NurbsSurfaceData& surface, double& uResolution, double& vResolution);
};

#endif
