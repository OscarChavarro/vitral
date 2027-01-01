#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveKnotArrays.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveTraits.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

// Degree elevation of a curve whose points are of the class Point: Vector2Dd or Vector3Dd
template <class Point>
class BSplineCurvePointDegree {
public:
    // Increases the degree of the B-spline curve
    // @param[in] degree - current degree
    // @param[in] newDegree - target degree
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - original poles
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - original knot sequence
    // @param[in] multiplicities - original multiplicities
    // @param[out] newPoles - resulting poles
    // @param[out] newWeights - resulting weights
    // @param[out] newKnots - resulting knot sequence
    // @param[out] newMultiplicities - resulting multiplicities
    static void
    increaseDegreeOfPoints(const int degree, const int newDegree, const BOOLEAN periodic,
        const RangedArray<Point>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<Point>& newPoles, RangedArray<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities)
    {
        BOOLEAN rational = weights != NULL;
        int dimension = _BSplineCurveTraits<Point>::getDimension();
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

        BSplineCurveDegreeElevation::increaseDegree(degree, newDegree, periodic, dimension, poleCoordinates, knots,
            multiplicities, newPoleCoordinates, newKnots, newMultiplicities);

        if (rational) {
            PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights);
        } else {
            PolynomialAlgorithms::copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    // Increases the degree of a Bezier curve (Bezier syntax wrapper)
    // Uses stack-allocated knot arrays for efficiency.
    // @param[in] newDegree - new degree
    // @param[in] poles - Bezier poles array
    // @param[in] weights - optional weights for rational curves
    // @param[out] newPoles - resulting poles array
    // @param[out] newWeights - resulting weights array
    static void
    increaseDegreeOfBezierPoints(const int newDegree, const RangedArray<Point>& poles,
        const RangedArray<double>* weights, RangedArray<Point>& newPoles, RangedArray<double>* newWeights)
    {
        const int degree = poles.getLength() - 1;
        _BSplineCurveKnotArrays bezierKnots(degree);
        increaseDegreeOfPoints(degree, newDegree, FALSE, poles, weights,
            bezierKnots.getKnot(), bezierKnots.getMultiplicity(), newPoles, newWeights, bezierKnots.changeKnot(),
            bezierKnots.changeMultiplicity());
    }
};

int
BSplineCurveDegreeElevation::increaseDegreeCountKnots(
    const int degree, const int newDegree, const BOOLEAN periodic, const RangedArray<int>& multiplicities)
{
    if (periodic) {
        return multiplicities.getLength();
    }
    int firstKnotIndex = BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities);
    int lastKnotIndex = BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities);
    int numberOfRemovedKnots = 0;
    int degreeIncrement = newDegree - degree;

    int knotIndex = multiplicities.getLower();
    int multiplicity = degree + (firstKnotIndex - knotIndex + 1) * degreeIncrement + 1;

    while (multiplicity > newDegree + 1) {
        numberOfRemovedKnots++;
        multiplicity -= multiplicities(knotIndex) + degreeIncrement;
        knotIndex++;
    }
    if (multiplicity < newDegree + 1) {
        numberOfRemovedKnots--;
    }

    knotIndex = multiplicities.getUpper();
    multiplicity = degree + (knotIndex - lastKnotIndex + 1) * degreeIncrement + 1;

    while (multiplicity > newDegree + 1) {
        numberOfRemovedKnots++;
        multiplicity -= multiplicities(knotIndex) + degreeIncrement;
        knotIndex--;
    }
    if (multiplicity < newDegree + 1) {
        numberOfRemovedKnots--;
    }

    return multiplicities.getLength() - numberOfRemovedKnots;
}

void
BSplineCurveDegreeElevation::increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic,
    const int dimension, const RangedArray<double>& poles, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<double>& newPoles, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities)
{
    // degree elevation of a BSpline Curve

    // This algorithms loops on degree incrementation from degree to newDegree.
    // The variable currentDegree is the current degree to increment.

    // Before degree incrementations a "working curve" is created.
    // It has the same knot, poles and multiplicities.

    // If the curve is periodic knots are added on the working curve before
    // and after the existing knots to make it a non-periodic curves.
    // The poles are also copied.

    // The first and last multiplicity of the working curve are set to degree+1,
    // poles are added if necessary.

    // Then the degree is incremented on the working curve.
    // The knots are unchanged but all multiplicities will be incremented.

    // Each degree incrementation is achieved by averaging currentDegree+1 curves.

    // See [PRAU1984] Prautzsch, H. "Degree elevation of B-spline curves".
    //     Computer Aided Geometric Design 1(2), 1984, pp. 193-198.
    // The working curve is clamped because the usual algorithms need it: see section 2 of
    //     [HUAN2005] Huang, Q.-X., Hu, S.-M., Martin, R. R. "Fast degree elevation and knot insertion for
    //     B-spline curves". Computer Aided Geometric Design 22, 2005, pp. 183-197.
    //     Its section 3.2 raises the degree of an unclamped curve in the same steps, with another algorithm.

    // create the working curve

    int workingIndex;
    int sourceIndex;
    int firstNewKnot;

    int polesBefore = 0; // number of poles added at beginning
    int polesAfter = 0; // number of poles added at end

    int numberOfWorkingKnots = knots.getLength();
    int firstKnotIndex = BSplineKnotAlgorithms::getFirstUKnotIndex(degree, multiplicities);
    int lastKnotIndex = BSplineKnotAlgorithms::getLastUKnotIndex(degree, multiplicities);

    if (periodic) {
        // periodic curves are transformed in non-periodic curves:
        // the last knots are repeated before the curve, and the first ones after it

        numberOfWorkingKnots += firstKnotIndex - multiplicities.getLower();

        polesBefore = -degree - 1;

        int knotIndex;
        for (knotIndex = lastKnotIndex; knotIndex <= multiplicities.getUpper(); knotIndex++) {
            polesBefore += multiplicities(knotIndex);
        }

        numberOfWorkingKnots += multiplicities.getUpper() - lastKnotIndex;

        polesAfter = -degree - 1;

        for (knotIndex = multiplicities.getLower(); knotIndex <= firstKnotIndex; knotIndex++) {
            polesAfter += multiplicities(knotIndex);
        }
    }

    // copy the knots and multiplicities
    RangedArray<double> workingKnots(1, numberOfWorkingKnots);
    RangedArray<int> workingMultiplicities(1, numberOfWorkingKnots);
    if (!periodic) {
        workingKnots = knots;
        workingMultiplicities = multiplicities;
    } else {
        // copy the knots for a periodic curve
        double period = knots(knots.getUpper()) - knots(knots.getLower());
        workingIndex = 0;

        int knotIndex;
        for (knotIndex = lastKnotIndex; knotIndex < knots.getUpper(); knotIndex++) {
            workingIndex++;
            workingKnots(workingIndex) = knots(knotIndex) - period;
            workingMultiplicities(workingIndex) = multiplicities(knotIndex);
        }

        for (knotIndex = knots.getLower(); knotIndex <= knots.getUpper(); knotIndex++) {
            workingIndex++;
            workingKnots(workingIndex) = knots(knotIndex);
            workingMultiplicities(workingIndex) = multiplicities(knotIndex);
        }

        for (knotIndex = knots.getLower() + 1; knotIndex <= firstKnotIndex; knotIndex++) {
            workingIndex++;
            workingKnots(workingIndex) = knots(knotIndex) + period;
            workingMultiplicities(workingIndex) = multiplicities(knotIndex);
        }
    }

    // set the first and last multiplicities to degree+1
    // and add null poles

    polesBefore += degree + 1 - workingMultiplicities(1);
    workingMultiplicities(1) = degree + 1;
    polesAfter += degree + 1 - workingMultiplicities(numberOfWorkingKnots);
    workingMultiplicities(numberOfWorkingKnots) = degree + 1;

    // poles of the working curve

    int numberOfWorkingPoles = 0;

    int knotIndex;
    for (knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
        numberOfWorkingPoles += workingMultiplicities(knotIndex);
    }
    numberOfWorkingPoles -= degree + 1;

    // we provide space for degree elevation
    RangedArray<double> workingPoles(
        1, (numberOfWorkingPoles + (numberOfWorkingKnots - 1) * (newDegree - degree)) * dimension);

    // the ones added to a non periodic curve repeat its ends: a null weight has no pole
    int coordinateIndex;
    for (coordinateIndex = 1; coordinateIndex <= polesBefore * dimension; coordinateIndex++) {
        workingPoles(coordinateIndex) = periodic ? 0 : poles(poles.getLower() + (coordinateIndex - 1) % dimension);
    }

    sourceIndex = poles.getLower();

    for (coordinateIndex = polesBefore * dimension + 1;
         coordinateIndex <= (numberOfWorkingPoles - polesAfter) * dimension; coordinateIndex++) {
        workingPoles(coordinateIndex) = poles(sourceIndex);
        sourceIndex++;
        if (sourceIndex > poles.getUpper()) {
            sourceIndex = poles.getLower();
        }
    }

    for (coordinateIndex = (numberOfWorkingPoles - polesAfter) * dimension + 1;
         coordinateIndex <= numberOfWorkingPoles * dimension; coordinateIndex++) {
        workingPoles(coordinateIndex) =
            periodic ? 0 : poles(poles.getUpper() - dimension + 1 + (coordinateIndex - 1) % dimension);
    }

    // Declare the temporary arrays used in degree incrementation

    // Maximum number of poles after all degree elevations
    const int maximumNumberOfPoles = numberOfWorkingPoles + (numberOfWorkingKnots - 1) * (newDegree - degree);
    // Arrays for storing the temporary curves
    RangedArray<double> duplicatedPoles(1, maximumNumberOfPoles * dimension);
    RangedArray<double> refinedPoles(1, maximumNumberOfPoles * dimension);

    // Array for storing the knots to insert
    RangedArray<double> knotsToInsert(1, numberOfWorkingKnots);

    // Arrays for receiving the knots after insertion
    RangedArray<double> refinedKnots(1, numberOfWorkingKnots);

    // Pre-allocate nwpoles with maximum size to avoid repeated heap allocations in loop
    RangedArray<double> averagedPoles(1, maximumNumberOfPoles * dimension);

    // Loop on degree incrementation

    int currentNumberOfPoles = numberOfWorkingPoles;
    int nextNumberOfPoles = currentNumberOfPoles;

    for (int currentDegree = degree; currentDegree < newDegree; currentDegree++) {
        currentNumberOfPoles = nextNumberOfPoles; // current number of poles
        nextNumberOfPoles = currentNumberOfPoles + numberOfWorkingKnots - 1; // new number of poles

        // Initialize the portion of nwpoles that will be used this iteration
        int coordinateIndex;
        for (coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
            averagedPoles(coordinateIndex) = 0.0;
        }

        for (int step = 0; step <= currentDegree; step++) {
            // Compute the bspline of rank step.

            // if not the first time, decrement the multiplicities back
            if (step != 0) {
                for (int knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
                    workingMultiplicities(knotIndex)--;
                }
            }

            // poles are the current poles
            // but the poles congruent to step are duplicated.

            int offset = 0;

            for (int poleIndex = 0; poleIndex < currentNumberOfPoles; poleIndex++) {
                offset++;

                for (int coordinate = 0; coordinate < dimension; coordinate++) {
                    duplicatedPoles((offset - 1) * dimension + coordinate + 1) =
                        workingPoles(newPoles.getLower() + poleIndex * dimension + coordinate);
                }
                if (poleIndex % (currentDegree + 1) == step) {
                    offset++;

                    for (int coordinate = 0; coordinate < dimension; coordinate++) {
                        duplicatedPoles((offset - 1) * dimension + coordinate + 1) =
                            workingPoles(newPoles.getLower() + poleIndex * dimension + coordinate);
                    }
                }
            }

            // knots multiplicities are increased
            // For each knot where the sum of multiplicities is congruent to step

            int multiplicityThreshold = step + 1;
            int numberOfInsertedKnots = 0;
            int multiplicitySum = 0;

            for (int knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
                multiplicitySum += workingMultiplicities(knotIndex);
                if (multiplicitySum >= multiplicityThreshold) {
                    // this knot is increased
                    multiplicityThreshold += currentDegree + 1;
                    workingMultiplicities(knotIndex)++;
                } else {
                    // this knot is inserted
                    numberOfInsertedKnots++;
                    knotsToInsert(numberOfInsertedKnots) = workingKnots(knotIndex);
                }
            }

            // the curve is obtained by inserting the knots
            // to raise the multiplicities

            // we build "slices" of the arrays to set the correct size
            if (numberOfInsertedKnots > 0) {
                RangedArray<double> insertedKnots(knotsToInsert(1), 1, numberOfInsertedKnots);
                RangedArray<double> curve(duplicatedPoles(1), 1, offset * dimension);
                RangedArray<double> refinedCurve(refinedPoles(1), 1, nextNumberOfPoles * dimension);

                BSplineCurveKnotModification::insertKnots(currentDegree + 1, FALSE, dimension, curve, workingKnots,
                    workingMultiplicities, insertedKnots, BSplineKnotAlgorithms::noMultiplicities(), refinedCurve,
                    refinedKnots, workingMultiplicities, 0.0);

                // add to the average

                for (int coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                    averagedPoles(coordinateIndex) += refinedCurve(coordinateIndex);
                }
            } else {
                // add to the average

                for (int coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                    averagedPoles(coordinateIndex) += duplicatedPoles(coordinateIndex);
                }
            }
        }

        // The result is the average

        for (coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
            workingPoles(coordinateIndex) = averagedPoles(coordinateIndex) / (currentDegree + 1);
        }
    }

    // Copy the results

    // index in new knots of the first knot of the curve
    if (periodic) {
        firstNewKnot = multiplicities.getUpper() - lastKnotIndex + 1;
    } else {
        firstNewKnot = firstKnotIndex;
    }

    // polesBefore is the number of poles, and also of knots with their multiplicity, before the ones of the new curve
    if (periodic) {
        sourceIndex = firstNewKnot;
        polesBefore = -newDegree - 1;
        for (int knotIndex = 1; knotIndex <= firstNewKnot; knotIndex++) {
            polesBefore += workingMultiplicities(knotIndex);
        }
    } else {
        // the ones that were added to the first knot, and the increments of the knots before the domain
        polesBefore =
            degree + 1 - multiplicities(multiplicities.getLower()) + (firstNewKnot - 1) * (newDegree - degree);
        int excess = polesBefore;
        sourceIndex = 1;
        while (excess >= workingMultiplicities(sourceIndex)) {
            excess -= workingMultiplicities(sourceIndex);
            sourceIndex++;
        }
        workingMultiplicities(sourceIndex) -= excess;
    }

    // copy knots

    for (knotIndex = newKnots.getLower(); knotIndex <= newKnots.getUpper(); knotIndex++) {
        newKnots(knotIndex) = workingKnots(sourceIndex);
        newMultiplicities(knotIndex) = workingMultiplicities(sourceIndex);
        sourceIndex++;
    }
    if (!periodic) {
        // the last knot loses its excess in the same way
        int sumOfMultiplicities = 0;
        for (int knotIndex = newMultiplicities.getLower(); knotIndex < newMultiplicities.getUpper(); knotIndex++) {
            sumOfMultiplicities += newMultiplicities(knotIndex);
        }
        newMultiplicities(newMultiplicities.getUpper()) =
            newPoles.getLength() / dimension + newDegree + 1 - sumOfMultiplicities;
    }

    // copy poles
    polesBefore *= dimension;

    for (coordinateIndex = newPoles.getLower(); coordinateIndex <= newPoles.getUpper(); coordinateIndex++) {
        polesBefore++;
        newPoles(coordinateIndex) = workingPoles(polesBefore);
    }
}

void
BSplineCurveDegreeElevation::increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic,
    const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities)
{
    BSplineCurvePointDegree<Vector2Dd>::increaseDegreeOfPoints(degree, newDegree, periodic, poles, weights,
        knots, multiplicities, newPoles, newWeights, newKnots, newMultiplicities);
}

void
BSplineCurveDegreeElevation::increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic,
    const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights,
    RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities)
{
    BSplineCurvePointDegree<Vector3Dd>::increaseDegreeOfPoints(degree, newDegree, periodic, poles, weights,
        knots, multiplicities, newPoles, newWeights, newKnots, newMultiplicities);
}

void
BSplineCurveDegreeElevation::increaseDegree(const int newDegree, const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights)
{
    BSplineCurvePointDegree<Vector3Dd>::increaseDegreeOfBezierPoints(
        newDegree, poles, weights, newPoles, newWeights);
}

void
BSplineCurveDegreeElevation::increaseDegree(const int newDegree, const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights)
{
    BSplineCurvePointDegree<Vector2Dd>::increaseDegreeOfBezierPoints(
        newDegree, poles, weights, newPoles, newWeights);
}
