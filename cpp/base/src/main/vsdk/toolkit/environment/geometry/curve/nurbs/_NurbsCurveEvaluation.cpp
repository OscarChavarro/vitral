#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.h"

#include <cmath>

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveParametricTolerance.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numerics/PeriodicParameter.h"

namespace {

/** Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. */
inline int
locateSpan(const BSplineBasis& basis, double& parameter)
{
    int span = 0;
    const double original = parameter;
    basis.normalizeParameter(parameter);
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), basis.getFlatKnots(),
        BSplineKnotAlgorithms::noMultiplicities(), original, basis.isPeriodic(), span, parameter);
    return span;
}

/** Index of the knot, between the two given ones, where the interval of the parameter starts. */
int
locateLocalSpan(const BSplineBasis& basis, double& parameter, const int firstKnot, const int lastKnot)
{
    if (firstKnot == lastKnot) {
        throw InvalidBSplineException("_NurbsCurveEvaluation: the interval of knots is empty");
    }
    int span = 0;
    const double original = parameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), basis.getKnots(), basis.getMultiplicities(), original,
        basis.isPeriodic(), firstKnot, lastKnot, span, parameter);
    return span;
}

/** Tells if a vector has no direction, or both have different ones. It is false when they have coordinates that are not numbers. */
bool
isTangentBreak(const Vector3Dd& firstTangent, const Vector3Dd& secondTangent, const double angularTolerance)
{
    return firstTangent.lengthSquared() <= NurbsTolerances::RESOLUTION ||
        secondTangent.lengthSquared() <= NurbsTolerances::RESOLUTION ||
        std::abs(firstTangent.angle(secondTangent)) > angularTolerance;
}

} // namespace

Vector3Dd
_NurbsCurveEvaluation::evaluatePoint(const _NurbsCurveData& curve, double parameter)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateSpan(basis, parameter);
    Vector3Dd point;
    BSplineCurveAlgorithms::computePoint(parameter, span, basis.getDegree(), basis.isPeriodic(), curve.getPoles(),
        curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(), point);
    return point;
}

DifferentiableCurve::ValuesUpToFirstDerivative
_NurbsCurveEvaluation::evaluateUpToFirstDerivative(const _NurbsCurveData& curve, double parameter)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateSpan(basis, parameter);
    DifferentiableCurve::ValuesUpToFirstDerivative result;
    BSplineCurveAlgorithms::computeUpToFirstDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        result.changePoint(), result.changeFirstDerivative());
    return result;
}

DifferentiableCurve::ValuesUpToSecondDerivative
_NurbsCurveEvaluation::evaluateUpToSecondDerivative(const _NurbsCurveData& curve, double parameter)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateSpan(basis, parameter);
    DifferentiableCurve::ValuesUpToSecondDerivative result;
    BSplineCurveAlgorithms::computeUpToSecondDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        result.changePoint(), result.changeFirstDerivative(), result.changeSecondDerivative());
    return result;
}

DifferentiableCurve::ValuesUpToThirdDerivative
_NurbsCurveEvaluation::evaluateUpToThirdDerivative(const _NurbsCurveData& curve, double parameter)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateSpan(basis, parameter);
    DifferentiableCurve::ValuesUpToThirdDerivative result;
    BSplineCurveAlgorithms::computeUpToThirdDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        result.changePoint(), result.changeFirstDerivative(), result.changeSecondDerivative(),
        result.changeThirdDerivative());
    return result;
}

Vector3Dd
_NurbsCurveEvaluation::evaluateDerivative(
    const _NurbsCurveData& curve, const double parameter, const int derivativeOrder)
{
    const BSplineBasis& basis = curve.getBasis();
    Vector3Dd derivative;
    BSplineCurveAlgorithms::computeDerivative(parameter, derivativeOrder, 0, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        derivative);
    return derivative;
}

Vector3Dd
_NurbsCurveEvaluation::evaluateLocalPoint(
    const _NurbsCurveData& curve, double parameter, const int firstKnot, const int lastKnot)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateLocalSpan(basis, parameter, firstKnot, lastKnot);
    Vector3Dd point;
    BSplineCurveAlgorithms::computePoint(parameter, span, basis.getDegree(), basis.isPeriodic(), curve.getPoles(),
        curve.getWeights(), basis.getKnots(), &basis.getMultiplicities(), point);
    return point;
}

DifferentiableCurve::ValuesUpToFirstDerivative
_NurbsCurveEvaluation::evaluateLocalUpToFirstDerivative(
    const _NurbsCurveData& curve, double parameter, const int firstKnot, const int lastKnot)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateLocalSpan(basis, parameter, firstKnot, lastKnot);
    DifferentiableCurve::ValuesUpToFirstDerivative result;
    BSplineCurveAlgorithms::computeUpToFirstDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getKnots(), &basis.getMultiplicities(), result.changePoint(),
        result.changeFirstDerivative());
    return result;
}

DifferentiableCurve::ValuesUpToSecondDerivative
_NurbsCurveEvaluation::evaluateLocalUpToSecondDerivative(
    const _NurbsCurveData& curve, double parameter, const int firstKnot, const int lastKnot)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateLocalSpan(basis, parameter, firstKnot, lastKnot);
    DifferentiableCurve::ValuesUpToSecondDerivative result;
    BSplineCurveAlgorithms::computeUpToSecondDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getKnots(), &basis.getMultiplicities(), result.changePoint(),
        result.changeFirstDerivative(), result.changeSecondDerivative());
    return result;
}

DifferentiableCurve::ValuesUpToThirdDerivative
_NurbsCurveEvaluation::evaluateLocalUpToThirdDerivative(
    const _NurbsCurveData& curve, double parameter, const int firstKnot, const int lastKnot)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateLocalSpan(basis, parameter, firstKnot, lastKnot);
    DifferentiableCurve::ValuesUpToThirdDerivative result;
    BSplineCurveAlgorithms::computeUpToThirdDerivative(parameter, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getKnots(), &basis.getMultiplicities(), result.changePoint(),
        result.changeFirstDerivative(), result.changeSecondDerivative(), result.changeThirdDerivative());
    return result;
}

Vector3Dd
_NurbsCurveEvaluation::evaluateLocalDerivative(
    const _NurbsCurveData& curve, double parameter, const int firstKnot, const int lastKnot, const int derivativeOrder)
{
    const BSplineBasis& basis = curve.getBasis();
    const int span = locateLocalSpan(basis, parameter, firstKnot, lastKnot);
    Vector3Dd derivative;
    BSplineCurveAlgorithms::computeDerivative(parameter, derivativeOrder, span, basis.getDegree(), basis.isPeriodic(),
        curve.getPoles(), curve.getWeights(), basis.getKnots(), &basis.getMultiplicities(), derivative);
    return derivative;
}

bool
_NurbsCurveEvaluation::isTangentContinuous(const _NurbsCurveData& curve, const double firstParameter,
    const double lastParameter, const double angularTolerance)
{
    const BSplineBasis& basis = curve.getBasis();
    if (basis.hasContinuityOrder(1)) {
        return true;
    }

    const double domainFirst = basis.getFirstParameter();
    const double domainLast = basis.getLastParameter();
    const bool periodic = basis.isPeriodic();
    const bool wholePeriod = periodic &&
        static_cast<long double>(lastParameter) - static_cast<long double>(firstParameter) >=
            static_cast<long double>(domainLast) - static_cast<long double>(domainFirst);
    const double normalizedFirstParameter =
        periodic ? PeriodicParameter::getInPeriod(firstParameter, domainFirst, domainLast) : firstParameter;
    const double normalizedLastParameter =
        periodic ? PeriodicParameter::getInPeriod(lastParameter, domainFirst, domainLast) : lastParameter;
    const bool wrapped = periodic && normalizedFirstParameter > normalizedLastParameter;
    const int firstKnot = basis.getFirstKnotIndex();
    const int lastKnot = basis.getLastKnotIndex();

    for (int knotIndex = firstKnot + 1; knotIndex <= lastKnot - 1; knotIndex++) {
        const double knot = basis.getKnots()(knotIndex);

        // A translated periodic interval covers one arc or both sides of the seam.
        if (!wholePeriod &&
            (wrapped ? (knot < normalizedFirstParameter && knot > normalizedLastParameter)
                     : (knot < normalizedFirstParameter || knot > normalizedLastParameter))) {
            continue;
        }
        if (basis.getMultiplicities()(knotIndex) >= basis.getDegree() &&
            isTangentBreak(evaluateLocalUpToFirstDerivative(curve, knot, knotIndex - 1, knotIndex).getFirstDerivative(),
                evaluateLocalUpToFirstDerivative(curve, knot, knotIndex, knotIndex + 1).getFirstDerivative(),
                angularTolerance)) {
            return false;
        }
    }

    if (!periodic ||
        (!wholePeriod && !wrapped && normalizedFirstParameter != domainFirst &&
            normalizedLastParameter != domainFirst && normalizedFirstParameter != domainLast &&
            normalizedLastParameter != domainLast)) {
        return true;
    }

    // Compare the actual one-sided derivatives at the periodic seam.
    return !isTangentBreak(
        evaluateLocalUpToFirstDerivative(curve, domainFirst, firstKnot, firstKnot + 1).getFirstDerivative(),
        evaluateLocalUpToFirstDerivative(curve, domainLast, lastKnot - 1, lastKnot).getFirstDerivative(),
        angularTolerance);
}

double
_NurbsCurveEvaluation::computeResolution(const _NurbsCurveData& curve)
{
    const BSplineBasis& basis = curve.getBasis();
    const RangedArray<Vector3Dd>& poles = curve.getPoles();
    double resolution = 0.0;
    if (!basis.isPeriodic()) {
        BSplineCurveParametricTolerance::computeParametricTolerance(
            poles, curve.getWeights(), poles.getLength(), basis.getFlatKnots(), basis.getDegree(), 1., resolution);
        return resolution;
    }

    int numberOfKnots;
    int numberOfPoles;
    BSplineCurveKnotModification::prepareUnperiodize(
        basis.getDegree(), basis.getMultiplicities(), numberOfKnots, numberOfPoles);
    RangedArray<Vector3Dd> newPoles(1, numberOfPoles);
    RangedArray<double> newWeights(1, numberOfPoles);
    for (int poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
        const int sourcePoleIndex = (poleIndex - 1) % poles.getLength() + 1;
        newPoles(poleIndex) = poles(sourcePoleIndex);
        newWeights(poleIndex) = curve.getWeightsArray()(sourcePoleIndex);
    }
    BSplineCurveParametricTolerance::computeParametricTolerance(newPoles,
        curve.isRational() ? &newWeights : BSplineCurveAlgorithms::noWeights(), newPoles.getLength(),
        basis.getFlatKnots(), basis.getDegree(), 1., resolution);
    return resolution;
}
