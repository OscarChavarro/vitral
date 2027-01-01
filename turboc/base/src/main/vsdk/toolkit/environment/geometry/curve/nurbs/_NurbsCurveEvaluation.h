#ifndef __NURBS_CURVE_EVALUATION__
#define __NURBS_CURVE_EVALUATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Answers questions about a NURBS curve from its data: points, derivatives and continuity. It does not change the data.
 *
 * The functions named `local` use the polynomial of the interval between two given knots, also at its ends and outside of it:
 * at a knot, the derivatives of each side can be different.
 */
class _NurbsCurveEvaluation {
public:
    static Vector3Dd evaluatePoint(const _NurbsCurveData& curve, double parameter);

    static DifferentiableCurve::ValuesUpToFirstDerivative evaluateUpToFirstDerivative(
        const _NurbsCurveData& curve, double parameter);

    static DifferentiableCurve::ValuesUpToSecondDerivative evaluateUpToSecondDerivative(
        const _NurbsCurveData& curve, double parameter);

    static DifferentiableCurve::ValuesUpToThirdDerivative evaluateUpToThirdDerivative(
        const _NurbsCurveData& curve, double parameter);

    /** Derivative of order n, that is 1 or more. */
    static Vector3Dd evaluateDerivative(const _NurbsCurveData& curve, double parameter, int derivativeOrder);

    static Vector3Dd evaluateLocalPoint(const _NurbsCurveData& curve, double parameter, int firstKnot, int lastKnot);

    static DifferentiableCurve::ValuesUpToFirstDerivative evaluateLocalUpToFirstDerivative(
        const _NurbsCurveData& curve, double parameter, int firstKnot, int lastKnot);

    static DifferentiableCurve::ValuesUpToSecondDerivative evaluateLocalUpToSecondDerivative(
        const _NurbsCurveData& curve, double parameter, int firstKnot, int lastKnot);

    static DifferentiableCurve::ValuesUpToThirdDerivative evaluateLocalUpToThirdDerivative(
        const _NurbsCurveData& curve, double parameter, int firstKnot, int lastKnot);

    static Vector3Dd evaluateLocalDerivative(
        const _NurbsCurveData& curve, double parameter, int firstKnot, int lastKnot, int derivativeOrder);

    /**
     * Tells if the direction of the tangent changes less than an angle at the knots between two parameters. The interval of a
     * periodic curve can cross its origin.
     */
    static BOOLEAN isTangentContinuous(
        const _NurbsCurveData& curve, double firstParameter, double lastParameter, double angularTolerance);

    /** Inverse of the maximum length of the derivative: a tolerance in the space, multiplied by it, is one in the parameter. */
    static double computeResolution(const _NurbsCurveData& curve);
};

#endif
