#ifndef __ALTERNATE_CURVE_EVALUATION__
#define __ALTERNATE_CURVE_EVALUATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Another way to evaluate a curve, that a client attaches to it: for example, the same curve with simpler formulas. The curve
 * asks it first, and evaluates itself when the answer is false.
 */
class AlternateCurveEvaluation {
public:
    virtual ~AlternateCurveEvaluation() {}

    virtual BOOLEAN tryEvaluatePoint(const double parameter, Vector3Dd& result) = 0;
    virtual BOOLEAN tryEvaluateUpToFirstDerivative(
        const double parameter, DifferentiableCurve::ValuesUpToFirstDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateUpToSecondDerivative(
        const double parameter, DifferentiableCurve::ValuesUpToSecondDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateUpToThirdDerivative(
        const double parameter, DifferentiableCurve::ValuesUpToThirdDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateDerivative(const double parameter, const int derivativeOrder, Vector3Dd& result) = 0;

    /** Throws a RuntimeException when it can not be attached to that curve. */
    virtual void validate(const DifferentiableCurve* user) = 0;
};

#endif
