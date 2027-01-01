#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveModification.h"

#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"
#include "java/util/NoSuchElementException.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDeformation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

namespace {

/** Array for the weights of the poles that an algorithm computes; empty if the curve is not rational. */
RangedArray<double>
weightsFor(const _NurbsCurveData& curve, const int numberOfPoles)
{
    return curve.isRational() ? RangedArray<double>(1, numberOfPoles) : RangedArray<double>();
}

/** The argument of the algorithms for an array made by weightsFor. */
RangedArray<double>*
weightsArgument(const _NurbsCurveData& curve, RangedArray<double>& weights)
{
    return curve.isRational() ? &weights : BSplineCurveAlgorithms::noWeights();
}

/** Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is always after the taken one. */
int
findKnot(const BSplineBasis& basis, const double parameter, const double tolerance, const int takenKnot = -1)
{
    const RangedArray<double>& knots = basis.getKnots();
    int knotIndex = 0;
    double newParameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
        basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
    return java::Math::max(
        std::abs(knots(knotIndex + 1) - newParameter) <= tolerance ? knotIndex + 1 : knotIndex, takenKnot + 1);
}

/** The parameter inside of the domain, or at the knot that it touches. */
double
normalize(const BSplineBasis& basis, const double parameter)
{
    const RangedArray<double>& knots = basis.getKnots();
    int knotIndex = 0;
    double newParameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
        basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
    return newParameter;
}

/** Makes the multiplicity of a knot equal to the degree, if it is lower. */
void
completeMultiplicity(_NurbsCurveData& curve, const int knotIndex)
{
    const BSplineBasis& basis = curve.getBasis();
    const int missing = basis.getDegree() - basis.getMultiplicities()(knotIndex);
    if (missing > 0) {
        _NurbsCurveModification::insertKnots(curve, RangedArray<double>::filled(1, 1, basis.getKnots()(knotIndex)),
            RangedArray<int>::filled(1, 1, missing), java::Math::ulp(1.), true);
    }
}

} // namespace

bool
_NurbsCurveModification::increaseDegree(_NurbsCurveData& curve, const int degree)
{
    const BSplineBasis& basis = curve.getBasis();
    const int oldDegree = basis.getDegree();
    if (degree == oldDegree) {
        return false;
    }
    if (degree < oldDegree || degree > BSplineCurveAlgorithms::getMaximumDegree()) {
        throw InvalidBSplineException("BSpline curve: IncreaseDegree: bad degree value");
    }

    const int numberOfPoles =
        curve.getNumberOfPoles() + (degree - oldDegree) * (basis.getLastKnotIndex() - basis.getFirstKnotIndex());
    const int numberOfKnots = BSplineCurveDegreeElevation::increaseDegreeCountKnots(
        oldDegree, degree, basis.isPeriodic(), basis.getMultiplicities());
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineCurveDegreeElevation::increaseDegree(oldDegree, degree, basis.isPeriodic(), curve.getPoles(),
        curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), poles, weightsArgument(curve, weights), knots,
        multiplicities);

    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().assign(static_cast<RangedArray<double>&&>(knots),
        static_cast<RangedArray<int>&&>(multiplicities), degree, basis.isPeriodic());
    return true;
}

bool
_NurbsCurveModification::insertKnots(_NurbsCurveData& curve, const RangedArray<double>& newKnots,
    const RangedArray<int>& newMultiplicities, const double tolerance, const bool addMultiplicities)
{
    const BSplineBasis& basis = curve.getBasis();
    int numberOfPoles;
    int numberOfKnots;
    if (!BSplineCurveKnotModification::prepareInsertKnots(basis.getDegree(), basis.isPeriodic(), basis.getKnots(),
            basis.getMultiplicities(), newKnots, &newMultiplicities, numberOfPoles, numberOfKnots, tolerance,
            addMultiplicities)) {
        throw InvalidBSplineException("NurbsCurve::insertKnots");
    }
    if (numberOfPoles == curve.getNumberOfPoles()) {
        return false;
    }

    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineCurveKnotModification::insertKnots(basis.getDegree(), basis.isPeriodic(), curve.getPoles(),
        curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), newKnots, &newMultiplicities, poles,
        weightsArgument(curve, weights), knots, multiplicities, tolerance, addMultiplicities);

    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().assign(static_cast<RangedArray<double>&&>(knots),
        static_cast<RangedArray<int>&&>(multiplicities), basis.getDegree(), basis.isPeriodic());
    return true;
}

bool
_NurbsCurveModification::removeKnot(
    _NurbsCurveData& curve, const int knotIndex, const int multiplicity, const double tolerance, bool& changed)
{
    changed = false;
    if (multiplicity < 0) {
        return true;
    }

    const BSplineBasis& basis = curve.getBasis();
    const int firstKnot = basis.getFirstKnotIndex();
    const int lastKnot = basis.getLastKnotIndex();
    if (basis.isPeriodic() ? (knotIndex < firstKnot || knotIndex > lastKnot)
                           : (knotIndex <= firstKnot || knotIndex >= lastKnot)) {
        throw java::IndexOutOfBoundsException("BSpline curve: RemoveKnot: index out of range");
    }

    const int numberOfRemovals = basis.getMultiplicities()(knotIndex) - multiplicity;
    if (numberOfRemovals <= 0) {
        return true;
    }

    const int numberOfPoles = curve.getNumberOfPoles() - numberOfRemovals;
    const int numberOfKnots = basis.getKnots().getLength() - (multiplicity == 0 ? 1 : 0);
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    if (!BSplineCurveKnotModification::removeKnot(knotIndex, multiplicity, basis.getDegree(), basis.isPeriodic(),
            curve.getPoles(), curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), poles,
            weightsArgument(curve, weights), knots, multiplicities, tolerance)) {
        return false;
    }

    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().assign(static_cast<RangedArray<double>&&>(knots),
        static_cast<RangedArray<int>&&>(multiplicities), basis.getDegree(), basis.isPeriodic());
    changed = true;
    return true;
}

void
_NurbsCurveModification::reverse(_NurbsCurveData& curve)
{
    const BSplineBasis& basis = curve.getBasis();
    const int lastPole =
        basis.isPeriodic() ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1 : curve.getPoles().getUpper();
    RangedArray<Vector3Dd> poles(curve.getPoles());
    BSplineCurveAlgorithms::reverse(poles, lastPole);
    RangedArray<double> weights;
    if (curve.isRational()) {
        weights = curve.getWeightsArray();
        BSplineCurveAlgorithms::reverse(weights, lastPole);
    }
    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().reverse();
}

void
_NurbsCurveModification::segment(
    _NurbsCurveData& curve, const double firstParameter, const double lastParameter, const double tolerance)
{
    if (lastParameter < firstParameter) {
        throw InvalidNurbsSegmentException("NurbsCurve::segment");
    }

    const BSplineBasis& basis = curve.getBasis();
    const int degree = basis.getDegree();
    const bool wasPeriodic = basis.isPeriodic();

    // define param distance to keep (eap, Apr 18 2002, occ311)
    double length = 0;
    if (wasPeriodic) {
        const double period = basis.getLastParameter() - basis.getFirstParameter();
        length = lastParameter - firstParameter;
        if (length - period > NurbsTolerances::PARAMETRIC_CONFUSION) {
            throw InvalidNurbsSegmentException("NurbsCurve::segment");
        }
        length = java::Math::min(length, period);
    }

    double newFirstParameter = normalize(basis, firstParameter);
    const double originalNewLastParameter = normalize(basis, lastParameter);
    double newLastParameter = originalNewLastParameter;

    RangedArray<double> endParameters(1, 2);
    endParameters(1) = java::Math::min(newFirstParameter, newLastParameter);
    endParameters(2) = java::Math::max(newFirstParameter, newLastParameter);
    const double maximumParameter =
        java::Math::max(java::Math::max(std::abs(newFirstParameter), std::abs(newLastParameter)),
            java::Math::max(std::abs(basis.getFirstParameter()), std::abs(basis.getLastParameter())));
    const double knotTolerance = java::Math::max(java::Math::ulp(maximumParameter), tolerance);
    if (!wasPeriodic && std::abs(basis.getKnots().getLast() - newFirstParameter) <= knotTolerance) {
        throw InvalidNurbsSegmentException("NurbsCurve::segment: it starts at the end of the curve");
    }
    insertKnots(curve, endParameters, RangedArray<int>::filled(1, 2, degree), knotTolerance, false);

    if (wasPeriodic) { // set the origin at newFirstParameter
        setOrigin(curve, findKnot(basis, firstParameter, knotTolerance));
        if (std::abs(basis.getLastParameter() - newFirstParameter) <=
            knotTolerance) { // the same point at the end of the period
            newFirstParameter = basis.getFirstParameter();
        }
        setNotPeriodic(curve);
        newLastParameter = newFirstParameter + length;
    }

    const int firstKnot = findKnot(basis, newFirstParameter, knotTolerance);
    const int lastKnot = findKnot(basis, newLastParameter, knotTolerance, firstKnot);
    completeMultiplicity(curve, firstKnot);
    completeMultiplicity(curve, lastKnot);

    // The knots of a periodic curve return to the period of firstParameter
    const double shift = length > 0 ? newFirstParameter - firstParameter : length;
    const int numberOfKnots = lastKnot - firstKnot + 1;
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    for (int knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
        knots(knotIndex) = basis.getKnots()(firstKnot + knotIndex - 1) - shift;
        multiplicities(knotIndex) = basis.getMultiplicities()(firstKnot + knotIndex - 1);
    }
    multiplicities(1) = degree + 1;
    multiplicities(numberOfKnots) = degree + 1;
    if (wasPeriodic) {
        knots(1) = firstParameter;
        if (originalNewLastParameter < lastParameter) {
            knots(numberOfKnots) = firstParameter + length;
        }
    }

    const int firstPole =
        BSplineKnotAlgorithms::getPoleIndex(degree, firstKnot, basis.isPeriodic(), basis.getMultiplicities()) + 1;
    const int lastPole = java::Math::min(
        BSplineKnotAlgorithms::getPoleIndex(degree, lastKnot, basis.isPeriodic(), basis.getMultiplicities()) + 1,
        curve.getNumberOfPoles());
    const int numberOfPoles = lastPole - firstPole + 1;
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    for (int poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
        poles(poleIndex) = curve.getPoles()(firstPole + poleIndex - 1);
        if (curve.isRational()) {
            weights(poleIndex) = curve.getWeightsArray()(firstPole + poleIndex - 1);
        }
    }

    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().assign(static_cast<RangedArray<double>&&>(knots),
        static_cast<RangedArray<int>&&>(multiplicities), degree, basis.isPeriodic());
}

void
_NurbsCurveModification::setPeriodic(_NurbsCurveData& curve)
{
    curve.changeBasis().makePeriodic();
    const int numberOfPoles = curve.getBasis().getNumberOfFunctions();
    RangedArray<Vector3Dd> poles(curve.getPoles());
    poles.resize(1, numberOfPoles, true);
    RangedArray<double> weights;
    if (curve.isRational()) {
        weights = curve.getWeightsArray();
        weights.resize(1, numberOfPoles, true);
    }
    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
}

bool
_NurbsCurveModification::setNotPeriodic(_NurbsCurveData& curve)
{
    const BSplineBasis& basis = curve.getBasis();
    if (!basis.isPeriodic()) {
        return false;
    }

    int numberOfKnots;
    int numberOfPoles;
    BSplineCurveKnotModification::prepareUnperiodize(
        basis.getDegree(), basis.getMultiplicities(), numberOfKnots, numberOfPoles);
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineCurveKnotModification::unperiodize(basis.getDegree(), basis.getMultiplicities(), basis.getKnots(),
        curve.getPoles(), curve.getWeights(), multiplicities, knots, poles, weightsArgument(curve, weights));

    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
    curve.changeBasis().assign(static_cast<RangedArray<double>&&>(knots),
        static_cast<RangedArray<int>&&>(multiplicities), basis.getDegree(), false);
    return true;
}

void
_NurbsCurveModification::setOrigin(_NurbsCurveData& curve, const int knotIndex)
{
    const int firstPole = curve.changeBasis().moveOrigin(knotIndex);
    const int numberOfPoles = curve.getNumberOfPoles();
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights = weightsFor(curve, numberOfPoles);
    int newPoleIndex = 1;
    const auto copyPoles = [&](const int firstCopiedPole, const int lastCopiedPole) {
        for (int poleIndex = firstCopiedPole; poleIndex <= lastCopiedPole; poleIndex++) {
            poles(newPoleIndex) = curve.getPoles()(poleIndex);
            if (curve.isRational()) {
                weights(newPoleIndex) = curve.getWeightsArray()(poleIndex);
            }
            newPoleIndex++;
        }
    };
    copyPoles(firstPole, numberOfPoles);
    copyPoles(1, firstPole - 1);
    curve.setPolesAndWeights(static_cast<RangedArray<Vector3Dd>&&>(poles), static_cast<RangedArray<double>&&>(weights));
}

bool
_NurbsCurveModification::setOrigin(_NurbsCurveData& curve, const double parameter, const double tolerance)
{
    const BSplineBasis& basis = curve.getBasis();
    if (!basis.isPeriodic()) {
        throw java::NoSuchElementException("NurbsCurve::setOrigin");
    }

    double firstParameter = basis.getFirstParameter();
    double lastParameter = basis.getLastParameter();
    const double period = lastParameter - firstParameter;
    double parameterInPeriod = parameter;
    while (tolerance < (firstParameter - parameterInPeriod)) {
        parameterInPeriod += period;
    }
    while (tolerance > (lastParameter - parameterInPeriod)) {
        parameterInPeriod -= period;
    }

    bool changed = false;
    if (std::abs(parameter - parameterInPeriod) > tolerance) { // Reparametrize the curve
        const double delta = parameter - parameterInPeriod;
        firstParameter += delta;
        lastParameter += delta;
        curve.changeBasis().translate(delta);
        changed = true;
    }
    // For periodic curve, first and last represent the same point
    if (std::abs(parameter - firstParameter) < tolerance || std::abs(parameter - lastParameter) < tolerance) {
        return changed;
    }

    int nearestKnot = 0;
    double nearestDistance = java::Double::MAX_VALUE;
    for (int knotIndex = 1; knotIndex <= basis.getKnots().getLength(); knotIndex++) {
        const double knotDistance = basis.getKnots()(knotIndex) - parameter;
        if (std::abs(knotDistance) < std::abs(nearestDistance)) {
            nearestKnot = knotIndex;
            nearestDistance = knotDistance;
        }
    }
    if (std::abs(nearestDistance) > tolerance) {
        insertKnots(curve, RangedArray<double>::filled(1, 1, parameter), RangedArray<int>::filled(1, 1, 1), 0.0, true);
        if (nearestDistance < 0.) {
            nearestKnot++;
        }
    }
    setOrigin(curve, nearestKnot);
    return true;
}

bool
_NurbsCurveModification::movePoint(_NurbsCurveData& curve, const double parameter, const Vector3Dd& displacement,
    const int firstPole, const int lastPole, int& firstModifiedPole, int& lastModifiedPole)
{
    const int numberOfPoles = curve.getNumberOfPoles();
    if (firstPole < 1 || firstPole > numberOfPoles || lastPole < 1 || lastPole > numberOfPoles ||
        firstPole > lastPole) {
        throw java::IndexOutOfBoundsException("BSpline curve: MovePoint: Index and #pole mismatch");
    }
    const BSplineBasis& basis = curve.getBasis();
    double normalizedParameter = parameter;
    basis.normalizeParameter(normalizedParameter);
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    BSplineCurveDeformation::movePoint(normalizedParameter, displacement, firstPole, lastPole, basis.getDegree(),
        curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), firstModifiedPole, lastModifiedPole, poles);
    if (firstModifiedPole == 0) {
        return false;
    }
    curve.setPoles(static_cast<RangedArray<Vector3Dd>&&>(poles));
    return true;
}

bool
_NurbsCurveModification::movePointAndTangent(_NurbsCurveData& curve, const double parameter,
    const Vector3Dd& displacement, const Vector3Dd& derivativeChange, const double tolerance,
    const int startingCondition, const int endingCondition, int& errorStatus)
{
    const BSplineBasis& basis = curve.getBasis();
    RangedArray<Vector3Dd> poles(1, curve.getNumberOfPoles());
    BSplineCurveDeformation::movePointAndTangent(parameter, displacement, derivativeChange, tolerance,
        basis.getDegree(), startingCondition, endingCondition, curve.getPoles(), curve.getWeights(),
        basis.getFlatKnots(), poles, errorStatus);
    if (errorStatus != 0) {
        return false;
    }
    curve.setPoles(static_cast<RangedArray<Vector3Dd>&&>(poles));
    return true;
}
