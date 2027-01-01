#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"
#include "java/util/NoSuchElementException.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

BSplineBasis::BSplineBasis()
    : degree(0), periodic(FALSE), knotDistribution(KNOT_DISTRIBUTION_NON_UNIFORM), continuity(CONTINUITY_C0)
{}

BSplineBasis::BSplineBasis(
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic)
    : degree(degree),
      periodic(periodic),
      knotDistribution(KNOT_DISTRIBUTION_NON_UNIFORM),
      continuity(CONTINUITY_C0)
{
    validate(knots, multiplicities, degree);
    if (BSplineKnotAlgorithms::getNumberOfPoles(degree, periodic, multiplicities) == 0) {
        throw InvalidBSplineException("BSplineBasis: the multiplicities do not define functions");
    }

    this->knots.resize(1, knots.getLength(), FALSE);
    this->knots.copyValues(knots);

    this->multiplicities.resize(1, multiplicities.getLength(), FALSE);
    this->multiplicities.copyValues(multiplicities);

    update();
}

void
BSplineBasis::validate(const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree)
{
    if (degree < 1 || degree > PolynomialAlgorithms::MAXIMUM_DEGREE) {
        throw InvalidBSplineException("BSplineBasis: invalid degree");
    }
    if (knots.getLength() != multiplicities.getLength()) {
        throw InvalidBSplineException("BSplineBasis: Knot and Mult array size mismatch");
    }
    for (int knotIndex = knots.getLower(); knotIndex < knots.getUpper(); knotIndex++) {
        if (knots(knotIndex + 1) - knots(knotIndex) <= Math::ulp(fabs(knots(knotIndex)))) {
            throw InvalidBSplineException("BSplineBasis: Knots interval values too close");
        }
    }
}

void
BSplineBasis::assign(
    RangedArray<double>& knots, RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic)
{
    this->knots.move(knots);
    this->multiplicities.move(multiplicities);
    this->degree = degree;
    this->periodic = periodic;
    update();
}

void
BSplineBasis::update()
{
    int maximumMultiplicity = 0;
    BSplineKnotAlgorithms::analyzeKnots(degree, periodic, knots, multiplicities, knotDistribution, maximumMultiplicity);

    if (knotDistribution == KNOT_DISTRIBUTION_UNIFORM && !periodic) {
        flatKnots.resize(knots.getLower(), knots.getUpper(), FALSE);
        flatKnots.assign(knots);
    } else {
        flatKnots.resize(1, BSplineKnotAlgorithms::getKnotSequenceLength(multiplicities, degree, periodic), FALSE);
        BSplineKnotAlgorithms::computeKnotSequence(knots, multiplicities, degree, periodic, flatKnots);
    }

    if (maximumMultiplicity == 0) {
        continuity = CONTINUITY_CN;
        return;
    }
    switch (degree - maximumMultiplicity) {
        case 0:
            continuity = CONTINUITY_C0;
            break;
        case 1:
            continuity = CONTINUITY_C1;
            break;
        case 2:
            continuity = CONTINUITY_C2;
            break;
        default:
            continuity = CONTINUITY_C3;
            break;
    }
}

int
BSplineBasis::getNumberOfFunctions() const
{
    return BSplineKnotAlgorithms::getNumberOfPoles(degree, periodic, multiplicities);
}

int
BSplineBasis::getFirstKnotIndex() const
{
    return periodic ? 1 : BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities);
}

int
BSplineBasis::getLastKnotIndex() const
{
    return periodic ? knots.getLength() : BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities);
}

BOOLEAN
BSplineBasis::hasContinuityOrder(const int order) const
{
    if (order < 0) {
        throw IllegalArgumentException("BSplineBasis::hasContinuityOrder");
    }

    switch (continuity) {
        case CONTINUITY_CN:
            return TRUE;
        case CONTINUITY_C0:
        case CONTINUITY_G1:
            return order <= 0;
        case CONTINUITY_C1:
        case CONTINUITY_G2:
            return order <= 1;
        case CONTINUITY_C2:
            return order <= 2;
        case CONTINUITY_C3:
            return order <= 3 ||
                order <= degree -
                    BSplineKnotAlgorithms::getMaximumKnotMultiplicity(
                        multiplicities, multiplicities.getLower() + 1, multiplicities.getUpper() - 1);
        default:
            return FALSE;
    }
}

void
BSplineBasis::normalizeParameter(double& parameter) const
{
    if (!periodic) {
        return;
    }

    const double firstParameter = getFirstParameter();
    const double lastParameter = getLastParameter();

    // If the parameter is already within the valid range, no adjustment is needed.
    // Note: Strictly speaking, the parameter should be within [first, last), since for
    // periodic curves first and last parameters represent the same point.
    // However, we allow the case parameter == last to be valid as well just because
    // there is already a lot of code that relies on this particular behavior.
    if (parameter >= firstParameter && parameter <= lastParameter) {
        return;
    }

    const double period = lastParameter - firstParameter;

    // Shift by the exact number of full periods in one step - O(1) regardless of distance.
    const double numberOfPeriods = floor((parameter - firstParameter) / period);
    if (numberOfPeriods != 0.0) {
        parameter -= numberOfPeriods * period;
    }

    // One-step correction for floating-point residual overshoot after the bulk shift.
    if (parameter > lastParameter) {
        const double shiftedParameter = parameter - period;
        parameter =
            shiftedParameter == parameter ? Math::nextAfter(shiftedParameter, firstParameter) : shiftedParameter;
    } else if (parameter < firstParameter) {
        const double shiftedParameter = parameter + period;
        parameter =
            shiftedParameter == parameter ? Math::nextAfter(shiftedParameter, lastParameter) : shiftedParameter;
    }
}

void
BSplineBasis::locate(
    const double parameter, const double tolerance, int& firstIndex, int& lastIndex, const BOOLEAN withRepetition) const
{
    const RangedArray<double>& locatedKnots = withRepetition ? flatKnots : knots;
    const double firstValue = locatedKnots(1);
    const double lastValue = locatedKnots(locatedKnots.getLength());
    const double positiveTolerance = fabs(tolerance);

    if (fabs(parameter - firstValue) <= positiveTolerance) {
        firstIndex = lastIndex = 1;
    } else if (fabs(parameter - lastValue) <= positiveTolerance) {
        firstIndex = lastIndex = locatedKnots.getLength();
    } else if (parameter < firstValue) {
        lastIndex = 1;
        firstIndex = 0;
    } else if (parameter > lastValue) {
        firstIndex = locatedKnots.getLength();
        lastIndex = firstIndex + 1;
    } else {
        firstIndex = 1;
        BSplineKnotAlgorithms::findPosition(locatedKnots, parameter, firstIndex);
        firstIndex = Math::max(Math::min(firstIndex, locatedKnots.getUpper()), locatedKnots.getLower());
        while (firstIndex + 1 <= locatedKnots.getUpper() &&
            fabs(locatedKnots(firstIndex + 1) - parameter) <= positiveTolerance) {
            firstIndex++;
        }
        lastIndex = fabs(locatedKnots(firstIndex) - parameter) <= positiveTolerance ? firstIndex : firstIndex + 1;
    }
}

BOOLEAN
BSplineBasis::setKnot(const int index, const double value)
{
    const int numberOfKnots = knots.getLength();
    if (index < 1 || index > numberOfKnots) {
        throw IndexOutOfBoundsException("BSplineBasis::setKnot: Index and #knots mismatch");
    }
    const double epsilon = fabs(Math::ulp(value));
    if ((index > 1 && value <= knots(index - 1) + epsilon) ||
        (index < numberOfKnots && value >= knots(index + 1) - epsilon)) {
        throw InvalidBSplineException("BSplineBasis::setKnot: K out of range");
    }
    if (value == knots(index)) {
        return FALSE;
    }
    knots(index) = value;
    update();
    return TRUE;
}

void
BSplineBasis::setKnots(const RangedArray<double>& value)
{
    validate(value, multiplicities, degree);
    knots.copyValues(value);
    update();
}

void
BSplineBasis::setKnotRange(const RangedArray<double>& value)
{
    const int lower = value.getLower();
    const int upper = value.getUpper();
    if (lower < 1 || lower > knots.getLength() || upper < 1 || upper > knots.getLength()) {
        throw IndexOutOfBoundsException("BSplineBasis::setKnotRange: invalid array dimension");
    }
    if (lower > 1 && value(lower) - knots(lower - 1) <= Double::MIN_NORMAL) {
        throw InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
    }
    if (upper < knots.getLength() && knots(upper + 1) - value(upper) <= Double::MIN_NORMAL) {
        throw InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
    }
    int knotIndex;
    for (knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
        if (value(knotIndex) - value(knotIndex - 1) <= Double::MIN_NORMAL) {
            throw InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
        }
    }
    for (knotIndex = lower; knotIndex <= upper; knotIndex++) {
        knots(knotIndex) = value(knotIndex);
    }
    update();
}

void
BSplineBasis::checkKnotIndices(const int firstIndex, const int lastIndex) const
{
    const int lower = getFirstKnotIndex();
    const int upper = getLastKnotIndex();
    if (firstIndex < lower || firstIndex > upper || lastIndex < lower || lastIndex > upper) {
        throw IndexOutOfBoundsException("BSplineBasis: index of knot out of the domain");
    }
}

void
BSplineBasis::translate(const double delta)
{
    for (int knotIndex = knots.getLower(); knotIndex <= knots.getUpper(); knotIndex++) {
        knots(knotIndex) += delta;
    }
    update();
}

void
BSplineBasis::reverse()
{
    BSplineKnotAlgorithms::reverse(knots);
    BSplineKnotAlgorithms::reverse(multiplicities);
    update();
}

void
BSplineBasis::makePeriodic()
{
    const int firstKnotIndex = getFirstKnotIndex();
    const int lastKnotIndex = getLastKnotIndex();
    const int numberOfKnots = lastKnotIndex - firstKnotIndex + 1;

    RangedArray<double> newKnots(1, numberOfKnots);
    RangedArray<int> newMultiplicities(1, numberOfKnots);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        newKnots(knotIndex - firstKnotIndex + 1) = knots(knotIndex);
        newMultiplicities(knotIndex - firstKnotIndex + 1) = multiplicities(knotIndex);
    }
    newMultiplicities(1) = newMultiplicities(numberOfKnots) =
        Math::min(degree, Math::max(newMultiplicities(1), newMultiplicities(numberOfKnots)));
    if (BSplineKnotAlgorithms::getNumberOfPoles(degree, TRUE, newMultiplicities) == 0) {
        throw InvalidBSplineException("BSplineBasis::makePeriodic: too few knots for the degree");
    }
    assign(newKnots, newMultiplicities, degree, TRUE);
}

int
BSplineBasis::moveOrigin(const int knotIndex)
{
    if (!periodic) {
        throw NoSuchElementException("BSplineBasis::moveOrigin: it is not periodic");
    }

    const int firstKnotIndex = getFirstKnotIndex();
    const int lastKnotIndex = getLastKnotIndex();
    if (knotIndex < firstKnotIndex || knotIndex > lastKnotIndex) {
        throw IndexOutOfBoundsException("BSplineBasis::moveOrigin: Index out of range");
    }

    RangedArray<double> newKnots(1, knots.getLength());
    RangedArray<int> newMultiplicities(1, knots.getLength());
    const double period = knots(lastKnotIndex) - knots(firstKnotIndex);
    int newKnotIndex = 1;
    int oldKnotIndex;
    for (oldKnotIndex = knotIndex; oldKnotIndex <= lastKnotIndex; oldKnotIndex++) {
        newKnots(newKnotIndex) = knots(oldKnotIndex);
        newMultiplicities(newKnotIndex) = multiplicities(oldKnotIndex);
        newKnotIndex++;
    }
    int functionIndex = 1;
    for (oldKnotIndex = firstKnotIndex + 1; oldKnotIndex <= knotIndex; oldKnotIndex++) {
        newKnots(newKnotIndex) = knots(oldKnotIndex) + period;
        newMultiplicities(newKnotIndex) = multiplicities(oldKnotIndex);
        functionIndex += multiplicities(oldKnotIndex);
        newKnotIndex++;
    }
    assign(newKnots, newMultiplicities, degree, periodic);
    return functionIndex;
}
