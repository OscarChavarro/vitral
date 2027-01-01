#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"

#include <math.h>
#include <string.h>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Integer.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotSpacing.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineMultiplicityDistribution.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"
#include "vsdk/toolkit/mathCore/numerics/PeriodicParameter.h"

// True when the flat-knot span [K(index), K(index + 1)) has equal knots and therefore
// no polynomial piece.
static BOOLEAN
isEmptyFlatSpan(const RangedArray<double>& knots, const int index)
{
    return !(knots.getValue(index) < knots.getValue(index + 1));
}

// Select the nearest nonempty polynomial at a nonperiodic domain end.
static void
selectNonemptyEndSpan(
    const RangedArray<double>& knots, const int first, const int last, int& knotIndex, const double parameter)
{
    if (knotIndex < first || knotIndex >= last || !isEmptyFlatSpan(knots, knotIndex)) {
        return;
    }
    int left = knotIndex - 1;
    while (left >= first && isEmptyFlatSpan(knots, left)) {
        --left;
    }
    int right = knotIndex + 1;
    while (right < last && isEmptyFlatSpan(knots, right)) {
        ++right;
    }
    const BOOLEAN hasLeft = left >= first;
    const BOOLEAN hasRight = right < last;
    if (hasLeft && (parameter >= knots.getValue(knotIndex) || !hasRight)) {
        knotIndex = left;
    } else if (hasRight) {
        knotIndex = right;
    }
}

/** Corrects tolerance-based location to the actual flat-knot span. */
static void
locateFlatSpan(const RangedArray<double>& knots, const int first, int& knotIndex, const double parameter)
{
    while (knotIndex > first && parameter < knots.getValue(knotIndex)) {
        --knotIndex;
    }
}

// Parameters of the turns of a periodic curve. They are compared after the rounding of the change of turn.
class PeriodicSeam {
private:
    const BOOLEAN periodic;
    const double firstKnot;
    const double lastKnot;
    const double period;

    // Not implemented
    PeriodicSeam& operator=(const PeriodicSeam& other);

public:
    PeriodicSeam(const BOOLEAN periodic, const double firstKnot, const double lastKnot)
        : periodic(periodic), firstKnot(firstKnot), lastKnot(lastKnot), period(periodic ? lastKnot - firstKnot : 0.0)
    {}

    double getPeriod() const { return period; }

    // Adding the period to the first knot can round away from the last knot.
    double getShifted(const double knot, const double shift) const
    {
        return periodic && shift == period && knot == firstKnot ? lastKnot : knot + shift;
    }

    double getTurn(const double parameter) const;

    // A periodic parameter cannot be told from another one that rounds to the same value
    // after a one-period shift; such a break coincides with the range end.
    BOOLEAN isSame(const double parameter, const double endParameter) const
    {
        if (parameter == endParameter) {
            return TRUE;
        }
        const double sign = endParameter < 0.0 ? -period : period;
        return periodic && parameter + sign == endParameter + sign;
    }
};

double
PeriodicSeam::getTurn(const double parameter) const
{
    if (!periodic || (parameter >= firstKnot && parameter < lastKnot)) {
        return 0.0;
    }
    const double turnNumber = floor((parameter - firstKnot) / period);
    if (!Cpp98Support::isFinite(turnNumber) || turnNumber + 1 == turnNumber) {
        throw IndexOutOfBoundsException("BSplineKnotAlgorithms::getIntervals: invalid period index");
    }
    // Compare in the output parameter space at rounded seams.
    if (getShifted(firstKnot, turnNumber * period) > parameter) {
        return turnNumber - 1;
    }
    return getShifted(firstKnot, (turnNumber + 1) * period) <= parameter ? turnNumber + 1 : turnNumber;
}

// Stores one more boundary if there is an array for them, and counts it.
/// BORROW: `intervals`: valid during the call; never deleted here.
static void
appendBoundary(RangedArray<double>* intervals, size_t& count, const double parameter)
{
    if (intervals != NULL) {
        if (!(count < intervals->size())) {
            throw IllegalArgumentException("BSplineKnotAlgorithms::getIntervals: insufficient output capacity");
        }
        intervals->changeAt(count) = parameter;
    }
    ++count;
}

// array of flat knots for bezier curve of maximum 25 degree
static const double BEZIER_FLAT_KNOTS[52] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

void
BSplineKnotAlgorithms::findPosition(const RangedArray<double>& array, const double value, int& position)
{
    // replaced by simple dichotomy (RLE)
    if (array.getFirst() > value) {
        position = array.getLower() - 1;
        return;
    } else if (array.getLast() < value) {
        position = array.getUpper() + 1;
        return;
    }

    position = array.getLower();
    if (array.getLength() <= 1) {
        return;
    }

    int upper = array.getUpper();
    while (upper - position != 1) {
        const int middle = (upper + position) / 2;
        if (array.getValue(middle) < value) {
            position = middle;
        } else {
            upper = middle;
        }
    }
}

int
BSplineKnotAlgorithms::getFirstUKnotIndex(const int degree, const RangedArray<int>& multiplicities)
{
    int index = multiplicities.getLower();
    int multiplicitySum = multiplicities(index);

    while (multiplicitySum <= degree) {
        index++;
        multiplicitySum += multiplicities(index);
    }
    return index;
}

int
BSplineKnotAlgorithms::getLastUKnotIndex(const int degree, const RangedArray<int>& multiplicities)
{
    int index = multiplicities.getUpper();
    int multiplicitySum = multiplicities(index);

    while (multiplicitySum <= degree) {
        index--;
        multiplicitySum += multiplicities.getValue(index);
    }
    return index;
}

void
BSplineKnotAlgorithms::locateParameter(const int, // degree,
    const RangedArray<double>& knots,
    const RangedArray<int>&, // multiplicities,
    const double parameter, const BOOLEAN isPeriodic, const int firstKnotIndex, const int lastKnotIndex, int& knotIndex,
    double& newParameter)
{
    double firstParameter = 0;
    double lastParameter = 1;
    if (isPeriodic) {
        firstParameter = knots(knots.getLower());
        lastParameter = knots(knots.getUpper());
    }
    BSplineKnotAlgorithms::locateParameter(knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex,
        newParameter, firstParameter, lastParameter);
    locateFlatSpan(knots, Math::min(firstKnotIndex, lastKnotIndex), knotIndex, newParameter);
}

void
BSplineKnotAlgorithms::locateParameter(const int degree, const RangedArray<double>& knots, const double parameter,
    const BOOLEAN isPeriodic, const int firstKnotIndex, const int lastKnotIndex, int& knotIndex, double& newParameter)
{
    if (isPeriodic) {
        BSplineKnotAlgorithms::locateParameter(knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex,
            newParameter, knots(knots.getLower() + degree), knots(knots.getUpper() - degree));
    } else {
        BSplineKnotAlgorithms::locateParameter(
            knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex, newParameter, 0., 1.);
    }

    locateFlatSpan(knots, Math::min(firstKnotIndex, lastKnotIndex), knotIndex, newParameter);
}

void
BSplineKnotAlgorithms::locateParameter(const RangedArray<double>& knots, const double parameter,
    const BOOLEAN isPeriodic, const int firstKnotIndex, const int lastKnotIndex, int& knotIndex, double& newParameter,
    const double firstParameter, const double lastParameter)
{
    /*
  Let knots are distributed as follows (the array is sorted in ascending order):

      K1, K1,..., K1, K1, K2, K2,..., K2, K2,..., Kn, Kn,..., Kn
           M1 times             M2 times             Mn times

  getNumberOfKnots = sum(M1+M2+...+Mn)
  If U <= K1 then knotIndex should be equal to M1.
  If U >= Kn then knotIndex should be equal to getNumberOfKnots-Mn-1.
  If Ki <= U < K(i+1) then knotIndex should be equal to sum (M1+M2+...+Mi).
  */

    int firstIndex;
    int lastIndex;
    if (firstKnotIndex < lastKnotIndex) {
        firstIndex = firstKnotIndex;
        lastIndex = lastKnotIndex;
    } else {
        firstIndex = lastKnotIndex;
        lastIndex = firstKnotIndex;
    }
    int lastSpan = lastIndex - 1;
    newParameter = parameter;
    if (isPeriodic && (newParameter < firstParameter || newParameter > lastParameter)) {
        newParameter = PeriodicParameter::getInPeriod(newParameter, firstParameter, lastParameter);
    }

    BSplineKnotAlgorithms::findPosition(knots, newParameter, knotIndex);

    double distance;
    const int lowerIndex = knots.getLower();
    const int upperIndex = knots.getUpper();

    const double epsilon = Math::ulp(Math::min(fabs(knots(upperIndex)), fabs(parameter)));

    const double* knotArray = &knots(lowerIndex);
    knotArray -= lowerIndex;
    if (knotIndex < knots.getUpper()) {
        distance = newParameter - knotArray[knotIndex + 1];
        if (distance < 0) {
            distance = -distance;
        }
        // <= to be coherent with Segment where eps corresponds to a bit of error.
        if (distance <= epsilon) {
            knotIndex++;
        }
    }
    if (knotIndex < firstIndex) {
        knotIndex = firstIndex;
    }
    if (knotIndex > lastSpan) {
        knotIndex = lastSpan;
    }

    if (knotIndex != lastSpan) {
        double spanStart = knotArray[knotIndex];
        double spanEnd = knotArray[knotIndex + 1];
        distance = spanEnd - spanStart;
        if (distance < 0) {
            distance = -distance;
        }

        while (distance <= epsilon) {
            knotIndex++;

            if (knotIndex >= knots.getUpper()) {
                break;
            }

            spanStart = spanEnd;
            spanEnd = knotArray[knotIndex + 1];
            distance = spanEnd - spanStart;
            if (distance < 0) {
                distance = -distance;
            }
        }
    }
}

void
BSplineKnotAlgorithms::locateParameter(const int degree, const RangedArray<double>& knots,
    const RangedArray<int>* multiplicities, const double parameter, const BOOLEAN periodic, int& knotIndex,
    double& newParameter)
{
    int firstIndex;
    int lastIndex;
    if (multiplicities) {
        if (periodic) {
            firstIndex = knots.getLower();
            lastIndex = knots.getUpper();
        } else {
            firstIndex = getFirstUKnotIndex(degree, *multiplicities);
            lastIndex = getLastUKnotIndex(degree, *multiplicities);
        }
    } else {
        firstIndex = knots.getLower() + degree;
        lastIndex = knots.getUpper() - degree;
    }
    // Nonperiodic flat knots continue the curve outside its domain on the first or last
    // nonempty domain span. A reversed domain (fewer poles than the order) keeps the plain
    // location.
    const BOOLEAN isFlat = multiplicities == NULL;
    const BOOLEAN isBounded = !periodic && firstIndex < lastIndex;
    const BOOLEAN isEndSpans = isFlat && isBounded;
    // A hint can select the derivative side at a seam. The last nonperiodic knot ends a span.
    const int lastHint = isBounded ? lastIndex - 1 : lastIndex;
    if (knotIndex < firstIndex || knotIndex > lastHint ||
        (isFlat && knotIndex < knots.getUpper() && isEmptyFlatSpan(knots, knotIndex))) {
        BSplineKnotAlgorithms::locateParameter(knots, parameter, periodic, firstIndex, lastIndex, knotIndex,
            newParameter, knots(firstIndex), knots(lastIndex));
        if (isEndSpans) {
            // The tolerance scan over equal knots may pass the last domain span.
            knotIndex = Math::min(knotIndex, lastIndex - 1);
        }
    } else {
        newParameter = parameter;
    }

    if (isFlat) {
        locateFlatSpan(knots, firstIndex, knotIndex, newParameter);
        if (isEndSpans) {
            selectNonemptyEndSpan(knots, firstIndex, lastIndex, knotIndex, newParameter);
        }
    }
}

int
BSplineKnotAlgorithms::getMaximumKnotMultiplicity(
    const RangedArray<int>& multiplicities, const int firstKnotIndex, const int lastKnotIndex)
{
    int maximumMultiplicity = multiplicities(firstKnotIndex);
    for (int index = firstKnotIndex + 1; index <= lastKnotIndex; ++index) {
        maximumMultiplicity = Math::max(maximumMultiplicity, multiplicities(index));
    }
    return maximumMultiplicity;
}

int
BSplineKnotAlgorithms::getNumberOfPoles(
    const int degree, const BOOLEAN periodic, const RangedArray<int>& multiplicities)
{
    const int lower = multiplicities.getLower();
    const int upper = multiplicities.getUpper();
    const int* multiplicityArray = &multiplicities(lower);
    const int firstMultiplicity = multiplicityArray[0];
    const int lastMultiplicity = multiplicityArray[upper - lower];
    if (firstMultiplicity <= 0) {
        return 0;
    }
    if (lastMultiplicity <= 0) {
        return 0;
    }
    int multiplicitySum;
    if (periodic) {
        if (firstMultiplicity > degree) {
            return 0;
        }
        if (lastMultiplicity > degree) {
            return 0;
        }
        if (firstMultiplicity != lastMultiplicity) {
            return 0;
        }
        multiplicitySum = firstMultiplicity;
    } else {
        const int order = degree + 1;
        if (firstMultiplicity > order) {
            return 0;
        }
        if (lastMultiplicity > order) {
            return 0;
        }
        multiplicitySum = firstMultiplicity + lastMultiplicity - order;
    }

    for (int offset = 1; offset < upper - lower; offset++) {
        if (multiplicityArray[offset] <= 0) {
            return 0;
        }
        if (multiplicityArray[offset] > degree) {
            return 0;
        }
        multiplicitySum += multiplicityArray[offset];
    }
    // the sequence of knots of a periodic curve takes the ones that it needs outside of the period from only one more
    if (periodic && multiplicitySum + firstMultiplicity <= degree) {
        return 0;
    }
    return multiplicitySum;
}

int
BSplineKnotAlgorithms::getKnotSequenceLength(
    const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic)
{
    int length = 0;
    int lower = multiplicities.getLower();
    int upper = multiplicities.getUpper();
    const int* multiplicityArray = &multiplicities(lower);
    multiplicityArray -= lower;

    for (int knotIndex = lower; knotIndex <= upper; knotIndex++) {
        length += multiplicityArray[knotIndex];
    }
    if (periodic) {
        length += 2 * (degree + 1 - multiplicityArray[lower]);
    }
    return length;
}

void
BSplineKnotAlgorithms::computeKnotSequence(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    RangedArray<double>& knotSequence, const BOOLEAN periodic)
{
    BSplineKnotAlgorithms::computeKnotSequence(knots, multiplicities, 0, periodic, knotSequence);
}

void
BSplineKnotAlgorithms::computeKnotSequence(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const int degree, const BOOLEAN periodic, RangedArray<double>& knotSequence)
{
    int lowerMultiplicityIndex = multiplicities.getLower();
    const int* multiplicityArray = &multiplicities(lowerMultiplicityIndex);
    multiplicityArray -= lowerMultiplicityIndex;
    int lowerKnotIndex = knots.getLower();
    int upperKnotIndex = knots.getUpper();
    const double* knotArray = &knots(lowerKnotIndex);
    knotArray -= lowerKnotIndex;
    int numberOfExtraKnots = degree + 1 - multiplicityArray[lowerMultiplicityIndex]; // for periodic
    int periodicKnotIndex;
    int sequenceEnd = periodic ? numberOfExtraKnots + 1 : 1;

    for (int knotIndex = lowerKnotIndex; knotIndex <= upperKnotIndex; knotIndex++) {
        int multiplicity = multiplicityArray[knotIndex];
        double knot = knotArray[knotIndex];

        for (int repetition = 1; repetition <= multiplicity; repetition++) {
            knotSequence(sequenceEnd) = knot;
            sequenceEnd++;
        }
    }
    if (periodic) {
        double period = knotArray[upperKnotIndex] - knotArray[lowerKnotIndex];
        int repetition = 1;
        periodicKnotIndex = upperKnotIndex - 1;

        int sequenceIndex;
        for (sequenceIndex = numberOfExtraKnots; sequenceIndex >= 1; sequenceIndex--) {
            knotSequence(sequenceIndex) = knotArray[periodicKnotIndex] - period;
            repetition++;
            if (repetition > multiplicityArray[periodicKnotIndex]) {
                periodicKnotIndex--;
                repetition = 1;
            }
        }
        repetition = 1;
        periodicKnotIndex = lowerKnotIndex + 1;

        for (sequenceIndex = sequenceEnd; sequenceIndex <= knotSequence.getUpper(); sequenceIndex++) {
            knotSequence(sequenceIndex) = knotArray[periodicKnotIndex] + period;
            repetition++;
            if (repetition > multiplicityArray[periodicKnotIndex]) {
                periodicKnotIndex++;
                repetition = 1;
            }
        }
    }
}

void
BSplineKnotAlgorithms::computeKnots(
    const RangedArray<double>& knotSequence, RangedArray<double>& knots, RangedArray<int>& multiplicity, const BOOLEAN)
{
    double knot = knotSequence(1);
    int knotIndex = 1;
    knots(knotIndex) = knot;
    multiplicity(knotIndex) = 1;

    for (int sequenceIndex = 2; sequenceIndex <= knotSequence.getLength(); sequenceIndex++) {
        // test on strict equality on nodes
        if (knotSequence(sequenceIndex) != knot) {
            knot = knotSequence(sequenceIndex);
            knotIndex++;
            knots(knotIndex) = knot;
            multiplicity(knotIndex) = 1;
        } else {
            multiplicity(knotIndex)++;
        }
    }
}

BSplineKnotSpacing
BSplineKnotAlgorithms::getKnotSpacing(
    const RangedArray<double>& knots, const int firstKnotIndex, const int lastKnotIndex)
{
    if (firstKnotIndex + 1 > knots.getUpper()) {
        return KNOT_SPACING_UNIFORM;
    }

    double spanStart = fabs(knots(firstKnotIndex));
    double spanEnd = fabs(knots(firstKnotIndex + 1));
    double previousLength = fabs(spanEnd - spanStart);
    double epsilon = Math::ulp(spanStart) + Math::ulp(spanEnd) + Math::ulp(previousLength);

    for (int knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
        spanStart = fabs(knots(knotIndex));
        spanEnd = fabs(knots(knotIndex + 1));
        const double length = fabs(spanEnd - spanStart);

        if (fabs(length - previousLength) > epsilon) {
            return KNOT_SPACING_NON_UNIFORM;
        }

        previousLength = length;
        epsilon = Math::ulp(spanStart) + Math::ulp(spanEnd) + Math::ulp(previousLength);
    }

    return KNOT_SPACING_UNIFORM;
}

BSplineMultiplicityDistribution
BSplineKnotAlgorithms::getMultiplicityDistribution(
    const RangedArray<int>& multiplicities, const int firstKnotIndex, const int lastKnotIndex)
{
    const int firstIndex = Math::min(firstKnotIndex, lastKnotIndex);
    const int lastIndex = Math::max(firstKnotIndex, lastKnotIndex);

    if (firstIndex + 1 > multiplicities.getUpper()) {
        return MULTIPLICITY_DISTRIBUTION_CONSTANT;
    }

    const int firstMultiplicity = multiplicities(firstIndex);
    BSplineMultiplicityDistribution distribution = MULTIPLICITY_DISTRIBUTION_CONSTANT;
    int multiplicity = multiplicities(firstIndex + 1);

    for (int knotIndex = firstIndex + 1;
         knotIndex <= lastIndex && distribution != MULTIPLICITY_DISTRIBUTION_NON_CONSTANT; knotIndex++) {
        if (knotIndex == firstIndex + 1) {
            if (multiplicity != firstMultiplicity) {
                distribution = MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT;
            }
        } else if (knotIndex == lastIndex) {
            if (distribution == MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT) {
                if (firstMultiplicity != multiplicities(knotIndex)) {
                    distribution = MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                }
            } else {
                if (multiplicity != multiplicities(knotIndex)) {
                    distribution = MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                }
            }
        } else {
            if (multiplicity != multiplicities(knotIndex)) {
                distribution = MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
            }
            multiplicity = multiplicities(knotIndex);
        }
    }

    return distribution;
}

void
BSplineKnotAlgorithms::analyzeKnots(const int degree, const BOOLEAN periodic, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, BSplineKnotDistribution& knotDistribution, int& maximumMultiplicity)
{
    knotDistribution = KNOT_DISTRIBUTION_NON_UNIFORM;

    BSplineKnotSpacing knotSpacing = BSplineKnotAlgorithms::getKnotSpacing(knots, 1, knots.getLength());

    if (knotSpacing == KNOT_SPACING_UNIFORM) {
        BSplineMultiplicityDistribution multiplicityDistribution =
            BSplineKnotAlgorithms::getMultiplicityDistribution(multiplicities, 1, multiplicities.getLength());
        switch (multiplicityDistribution) {
            case MULTIPLICITY_DISTRIBUTION_NON_CONSTANT:
                break;
            case MULTIPLICITY_DISTRIBUTION_CONSTANT:
                if (knots.getLength() == 2) {
                    knotDistribution = KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                } else {
                    if (multiplicities(1) == 1) {
                        knotDistribution = KNOT_DISTRIBUTION_UNIFORM;
                    }
                }
                break;
            case MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT:
                if (multiplicities(1) == degree + 1) {
                    double innerMultiplicity = multiplicities(2);
                    if (innerMultiplicity == degree) {
                        knotDistribution = KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                    } else if (innerMultiplicity == 1) {
                        knotDistribution = KNOT_DISTRIBUTION_QUASI_UNIFORM;
                    }
                }
                break;
        }
    }

    int firstKnotIndex =
        periodic ? knots.getLower() : BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities);
    int lastKnotIndex = periodic ? knots.getUpper() : BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities);
    maximumMultiplicity = 0;
    if (lastKnotIndex - firstKnotIndex != 1) {
        for (int knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
            int multiplicity = multiplicities(knotIndex);
            maximumMultiplicity = Math::max(maximumMultiplicity, multiplicity);
        }
    }
}

void
BSplineKnotAlgorithms::reparametrize(const double startParameter, const double endParameter, RangedArray<double>& knots)
{
    int lower = knots.getLower();
    int upper = knots.getUpper();
    double firstParameter = Math::min(startParameter, endParameter);
    double lastParameter = Math::max(startParameter, endParameter);
    double newLength = lastParameter - firstParameter;
    BSplineKnotSpacing knotSpacing = BSplineKnotAlgorithms::getKnotSpacing(knots, lower, upper);
    if (knotSpacing == KNOT_SPACING_UNIFORM) {
        double knotStep = newLength / (upper - lower);
        knots(lower) = firstParameter;

        for (int knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
            knots(knotIndex) = knots(knotIndex - 1) + knotStep;
        }
    } else {
        double previousKnot = knots(lower);
        double oldLength = knots(upper) - knots(lower);
        knots(lower) = firstParameter;

        for (int knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
            double knot = knots(knotIndex);
            double ratio = (knot - previousKnot) / oldLength;
            knots(knotIndex) = knots(knotIndex - 1) + (newLength * ratio);

            // for CheckCurveData
            double epsilon = Math::ulp(fabs(knots(knotIndex - 1)));
            if (knots(knotIndex) - knots(knotIndex - 1) <= epsilon) {
                knots(knotIndex) = Math::nextAfter(knots(knotIndex - 1) + epsilon, Double::MAX_VALUE);
            }

            previousKnot = knot;
        }
    }
}

void
BSplineKnotAlgorithms::reverse(RangedArray<double>& knots)
{
    int firstIndex = knots.getLower();
    int lastIndex = knots.getUpper();
    double previousFirstKnot = knots(firstIndex);
    double previousLastKnot = knots(lastIndex);
    double newFirstKnot = previousFirstKnot;
    double newLastKnot = previousLastKnot;
    firstIndex++;
    lastIndex--;

    while (firstIndex <= lastIndex) {
        newFirstKnot += previousLastKnot - knots(lastIndex);
        newLastKnot -= knots(firstIndex) - previousFirstKnot;
        previousFirstKnot = knots(firstIndex);
        previousLastKnot = knots(lastIndex);
        knots(firstIndex) = newFirstKnot;
        knots(lastIndex) = newLastKnot;
        firstIndex++;
        lastIndex--;
    }
}

void
BSplineKnotAlgorithms::reverse(RangedArray<int>& multiplicities)
{
    int firstIndex = multiplicities.getLower();
    int lastIndex = multiplicities.getUpper();
    for (; firstIndex < lastIndex; firstIndex++, lastIndex--) {
        const int multiplicity = multiplicities(firstIndex);
        multiplicities(firstIndex) = multiplicities(lastIndex);
        multiplicities(lastIndex) = multiplicity;
    }
}

void
BSplineKnotAlgorithms::buildKnots(const int degree, const int index, const BOOLEAN periodic,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& localKnots)
{
    if (multiplicities == NULL) {
        if (degree > 0) {
            memcpy(&localKnots, &knots.getValue(index - degree + 1), (size_t)(2 * degree) * sizeof(double));
        }
        return;
    }

    double* const localKnotArray = &localKnots;
    const int lastLowerPosition = degree - 1;
    const int lowerIndex = multiplicities->getLower();
    const int upperIndex = multiplicities->getUpper();
    double period = 0;
    int lowerKnotIndex = index;
    int lowerRepetition = 0;
    int upperKnotIndex = index + 1;
    int upperRepetition = 0;
    double lowerOffset = 0.;
    double upperOffset = 0.;
    BOOLEAN hasLowerKnot = TRUE;
    BOOLEAN hasUpperKnot = TRUE;
    if (periodic) {
        period = knots.getLast() - knots.getFirst();
        if (upperKnotIndex > upperIndex) {
            upperKnotIndex = lowerIndex + 1;
            upperOffset = period;
        }
    }
    // Find the knots around index

    for (int step = 0; step < degree; step++) {
        if (hasLowerKnot) {
            lowerRepetition++;
            if (lowerRepetition > multiplicities->getValue(lowerKnotIndex)) {
                lowerRepetition = 1;
                lowerKnotIndex--;
                hasLowerKnot = (lowerKnotIndex >= lowerIndex);
                if (periodic && !hasLowerKnot) {
                    lowerKnotIndex = upperIndex - 1;
                    lowerOffset = period;
                    hasLowerKnot = TRUE;
                }
            }
            if (hasLowerKnot) {
                localKnotArray[lastLowerPosition - step] = knots.getValue(lowerKnotIndex) - lowerOffset;
            }
        }
        if (hasUpperKnot) {
            upperRepetition++;
            if (upperRepetition > multiplicities->getValue(upperKnotIndex)) {
                upperRepetition = 1;
                upperKnotIndex++;
                hasUpperKnot = (upperKnotIndex <= upperIndex);
                if (periodic && !hasUpperKnot) {
                    upperKnotIndex = lowerIndex + 1;
                    upperOffset = period;
                    hasUpperKnot = TRUE;
                }
            }
            if (hasUpperKnot) {
                localKnotArray[degree + step] = knots.getValue(upperKnotIndex) + upperOffset;
            }
        }
    }
}

int
BSplineKnotAlgorithms::getPoleIndex(
    const int degree, const int index, const BOOLEAN periodic, const RangedArray<int>& multiplicities)
{
    int poleIndex = 0;

    for (int knotIndex = multiplicities.getLower(); knotIndex <= index; knotIndex++) {
        poleIndex += multiplicities(knotIndex);
    }
    if (periodic) {
        poleIndex -= multiplicities(multiplicities.getLower());
    } else {
        poleIndex -= degree + 1;
    }

    return poleIndex;
}

void
BSplineKnotAlgorithms::buildSchoenbergPoints(
    const int degree, const RangedArray<double>& flatKnots, RangedArray<double>& parameters)
{
    double inverse = 1.0e0 / (double)degree;

    for (int parameterIndex = parameters.getLower(); parameterIndex <= parameters.getUpper(); parameterIndex++) {
        parameters(parameterIndex) = 0.0e0;

        for (int knotOffset = 1; knotOffset <= degree; knotOffset++) {
            parameters(parameterIndex) += flatKnots(knotOffset + parameterIndex);
        }
        parameters(parameterIndex) *= inverse;
    }
}

int
BSplineKnotAlgorithms::getIntervals(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    int degree, BOOLEAN isPeriodic, int continuity, double firstParameter, double lastParameter, double tolerance,
    RangedArray<double>* intervals)
{
    if (intervals != NULL && intervals->isEmpty()) {
        const int count = getIntervals(
            knots, multiplicities, degree, isPeriodic, continuity, firstParameter, lastParameter, tolerance, NULL);
        intervals->resize(1, count + 1, FALSE);
    }

    // Domain end knots are implicit. A periodic seam belongs to the next turn.
    const size_t firstKnot =
        isPeriodic ? 0 : (size_t)(getFirstUKnotIndex(degree, multiplicities) - multiplicities.getLower());
    const size_t lastKnot = isPeriodic
        ? knots.size() - 1
        : (size_t)(getLastUKnotIndex(degree, multiplicities) - multiplicities.getLower());
    const int maximumMultiplicity = degree - continuity;
    RangedArray<double> breaksStorage(lastKnot - firstKnot);
    double* const breaks = breaksStorage.getData();
    size_t numberOfBreaks = 0;
    for (size_t knotIndex = isPeriodic ? 0 : firstKnot + 1; knotIndex < lastKnot; ++knotIndex) {
        if (knotIndex == 0 || multiplicities.at(knotIndex) > maximumMultiplicity) {
            breaks[numberOfBreaks++] = knots.at(knotIndex);
        }
    }

    const PeriodicSeam seam(isPeriodic, knots.getFirst(), knots.getLast());
    const double period = seam.getPeriod();
    const double firstTurn = seam.getTurn(firstParameter);
    const double lastTurn = seam.getTurn(lastParameter);
    // Callers allocate one more boundary than the number of intervals using signed bounds.
    if ((lastTurn - firstTurn + 1) * (double)numberOfBreaks + 2 >
        (double)(Integer::MAX_VALUE)) {
        throw IndexOutOfBoundsException("BSplineKnotAlgorithms::getIntervals: too many interval boundaries");
    }

    size_t count = 0;
    // Break images are increasing but may coincide after rounding; keep strictly increasing ones.
    // The tolerance removes the first break near first and, unless last is a break,
    // the last break near last.
    appendBoundary(intervals, count, firstParameter);
    double previousParameter = firstParameter;
    BOOLEAN isFirstBreak = TRUE;
    BOOLEAN startsOnBreak = FALSE;
    BOOLEAN endsOnBreak = FALSE;
    for (double turnIndex = firstTurn; turnIndex <= lastTurn && !endsOnBreak; turnIndex += 1.0) {
        const double turnShift = turnIndex * period;
        for (size_t breakIndex = 0; breakIndex < numberOfBreaks; ++breakIndex) {
            const double breakParameter = seam.getShifted(breaks[breakIndex], turnShift);
            if (breakParameter <= previousParameter || (count == 1 && seam.isSame(breakParameter, firstParameter))) {
                startsOnBreak = startsOnBreak || seam.isSame(breakParameter, firstParameter);
                continue;
            }
            if (breakParameter >= lastParameter || seam.isSame(breakParameter, lastParameter)) {
                endsOnBreak = seam.isSame(breakParameter, lastParameter);
                break;
            }
            if (isFirstBreak) {
                isFirstBreak = FALSE;
                if (breakParameter - firstParameter < tolerance) {
                    continue;
                }
            }
            appendBoundary(intervals, count, breakParameter);
            previousParameter = breakParameter;
        }
    }
    if (firstParameter == lastParameter &&
        (startsOnBreak || firstParameter == knots.at(firstKnot) || firstParameter == knots.at(lastKnot))) {
        return 0;
    }
    if (!endsOnBreak && count > 1 && lastParameter - previousParameter < tolerance) {
        --count;
    }
    appendBoundary(intervals, count, lastParameter);
    return (int)(count - 1);
}

const double&
BSplineKnotAlgorithms::getFlatBezierKnots(const int degree)
{
    if (degree < 1 || degree > PolynomialAlgorithms::MAXIMUM_DEGREE || PolynomialAlgorithms::MAXIMUM_DEGREE != 25) {
        throw IndexOutOfBoundsException("Bezier curve degree greater than maximal supported");
    }

    return BEZIER_FLAT_KNOTS[25 - degree];
}

void
BSplineKnotAlgorithms::mergeBSplineKnots(const double tolerance, const double startValue, const double endValue,
    const int firstDegree, const RangedArray<double>& firstKnots, const RangedArray<int>& firstMultiplicities,
    const int secondDegree, const RangedArray<double>& secondKnots, const RangedArray<int>& secondMultiplicities,
    int& numberOfPoles, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities)
{
    int continuity;
    int degree;
    int numberOfKnots;
    if (startValue < endValue - tolerance) {
        RangedArray<double> scaledFirstKnots(1, firstKnots.getLength());
        RangedArray<double> scaledSecondKnots(1, secondKnots.getLength());
        degree = firstDegree + secondDegree;
        int index = 1;

        int knotIndex;
        for (knotIndex = firstKnots.getLower(); knotIndex <= firstKnots.getUpper(); knotIndex++) {
            scaledFirstKnots(index) = firstKnots(knotIndex);
            index += 1;
        }
        index = 1;

        for (knotIndex = secondKnots.getLower(); knotIndex <= secondKnots.getUpper(); knotIndex++) {
            scaledSecondKnots(index) = secondKnots(knotIndex);
            index += 1;
        }
        BSplineKnotAlgorithms::reparametrize(startValue, endValue, scaledFirstKnots);

        BSplineKnotAlgorithms::reparametrize(startValue, endValue, scaledSecondKnots);
        numberOfKnots = 0;
        int secondIndex = 1;

        int firstIndex;
        for (firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {

            while (secondIndex <= scaledSecondKnots.getLength() &&
                scaledSecondKnots(secondIndex) <= scaledFirstKnots(firstIndex) - tolerance) {
                secondIndex += 1;
                numberOfKnots += 1;
            }

            while (secondIndex <= scaledSecondKnots.getLength() &&
                scaledSecondKnots(secondIndex) <= scaledFirstKnots(firstIndex) + tolerance) {
                secondIndex += 1;
            }
            numberOfKnots += 1;
        }
        RangedArray<double> knotStorage(1, numberOfKnots);
        newKnots.move(knotStorage);
        RangedArray<int> multiplicityStorage(1, numberOfKnots);
        newMultiplicities.move(multiplicityStorage);
        numberOfKnots = 1;
        secondIndex = 1;

        for (firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {

            while (secondIndex <= scaledSecondKnots.getLength() &&
                scaledSecondKnots(secondIndex) <= scaledFirstKnots(firstIndex) - tolerance) {
                newKnots(numberOfKnots) = scaledSecondKnots(secondIndex);
                newMultiplicities(numberOfKnots) = secondMultiplicities(secondIndex) + firstDegree;
                secondIndex += 1;
                numberOfKnots += 1;
            }
            int isMultiplicitySet = 0;

            while (secondIndex <= scaledSecondKnots.getLength() &&
                scaledSecondKnots(secondIndex) <= scaledFirstKnots(firstIndex) + tolerance) {
                continuity = Math::min(
                    firstDegree - firstMultiplicities(firstIndex), secondDegree - secondMultiplicities(secondIndex));
                isMultiplicitySet = 1;
                newMultiplicities(numberOfKnots) = degree - continuity;
                secondIndex += 1;
            }

            newKnots(numberOfKnots) = scaledFirstKnots(firstIndex);
            if (!isMultiplicitySet) {
                newMultiplicities(numberOfKnots) = firstMultiplicities(firstIndex) + secondDegree;
            }
            numberOfKnots += 1;
        }
        numberOfKnots -= 1;
        newMultiplicities(1) = degree + 1;
        newMultiplicities(numberOfKnots) = degree + 1;
        index = 0;

        for (knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
            index += newMultiplicities.getValue(knotIndex);
        }
        numberOfPoles = index - degree - 1;
    } else {
        degree = firstDegree + secondDegree;
        numberOfKnots = 2;
        RangedArray<double> knotStorage(1, numberOfKnots);
        newKnots.move(knotStorage);
        newKnots(1) = startValue;
        newKnots(numberOfKnots) = endValue;

        RangedArray<int> multiplicityStorage(1, numberOfKnots);
        newMultiplicities.move(multiplicityStorage);
        newMultiplicities(1) = degree + 1;
        newMultiplicities(numberOfKnots) = degree + 1;
        numberOfPoles = BSplineKnotAlgorithms::getNumberOfPoles(degree, FALSE, newMultiplicities);
    }
}
