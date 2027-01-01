#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"

#include <cmath>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

namespace {
// Result sizes and the deferred periodic insertion from one traversal.
class KnotInsertionCounts {
private:
    int numberOfPoles; // Number of result poles.
    int numberOfKnots; // Number of distinct result knots.
    int firstMultiplicity; // Deferred multiplicity increase at the periodic seam.

public:
    KnotInsertionCounts() = default;

    constexpr KnotInsertionCounts(int numberOfPoles, int numberOfKnots, int firstMultiplicity)
        : numberOfPoles(numberOfPoles), numberOfKnots(numberOfKnots), firstMultiplicity(firstMultiplicity)
    {}

    int getNumberOfPoles() const { return numberOfPoles; }

    int& changeNumberOfPoles() { return numberOfPoles; }

    int getNumberOfKnots() const { return numberOfKnots; }

    int& changeNumberOfKnots() { return numberOfKnots; }

    int getFirstMultiplicity() const { return firstMultiplicity; }

    void setFirstMultiplicity(int value) { firstMultiplicity = value; }
};

// Sizing and insertion must group the same knots. Compare each request with the first
// knot in its group because equality within a tolerance is not transitive.
template <class Insert>
KnotInsertionCounts
traverseKnotInsertions(const int degree, const bool periodic, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
    const RangedArray<int>* insertedMultiplicities, const double tolerance, const bool addMultiplicities,
    const Insert& insert)
{
    KnotInsertionCounts counts = {
        BSplineKnotAlgorithms::getNumberOfPoles(degree, periodic, multiplicities), knots.getLength(), 0};
    int oldKnotIndex = knots.getLower() - 1;
    double lastKnot = 0.0;
    int lastMultiplicity = 0;
    bool hasLastKnot = false;
    bool isOldKnot = false;
    const auto getRequestedMultiplicity = [&](int index) {
        return java::Math::max(
            0, java::Math::min(insertedMultiplicities ? (*insertedMultiplicities)(index) : 1, degree));
    };
    for (int insertedIndex = insertedKnots.getLower(); insertedIndex <= insertedKnots.getUpper(); ++insertedIndex) {
        const double knot = insertedKnots(insertedIndex);
        const double knotTolerance = java::Math::max(tolerance, java::Math::ulp(knot));
        int multiplicity = getRequestedMultiplicity(insertedIndex);
        while (insertedIndex < insertedKnots.getUpper() &&
            std::abs(knot - insertedKnots(insertedIndex + 1)) <= knotTolerance) {
            ++insertedIndex;
            const int nextMultiplicity = getRequestedMultiplicity(insertedIndex);
            multiplicity = addMultiplicities ? multiplicity + java::Math::min(degree - multiplicity, nextMultiplicity)
                                             : java::Math::max(multiplicity, nextMultiplicity);
        }

        while (oldKnotIndex < knots.getUpper() && knots(oldKnotIndex + 1) - knot <= knotTolerance) {
            ++oldKnotIndex;
            lastKnot = knots(oldKnotIndex);
            lastMultiplicity = multiplicities(oldKnotIndex);
            hasLastKnot = true;
            isOldKnot = true;
        }
        const bool isSameKnot = hasLastKnot && std::abs(knot - lastKnot) <= knotTolerance;
        int length = degree;
        int depth = multiplicity;
        if (isSameKnot) {
            length = java::Math::max(0, degree - lastMultiplicity);
            depth = addMultiplicities ? java::Math::min(multiplicity, length)
                                      : java::Math::max(0, multiplicity - lastMultiplicity);
        }
        if (isSameKnot && isOldKnot && periodic &&
            (oldKnotIndex == knots.getLower() || oldKnotIndex == knots.getUpper())) {
            // Both ends represent the same periodic knot. Insert it once after the traversal.
            if (counts.getFirstMultiplicity() == 0) {
                counts.setFirstMultiplicity(depth);
            }
            depth = 0;
        }

        insert(oldKnotIndex, knot, isSameKnot, length, depth);
        if (depth == 0) {
            continue;
        }
        counts.changeNumberOfPoles() += depth;
        if (isSameKnot) {
            lastMultiplicity += depth;
        } else {
            ++counts.changeNumberOfKnots();
            lastKnot = knot;
            lastMultiplicity = depth;
            hasLastKnot = true;
            isOldKnot = false;
        }
    }
    counts.changeNumberOfPoles() += counts.getFirstMultiplicity();
    return counts;
}

void
copy(const int numberOfElements, int& oldIndex, const RangedArray<double>& oldPoles, int& newIndex,
    RangedArray<double>& newPoles)
{
    // reset the index in the range for periodicity

    oldIndex = oldPoles.getLower() + (oldIndex - oldPoles.getLower()) % (oldPoles.getUpper() - oldPoles.getLower() + 1);

    newIndex = newPoles.getLower() + (newIndex - newPoles.getLower()) % (newPoles.getUpper() - newPoles.getLower() + 1);

    // copy

    for (int step = 1; step <= numberOfElements; step++) {
        newPoles(newIndex) = oldPoles(oldIndex);
        oldIndex++;
        if (oldIndex > oldPoles.getUpper()) {
            oldIndex = oldPoles.getLower();
        }
        newIndex++;
        if (newIndex > newPoles.getUpper()) {
            newIndex = newPoles.getLower();
        }
    }
}

// Removes a knot from the B-spline curve
// @param[in] index - index of the knot to remove
// @param[in] multiplicity - multiplicity of the knot
// @param[in] degree - degree of the B-spline
// @param[in] periodic - whether the curve is periodic
// @param[in] poles - original poles
// @param[in] weights - optional weights for rational curves
// @param[in] knots - knot sequence
// @param[in] multiplicities - multiplicities
// @param[out] newPoles - resulting poles after knot removal
// @param[out] newWeights - resulting weights
// @param[out] newKnots - resulting knot sequence
// @param[out] newMultiplicities - resulting multiplicities
// @param[in] tolerance - tolerance for knot removal
// @returns true if knot removal was successful
template <typename Point, typename Vector, typename PointArray, int Dimension>
bool
removeKnotOfPoints(const int index, const int multiplicity, const int degree, const bool periodic,
    const PointArray& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, PointArray& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance)
{
    bool rational = weights != nullptr;
    int dimension = Dimension;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getLength());

    if (rational) {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, *weights, poleCoordinates);
    } else {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, poleCoordinates);
    }

    if (!BSplineCurveKnotModification::removeKnot(index, multiplicity, degree, periodic, dimension, poleCoordinates,
            knots, multiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance)) {
        return false;
    }

    if (rational) {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights);
    } else {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles);
    }
    return true;
}

// Inserts an array of knots and multiplicities into the B-spline curve
// @param[in] degree - degree of the B-spline
// @param[in] periodic - whether the curve is periodic
// @param[in] poles - original poles
// @param[in] weights - optional weights for rational curves
// @param[in] knots - original knot sequence
// @param[in] multiplicities - original multiplicities
// @param[in] insertedKnots - knots to be inserted
// @param[in] insertedMultiplicities - multiplicities of knots to be inserted
// @param[out] newPoles - resulting poles
// @param[out] newWeights - resulting weights
// @param[out] newKnots - resulting knot sequence
// @param[out] newMultiplicities - resulting multiplicities
// @param[in] tolerance - tolerance for knot comparison
// @param[in] addMultiplicities - whether to add or replace knots
template <typename Point, typename Vector, typename PointArray, int Dimension>
void
insertKnotsOfPoints(const int degree, const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
    const RangedArray<int>* insertedMultiplicities, PointArray& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance,
    const bool addMultiplicities)
{
    bool rational = weights != nullptr;
    int dimension = Dimension;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getLength());

    if (rational) {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, *weights, poleCoordinates);
    } else {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, poleCoordinates);
    }

    BSplineCurveKnotModification::insertKnots(degree, periodic, dimension, poleCoordinates, knots, multiplicities,
        insertedKnots, insertedMultiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance,
        addMultiplicities);

    if (rational) {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights);
    } else {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles);
    }
}

// Converts a periodic B-spline curve to non-periodic
// @param[in] degree - degree of the B-spline
// @param[in] multiplicities - original multiplicities
// @param[in] knots - original knot sequence
// @param[in] poles - original poles
// @param[in] weights - optional weights for rational curves
// @param[out] newMultiplicities - resulting multiplicities
// @param[out] newKnots - resulting knot sequence
// @param[out] newPoles - resulting poles
// @param[out] newWeights - resulting weights
template <typename Point, typename Vector, typename PointArray, int Dimension>
void
unperiodizePoints(const int degree, const RangedArray<int>& multiplicities, const RangedArray<double>& knots,
    const PointArray& poles, const RangedArray<double>* weights, RangedArray<int>& newMultiplicities,
    RangedArray<double>& newKnots, PointArray& newPoles, RangedArray<double>* newWeights)
{
    bool rational = weights != nullptr;
    int dimension = Dimension;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getLength());

    if (rational) {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, *weights, poleCoordinates);
    } else {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, poleCoordinates);
    }

    BSplineCurveKnotModification::unperiodize(
        degree, dimension, multiplicities, knots, poleCoordinates, newMultiplicities, newKnots, newPoleCoordinates);

    if (rational) {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights);
    } else {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles);
    }
}

// Trims the B-spline curve to a parameter range
// @param[in] degree - degree of the B-spline
// @param[in] periodic - whether the curve is periodic
// @param[in] knots - original knot sequence
// @param[in] multiplicities - original multiplicities
// @param[in] poles - original poles
// @param[in] weights - optional weights for rational curves
// @param[in] firstParameter - start parameter for trimming
// @param[in] lastParameter - end parameter for trimming
// @param[out] newKnots - resulting knot sequence
// @param[out] newMultiplicities - resulting multiplicities
// @param[out] newPoles - resulting poles
// @param[out] newWeights - resulting weights
template <typename Point, typename Vector, typename PointArray, int Dimension>
void
trimPoints(const int degree, const bool periodic, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const PointArray& poles, const RangedArray<double>* weights,
    const double firstParameter, const double lastParameter, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, PointArray& newPoles, RangedArray<double>* newWeights)
{
    bool rational = weights != nullptr;
    int dimension = Dimension;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getLength());

    if (rational) {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, *weights, poleCoordinates);
    } else {
        PolynomialAlgorithms::copyPolesToCoordinates(poles, poleCoordinates);
    }

    BSplineCurveKnotModification::trim(degree, periodic, dimension, knots, multiplicities, poleCoordinates,
        firstParameter, lastParameter, newKnots, newMultiplicities, newPoleCoordinates);

    if (rational) {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights);
    } else {
        PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles);
    }
}
} // namespace

void
BSplineCurveKnotModification::applyDeBoorScheme(const double parameter, const int degree, double& knots,
    const int dimension, double& poles, const int depth, const int length)
{
    //
    // Compute the values
    //
    //  P(i,j) (U).
    //
    // for i = 0 to depth,
    // j = 0 to length - i
    //
    //  The De Boor scheme is :
    //
    //  P(0,j) = pole(j)
    //  P(i,j) = x * P(i-1,j) + (1-x) * P(i-1,j+1)
    //
    //    where x = (knot(i+j+degree) - U) / (knot(i+j+degree) - knot(i+j))
    //
    //
    //  The values are stored in the array poles
    //  They are alternatively written if the odd and even positions.
    //
    //  The successives contents of the array are
    //   ***** means uninitialised, l = degree + length
    //
    //  P(0,0) ****** P(0,1) ...... P(0,l-1) ******** P(0,l)
    //  P(0,0) P(1,0) P(0,1) ...... P(0,l-1) P(1,l-1) P(0,l)
    //  P(0,0) P(1,0) P(2,0) ...... P(2,l-1) P(1,l-1) P(0,l)
    //

    double* knotArray = &knots;
    double* rowStart = &poles - 2 * dimension;
    // the steps of recursion

    for (int step = 0; step < depth; step++) {
        rowStart += dimension;
        double* pole = rowStart;
        // compute the new row of poles

        for (int column = step; column < length; column++) {
            pole += 2 * dimension;
            // coefficient
            double leftWeight = (knotArray[column + degree - step] - parameter) /
                (knotArray[column + degree - step] - knotArray[column]);
            double rightWeight = 1. - leftWeight;
            // Value
            // P(i,j) = X * P(i-1,j) + (1-X) * P(i-1,j+1)

            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                pole[coordinate] =
                    leftWeight * pole[coordinate - dimension] + rightWeight * pole[coordinate + dimension];
            }
        }
    }
}

bool
BSplineCurveKnotModification::applyInverseDeBoorScheme(const double parameter, const int degree, double& knots,
    const int dimension, double& poles, const int depth, const int length, const double tolerance)
{
    // do the De Boor scheme reverted.

    double* knotArray = &knots;
    double rebuiltCoordinate;
    double leftWeight;
    double rightWeight;
    double* rowStart = &poles + (depth - 1) * dimension;

    // Test the special case length = 1
    // only verification of the central point

    if (length == 1) {
        leftWeight = (knotArray[degree] - parameter) / (knotArray[degree] - knotArray[0]);
        rightWeight = 1. - leftWeight;

        for (int coordinate = 0; coordinate < dimension; coordinate++) {
            rebuiltCoordinate = leftWeight * rowStart[coordinate] + rightWeight * rowStart[coordinate + 2 * dimension];
            if (std::abs(rebuiltCoordinate - rowStart[coordinate + dimension]) > tolerance) {
                return false;
            }
        }
        return true;
    }

    // General case
    // the steps of recursion

    for (int step = depth - 1; step >= 0; step--) {
        rowStart -= dimension;
        double* pole = rowStart;

        // first step from left to right

        for (int column = step; column < length - 1; column++) {
            pole += 2 * dimension;

            leftWeight = (knotArray[column + degree - step] - parameter) /
                (knotArray[column + degree - step] - knotArray[column]);
            rightWeight = 1. - leftWeight;

            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                pole[coordinate + dimension] =
                    (pole[coordinate] - leftWeight * pole[coordinate - dimension]) / rightWeight;
            }
        }

        // second step from right to left
        pole += 4 * dimension;
        int halfLength = (length - 1 + step) / 2;
        //
        // only do half of the way from right to left
        // otherwise it start degenerating because of
        // overflows
        //

        for (int column = length - 1; column > halfLength; column--) {
            pole -= 2 * dimension;

            // coefficient
            leftWeight = (knotArray[column + degree - step] - parameter) /
                (knotArray[column + degree - step] - knotArray[column]);
            rightWeight = 1. - leftWeight;

            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                rebuiltCoordinate = (pole[coordinate] - rightWeight * pole[coordinate + dimension]) / leftWeight;
                if (std::abs(rebuiltCoordinate - pole[coordinate - dimension]) > tolerance) {
                    return false;
                }
                pole[coordinate - dimension] += rebuiltCoordinate;
                pole[coordinate - dimension] /= 2.;
            }
        }
    }
    return true;
}

void
BSplineCurveKnotModification::buildDeBoorPoles(
    const int index, const int length, const int dimension, const RangedArray<double>& poles, double& localPoles)
{
    double* localPole = &localPoles;
    int sourceIndex = poles.getLower() + index * dimension;

    for (int poleIndex = 0; poleIndex < length + 1; poleIndex++) {
        for (int coordinate = 0; coordinate < dimension; coordinate++) {
            localPole[coordinate] = poles(sourceIndex);
            sourceIndex++;
            if (sourceIndex > poles.getUpper()) {
                sourceIndex = poles.getLower();
            }
        }
        localPole += 2 * dimension;
    }
}

int
BSplineCurveKnotModification::getDeBoorIndex(const int index, const int length, const int depth)
{
    if (index <= depth) {
        return index;
    }
    if (index <= length) {
        return 2 * index - depth;
    }
    return length + index - depth;
}

void
BSplineCurveKnotModification::copyPole(const int index, const int length, const int depth, const int dimension,
    double& localPoles, int& targetIndex, RangedArray<double>& poles)
{
    double* pole = &localPoles + getDeBoorIndex(index, length, depth) * dimension;

    for (int coordinate = 0; coordinate < dimension; coordinate++) {
        poles(targetIndex) = pole[coordinate];
        targetIndex++;
    }
    if (targetIndex > poles.getUpper()) {
        targetIndex = poles.getLower();
    }
}

bool
BSplineCurveKnotModification::prepareInsertKnots(const int degree, const bool periodic,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
    const RangedArray<int>* insertedMultiplicities, int& numberOfPoles, int& numberOfKnots, const double tolerance,
    const bool addMultiplicities)
{
    int firstKnotIndex;
    int lastKnotIndex;
    if (periodic) {
        firstKnotIndex = knots.getLower();
        lastKnotIndex = knots.getUpper();
    } else {
        firstKnotIndex = BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities);
        lastKnotIndex = BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities);
    }
    double startExcess = knots(firstKnotIndex) - insertedKnots(insertedKnots.getLower());
    double endExcess = insertedKnots(insertedKnots.getUpper()) - knots(lastKnotIndex);
    if (startExcess > tolerance) {
        return false;
    }
    if (endExcess > tolerance) {
        return false;
    }

    // Check every request, including requests inside one tolerance group.
    for (size_t offset = 1; offset < insertedKnots.size(); ++offset) {
        if (insertedKnots.at(offset) < insertedKnots.at(offset - 1)) {
            return false;
        }
    }

    const KnotInsertionCounts counts =
        traverseKnotInsertions(degree, periodic, knots, multiplicities, insertedKnots, insertedMultiplicities,
            tolerance, addMultiplicities, [](const int, const double, const bool, const int, const int) {});
    numberOfKnots = counts.getNumberOfKnots();
    numberOfPoles = counts.getNumberOfPoles();

    return true;
}

void
BSplineCurveKnotModification::insertKnots(const int degree, const bool periodic, const int dimension,
    const RangedArray<double>& poles, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
    RangedArray<double>& newPoles, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
    const double tolerance, const bool addMultiplicities)
{
    int newKnotIndex;
    int knotIndex;
    int multiplicitySum;
    int firstPoleIndex;
    int sourcePoleIndex;
    int targetPoleIndex;
    int numberOfCopiedCoordinates;

    // Local arrays: in the stack when they are small, as with the usual degrees and dimensions
    const size_t numberOfKnots = static_cast<size_t>(2 * degree);
    double stackKnots[64];
    RangedArray<double> localKnotsStorage =
        numberOfKnots <= 64 ? RangedArray<double>(stackKnots, numberOfKnots) : RangedArray<double>(numberOfKnots);
    double* const localKnots = localKnotsStorage.getData();
    const size_t numberOfCoordinates = static_cast<size_t>(2 * degree + 1) * dimension;
    double stackPoles[256];
    RangedArray<double> localPolesStorage = numberOfCoordinates <= 256
        ? RangedArray<double>(stackPoles, numberOfCoordinates)
        : RangedArray<double>(numberOfCoordinates);
    double* const localPoles = localPolesStorage.getData();

    // loop on the knots to insert

    int currentKnotIndex = knots.getLower() - 1; // current position in knots
    int currentNewKnotIndex = newKnots.getLower() - 1; // current position in newKnots
    int currentPoleIndex = poles.getLower(); // current position in poles
    int currentNewPoleIndex = newPoles.getLower(); // current position in newPoles

    // newKnots, newMultiplicities, newPoles contains the current state of the curve

    // firstPoleIndex is the first pole of the current curve for insertion schema

    if (periodic) {
        firstPoleIndex = -multiplicities(multiplicities.getLower());
    } else {
        firstPoleIndex = -degree - 1;
    }

    const auto insert = [&](const int oldKnotIndex, const double knot, const bool isSameKnot, const int length,
                            const int depth) {
        // find the position in the old knots
        // and copy to the new knots

        while (currentKnotIndex < oldKnotIndex) {
            currentKnotIndex++;
            currentNewKnotIndex++;
            newKnots(currentNewKnotIndex) = knots(currentKnotIndex);
            firstPoleIndex += newMultiplicities(currentNewKnotIndex) = multiplicities(currentKnotIndex);
        }

        // Slice the knots and the multiplicities
        // to the current size of the new curve

        newKnotIndex = currentNewKnotIndex + knots.getUpper() - currentKnotIndex;
        RangedArray<double> currentKnots(newKnots(newKnots.getLower()), newKnots.getLower(), newKnotIndex);
        RangedArray<int> currentMultiplicities(
            newMultiplicities(newMultiplicities.getLower()), newMultiplicities.getLower(), newKnotIndex);

        // copy enough knots
        // to compute the insertion schema

        knotIndex = currentKnotIndex;
        newKnotIndex = currentNewKnotIndex;
        multiplicitySum = 0;

        while (multiplicitySum < degree && knotIndex < knots.getUpper()) {
            knotIndex++;
            newKnotIndex++;
            currentKnots(newKnotIndex) = knots(knotIndex);
            multiplicitySum += currentMultiplicities(newKnotIndex) = multiplicities(knotIndex);
        }

        // copy knots at the end for periodic curve
        if (periodic) {
            multiplicitySum = 0;
            knotIndex = knots.getUpper();
            newKnotIndex = currentKnots.getUpper();

            while (multiplicitySum < degree && newKnotIndex > currentNewKnotIndex) {
                currentKnots(newKnotIndex) = knots(knotIndex);
                multiplicitySum += currentMultiplicities(newKnotIndex) = multiplicities(knotIndex);
                knotIndex--;
                newKnotIndex--;
            }
            currentMultiplicities(currentMultiplicities.getUpper()) =
                currentMultiplicities(currentMultiplicities.getLower());
        }

        // do the boor scheme on the new curve
        // to insert the new knot

        if (depth <= 0) {
            return;
        }

        BSplineKnotAlgorithms::buildKnots(
            degree, currentNewKnotIndex, periodic, currentKnots, &currentMultiplicities, *localKnots);

        // copy the poles

        numberOfCopiedCoordinates =
            newPoles.getLower() + (firstPoleIndex + length + 1) * dimension - currentNewPoleIndex;
        numberOfCopiedCoordinates = java::Math::min(numberOfCopiedCoordinates, poles.getUpper() - currentPoleIndex + 1);

        sourcePoleIndex = currentPoleIndex;
        targetPoleIndex = currentNewPoleIndex;
        copy(numberOfCopiedCoordinates, sourcePoleIndex, poles, targetPoleIndex, newPoles);
        currentPoleIndex += numberOfCopiedCoordinates;
        currentNewPoleIndex += numberOfCopiedCoordinates;

        // slice the poles to the current number of poles in case of periodic
        RangedArray<double> currentPoles(newPoles(newPoles.getLower()), newPoles.getLower(), currentNewPoleIndex - 1);

        buildDeBoorPoles(firstPoleIndex, length, dimension, currentPoles, *localPoles);
        applyDeBoorScheme(knot, degree, *localKnots, dimension, *localPoles, depth, length);

        // copy the new poles

        currentNewPoleIndex += depth * dimension; // number of poles is increased by depth
        RangedArray<double> enlargedPoles(newPoles(newPoles.getLower()), newPoles.getLower(), currentNewPoleIndex - 1);
        targetPoleIndex = newPoles.getLower() + (firstPoleIndex + 1) * dimension;

        for (int schemeIndex = 1; schemeIndex <= length + depth; schemeIndex++) {
            copyPole(schemeIndex, length, depth, dimension, *localPoles, targetPoleIndex, enlargedPoles);
        }

        // insert the knot

        firstPoleIndex += depth;
        if (isSameKnot) {
            newMultiplicities(currentNewKnotIndex) += depth;
        } else {
            currentNewKnotIndex++;
            newKnots(currentNewKnotIndex) = knot;
            newMultiplicities(currentNewKnotIndex) = depth;
        }
    };
    const KnotInsertionCounts counts = traverseKnotInsertions(degree, periodic, knots, multiplicities, insertedKnots,
        insertedMultiplicities, tolerance, addMultiplicities, insert);
    int seamMultiplicity = counts.getFirstMultiplicity();

    // copy the last poles and knots

    copy(poles.getUpper() - currentPoleIndex + 1, currentPoleIndex, poles, currentNewPoleIndex, newPoles);

    while (currentKnotIndex < knots.getUpper()) {
        currentKnotIndex++;
        currentNewKnotIndex++;
        newKnots(currentNewKnotIndex) = knots(currentKnotIndex);
        newMultiplicities(currentNewKnotIndex) = multiplicities(currentKnotIndex);
    }

    // process the first-last knot
    // on periodic curves

    if (seamMultiplicity > 0) {
        currentNewKnotIndex = newKnots.getLower();
        if (newMultiplicities(currentNewKnotIndex) + seamMultiplicity > degree) {
            seamMultiplicity = degree - newMultiplicities(currentNewKnotIndex);
        }
        if (seamMultiplicity > 0) {
            int length = degree - newMultiplicities(currentNewKnotIndex);
            int depth = seamMultiplicity;

            BSplineKnotAlgorithms::buildKnots(
                degree, currentNewKnotIndex, periodic, newKnots, &newMultiplicities, *localKnots);
            RangedArray<double> currentPoles(
                newPoles(newPoles.getLower()), newPoles.getLower(), newPoles.getUpper() - depth * dimension);
            buildDeBoorPoles(0, length, dimension, currentPoles, *localPoles);
            applyDeBoorScheme(
                newKnots(currentNewKnotIndex), degree, *localKnots, dimension, *localPoles, depth, length);

            // copy the new poles
            // but rotate them with depth

            targetPoleIndex = newPoles.getLower();

            for (int schemeIndex = depth; schemeIndex < length + depth; schemeIndex++) {
                copyPole(schemeIndex, length, depth, dimension, *localPoles, targetPoleIndex, newPoles);
            }

            targetPoleIndex = newPoles.getUpper() - depth * dimension + 1;

            for (int schemeIndex = 0; schemeIndex < depth; schemeIndex++) {
                copyPole(schemeIndex, length, depth, dimension, *localPoles, targetPoleIndex, newPoles);
            }

            newMultiplicities(newMultiplicities.getLower()) += depth;
            newMultiplicities(newMultiplicities.getUpper()) += depth;
        }
    }
}

bool
BSplineCurveKnotModification::removeKnot(const int index, const int multiplicity, const int degree, const bool periodic,
    const int dimension, const RangedArray<double>& poles, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<double>& newPoles, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, const double tolerance)
{
    int numberOfCopiedCoordinates;

    int removedKnotIndex = index;

    // protection
    int firstKnotIndex;
    int lastKnotIndex;
    if (periodic) {
        firstKnotIndex = knots.getLower();
        lastKnotIndex = knots.getUpper();
    } else {
        firstKnotIndex = BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities) + 1;
        lastKnotIndex = BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities) - 1;
    }
    if (index < firstKnotIndex) {
        return false;
    }
    if (index > lastKnotIndex) {
        return false;
    }

    if (periodic && (index == firstKnotIndex)) {
        removedKnotIndex = lastKnotIndex;
    }

    int depth = multiplicities(removedKnotIndex) - multiplicity;
    int length = degree - multiplicity;

    if (periodic) {
        // the knots that stay must be enough for the degree
        const bool isLastKnot = removedKnotIndex == lastKnotIndex;
        int sumOfMultiplicities = -depth;
        for (int knotIndex = firstKnotIndex; knotIndex < lastKnotIndex; knotIndex++) {
            sumOfMultiplicities += multiplicities(knotIndex);
        }
        const int endMultiplicity = !isLastKnot ? multiplicities(firstKnotIndex)
            : multiplicity > 0                  ? multiplicity
                                                : multiplicities(firstKnotIndex + 1);
        if (sumOfMultiplicities <= 0 || sumOfMultiplicities + endMultiplicity <= degree ||
            (multiplicity == 0 && lastKnotIndex - firstKnotIndex < 2)) {
            return false;
        }
    }

    // Local arrays: in the stack when they are small, as with the usual degrees and dimensions
    const size_t numberOfKnots = static_cast<size_t>(4 * degree);
    double stackKnots[128];
    RangedArray<double> localKnotsStorage =
        numberOfKnots <= 128 ? RangedArray<double>(stackKnots, numberOfKnots) : RangedArray<double>(numberOfKnots);
    double* const localKnots = localKnotsStorage.getData();
    const size_t numberOfCoordinates = static_cast<size_t>(2 * degree + 1) * dimension;
    double stackPoles[256];
    RangedArray<double> localPolesStorage = numberOfCoordinates <= 256
        ? RangedArray<double>(stackPoles, numberOfCoordinates)
        : RangedArray<double>(numberOfCoordinates);
    double* const localPoles = localPolesStorage.getData();

    // build the knots for inverse De Boor scheme

    // the new sequence of knots
    // is obtained from the knots at index-1 and index

    BSplineKnotAlgorithms::buildKnots(degree, removedKnotIndex - 1, periodic, knots, &multiplicities, *localKnots);
    int firstPoleIndex = BSplineKnotAlgorithms::getPoleIndex(degree, removedKnotIndex - 1, periodic, multiplicities);
    BSplineKnotAlgorithms::buildKnots(
        degree, removedKnotIndex, periodic, knots, &multiplicities, localKnots[2 * degree]);

    firstPoleIndex += multiplicity;

    for (int localKnotIndex = 0; localKnotIndex < degree - multiplicity; localKnotIndex++) {
        localKnots[localKnotIndex] = localKnots[localKnotIndex + multiplicity];
    }

    for (int localKnotIndex = degree - multiplicity; localKnotIndex < 2 * degree; localKnotIndex++) {
        localKnots[localKnotIndex] = localKnots[2 * degree + localKnotIndex];
    }

    // build the poles for inverse De Boor scheme

    int sourcePoleIndex = poles.getLower() + firstPoleIndex * dimension;

    for (int schemeIndex = 0; schemeIndex <= length + depth; schemeIndex++) {
        int localPoleIndex = dimension * getDeBoorIndex(schemeIndex, length, depth);

        for (int coordinate = 0; coordinate < dimension; coordinate++) {
            localPoles[localPoleIndex + coordinate] = poles(sourcePoleIndex + coordinate);
        }
        sourcePoleIndex += dimension;
        if (sourcePoleIndex > poles.getUpper()) {
            sourcePoleIndex = poles.getLower();
        }
    }

    // Inverse De Boor scheme

    bool isRemoved = applyInverseDeBoorScheme(
        knots(removedKnotIndex), degree, *localKnots, dimension, *localPoles, depth, length, tolerance);

    // copy the results

    if (isRemoved) {
        // poles

        sourcePoleIndex = poles.getLower();
        int targetPoleIndex = newPoles.getLower();

        // unmodified poles before
        copy((firstPoleIndex + 1) * dimension, sourcePoleIndex, poles, targetPoleIndex, newPoles);

        // modified

        for (int schemeIndex = 1; schemeIndex <= length; schemeIndex++) {
            BSplineCurveKnotModification::copyPole(
                schemeIndex, length, 0, dimension, *localPoles, targetPoleIndex, newPoles);
        }
        sourcePoleIndex += (length + depth) * dimension;

        // unmodified poles after
        if (sourcePoleIndex != poles.getLower()) {
            numberOfCopiedCoordinates = poles.getUpper() - sourcePoleIndex + 1;
            copy(numberOfCopiedCoordinates, sourcePoleIndex, poles, targetPoleIndex, newPoles);
        }

        // knots and multiplicities

        if (multiplicity > 0) {
            newKnots = knots;
            newMultiplicities = multiplicities;
            newMultiplicities(removedKnotIndex) = multiplicity;
            if (periodic) {
                if (removedKnotIndex == firstKnotIndex) {
                    newMultiplicities(lastKnotIndex) = multiplicity;
                }
                if (removedKnotIndex == lastKnotIndex) {
                    newMultiplicities(firstKnotIndex) = multiplicity;
                }
            }
        } else {
            if (!periodic || (removedKnotIndex != firstKnotIndex && removedKnotIndex != lastKnotIndex)) {
                for (int knotIndex = knots.getLower(); knotIndex < removedKnotIndex; knotIndex++) {
                    newKnots(knotIndex) = knots(knotIndex);
                    newMultiplicities(knotIndex) = multiplicities(knotIndex);
                }

                for (int knotIndex = removedKnotIndex + 1; knotIndex <= knots.getUpper(); knotIndex++) {
                    newKnots(knotIndex - 1) = knots(knotIndex);
                    newMultiplicities(knotIndex - 1) = multiplicities(knotIndex);
                }
            } else {
                // The interesting case of a periodic curve
                // where the first and last knot is removed.

                for (int knotIndex = firstKnotIndex; knotIndex < lastKnotIndex - 1; knotIndex++) {
                    newKnots(knotIndex) = knots(knotIndex + 1);
                    newMultiplicities(knotIndex) = multiplicities(knotIndex + 1);
                }
                newKnots(lastKnotIndex - 1) = newKnots(firstKnotIndex) + knots(lastKnotIndex) - knots(firstKnotIndex);
                newMultiplicities(lastKnotIndex - 1) = newMultiplicities(firstKnotIndex);
            }
        }
    }

    return isRemoved;
}

void
BSplineCurveKnotModification::prepareUnperiodize(
    const int degree, const RangedArray<int>& multiplicities, int& numberOfKnots, int& numberOfPoles)
{
    // initialize numberOfKnots and numberOfPoles
    numberOfKnots = multiplicities.getLength();
    numberOfPoles = -degree - 1;

    for (int knotIndex = multiplicities.getLower(); knotIndex <= multiplicities.getUpper(); knotIndex++) {
        numberOfPoles += multiplicities(knotIndex);
    }

    // Add knots at the beginning of the curve to raise Multiplicities
    // to Degre + 1;
    int multiplicitySum = multiplicities(multiplicities.getLower());
    int wrappedKnotIndex = multiplicities.getUpper() - 1;

    while (multiplicitySum < degree + 1) {
        multiplicitySum += multiplicities(wrappedKnotIndex);
        numberOfPoles += multiplicities(wrappedKnotIndex);
        wrappedKnotIndex--;
        numberOfKnots++;
    }
    // We must add exactly until degree + 1 ->
    //    Suppress the excedent.
    if (multiplicitySum > degree + 1) {
        numberOfPoles -= multiplicitySum - degree - 1;
    }

    // Add knots at the end of the curve to raise Multiplicities
    // to Degre + 1;
    multiplicitySum = multiplicities(multiplicities.getUpper());
    wrappedKnotIndex = multiplicities.getLower() + 1;

    while (multiplicitySum < degree + 1) {
        multiplicitySum += multiplicities(wrappedKnotIndex);
        numberOfPoles += multiplicities(wrappedKnotIndex);
        wrappedKnotIndex++;
        numberOfKnots++;
    }
    // We must add exactly until degree + 1 ->
    //    Suppress the excedent.
    if (multiplicitySum > degree + 1) {
        numberOfPoles -= multiplicitySum - degree - 1;
    }
}

void
BSplineCurveKnotModification::unperiodize(const int degree,
    const int, // dimension,
    const RangedArray<int>& multiplicities, const RangedArray<double>& knots, const RangedArray<double>& poles,
    RangedArray<int>& newMultiplicities, RangedArray<double>& newKnots, RangedArray<double>& newPoles)
{
    int numberOfStartKnots = 0;
    // evaluation of index : number of knots to insert before knot(1) to
    // raise sum of multiplicities to <degree + 1>
    int multiplicitySum = multiplicities(multiplicities.getLower());
    int wrappedKnotIndex = multiplicities.getUpper() - 1;

    while (multiplicitySum < degree + 1) {
        multiplicitySum += multiplicities(wrappedKnotIndex);
        wrappedKnotIndex--;
        numberOfStartKnots++;
    }

    double period = knots(knots.getUpper()) - knots(knots.getLower());

    // set the 'interior' knots;

    for (int knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
        newKnots(knotIndex + numberOfStartKnots) = knots(knotIndex);
        newMultiplicities(knotIndex + numberOfStartKnots) = multiplicities(knotIndex);
    }

    // set the 'starting' knots;

    for (int knotIndex = 1; knotIndex <= numberOfStartKnots; knotIndex++) {
        newKnots(knotIndex) = newKnots(knotIndex + knots.getLength() - 1) - period;
        newMultiplicities(knotIndex) = newMultiplicities(knotIndex + knots.getLength() - 1);
    }
    newMultiplicities(1) -= multiplicitySum - degree - 1;

    // set the 'ending' knots;
    multiplicitySum = newMultiplicities(numberOfStartKnots + knots.getLength());

    for (int knotIndex = knots.getLength() + numberOfStartKnots + 1; knotIndex <= newKnots.getLength(); knotIndex++) {
        newKnots(knotIndex) = newKnots(knotIndex - knots.getLength() + 1) + period;
        newMultiplicities(knotIndex) = newMultiplicities(knotIndex - knots.getLength() + 1);
        multiplicitySum += newMultiplicities(knotIndex - knots.getLength() + 1);
    }
    newMultiplicities(newMultiplicities.getLength()) -= multiplicitySum - degree - 1;

    for (int coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
        newPoles(coordinateIndex) = poles((coordinateIndex - 1) % poles.getLength() + 1);
    }
}

void
BSplineCurveKnotModification::trim(const int degree, const bool periodic, const int dimension,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const RangedArray<double>& poles,
    const double firstParameter, const double lastParameter, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, RangedArray<double>& newPoles)
{
    int numberOfPoles = 0;
    int numberOfKnots = 0;
    double trimKnotArray[2] = {firstParameter, lastParameter};
    int trimMultiplicityArray[2] = {degree, degree};
    RangedArray<double> trimKnots(trimKnotArray[0], 1, 2);
    RangedArray<int> trimMultiplicities(trimMultiplicityArray[0], 1, 2);
    if (!prepareInsertKnots(degree, periodic, knots, multiplicities, trimKnots, &trimMultiplicities, numberOfPoles,
            numberOfKnots, java::Math::ulp(firstParameter), false)) {
        throw java::IndexOutOfBoundsException();
    }

    RangedArray<double> refinedPoles(1, numberOfPoles * dimension);
    RangedArray<double> refinedKnots(1, numberOfKnots);
    RangedArray<int> refinedMultiplicities(1, numberOfKnots);

    //
    // do not allow the multiplicities to Add : they must be less than degree
    //
    insertKnots(degree, periodic, dimension, poles, knots, multiplicities, trimKnots, &trimMultiplicities, refinedPoles,
        refinedKnots, refinedMultiplicities, java::Math::ulp(firstParameter), false);

    // find in refinedPoles the index of the pole corresponding to U1
    int firstKnotIndex = 0;
    double newFirstParameter;
    BSplineKnotAlgorithms::locateParameter(degree, refinedKnots, refinedMultiplicities, firstParameter, periodic,
        refinedKnots.getLower(), refinedKnots.getUpper(), firstKnotIndex, newFirstParameter);
    int firstCoordinateIndex =
        BSplineKnotAlgorithms::getPoleIndex(degree, firstKnotIndex, periodic, refinedMultiplicities);
    firstCoordinateIndex *= dimension;

    for (int coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
        newPoles(coordinateIndex) = refinedPoles(firstCoordinateIndex + coordinateIndex);
    }

    for (int knotIndex = 1; knotIndex <= newKnots.getLength(); knotIndex++) {
        newKnots(knotIndex) = refinedKnots(firstKnotIndex + knotIndex - 1);
        newMultiplicities(knotIndex) = refinedMultiplicities(firstKnotIndex + knotIndex - 1);
    }
    newMultiplicities(1) = java::Math::min(degree, newMultiplicities(1)) + 1;
    newMultiplicities(newMultiplicities.getLength()) =
        java::Math::min(degree, newMultiplicities(newMultiplicities.getLength())) + 1;
}

bool
BSplineCurveKnotModification::removeKnot(const int index, const int multiplicity, const int degree, const bool periodic,
    const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance)
{
    return removeKnotOfPoints<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(index, multiplicity, degree, periodic,
        poles, weights, knots, multiplicities, newPoles, newWeights, newKnots, newMultiplicities, tolerance);
}

void
BSplineCurveKnotModification::insertKnots(const int degree, const bool periodic, const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
    RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, const double tolerance, const bool addMultiplicities)
{
    insertKnotsOfPoints<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(degree, periodic, poles, weights, knots,
        multiplicities, insertedKnots, insertedMultiplicities, newPoles, newWeights, newKnots, newMultiplicities,
        tolerance, addMultiplicities);
}

void
BSplineCurveKnotModification::unperiodize(const int degree, const RangedArray<int>& multiplicities,
    const RangedArray<double>& knots, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    RangedArray<int>& newMultiplicities, RangedArray<double>& newKnots, RangedArray<Vector2Dd>& newPoles,
    RangedArray<double>* newWeights)
{
    unperiodizePoints<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(
        degree, multiplicities, knots, poles, weights, newMultiplicities, newKnots, newPoles, newWeights);
}

void
BSplineCurveKnotModification::trim(const int degree, const bool periodic, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const double firstParameter, const double lastParameter, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights)
{
    trimPoints<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(degree, periodic, knots, multiplicities, poles, weights,
        firstParameter, lastParameter, newKnots, newMultiplicities, newPoles, newWeights);
}

bool
BSplineCurveKnotModification::removeKnot(const int index, const int multiplicity, const int degree, const bool periodic,
    const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance)
{
    return removeKnotOfPoints<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(index, multiplicity, degree, periodic,
        poles, weights, knots, multiplicities, newPoles, newWeights, newKnots, newMultiplicities, tolerance);
}

void
BSplineCurveKnotModification::insertKnots(const int degree, const bool periodic, const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
    RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, const double tolerance, const bool addMultiplicities)
{
    insertKnotsOfPoints<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(degree, periodic, poles, weights, knots,
        multiplicities, insertedKnots, insertedMultiplicities, newPoles, newWeights, newKnots, newMultiplicities,
        tolerance, addMultiplicities);
}

void
BSplineCurveKnotModification::unperiodize(const int degree, const RangedArray<int>& multiplicities,
    const RangedArray<double>& knots, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    RangedArray<int>& newMultiplicities, RangedArray<double>& newKnots, RangedArray<Vector3Dd>& newPoles,
    RangedArray<double>* newWeights)
{
    unperiodizePoints<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(
        degree, multiplicities, knots, poles, weights, newMultiplicities, newKnots, newPoles, newWeights);
}
