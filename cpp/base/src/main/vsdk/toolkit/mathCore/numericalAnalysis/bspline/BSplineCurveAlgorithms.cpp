// Created on: 1991-08-09
// Created by: JCV

// Modified RLE 9 Sep 1993
// pmn : modified 28-01-97  : fixed a mistake in locateParameter (PRO6973)
// pmn : modified 4-11-96   : fixed a mistake in buildKnots (PRO6124)
// pmn : modified 28-Jun-96 : fixed a mistake in applyInverseDeBoorScheme
// xab : modified 15-Jun-95 : fixed a mistake in isRational
// xab : modified 15-Mar-95 : removed Epsilon comparison in isRational
//                            added computeRationalDerivatives.
// xab : 30-Mar-95 : fixed coupling with lti in computeRationalDerivatives
// xab : 15-Mar-96 : fixed a typo in Eval with extrapolation
// jct : 15-Apr-97 : added extendTangentiallyToConstraint
// jct : 24-Apr-97 : correction on computation of Tbord and NewFlatKnots
//                   in extendTangentiallyToConstraint; Continuity can be equal to 0

#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"

#include <cmath>
#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasisRecurrence.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveComputation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveKnotArrays.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

namespace {
void
evaluateControlPolygon(const size_t degree, const size_t dimension, const double* poles, const double* weights,
    const double* origin, double* result)
{
    // Accumulate coordinates together for contiguous access to each pole.
    for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
        result[coordinate] = 0.0;
    }
    for (size_t poleIndex = 0; poleIndex <= degree; ++poleIndex) {
        const double weight = weights[poleIndex];
        if (weight == 0.0) {
            continue;
        }
        const double* poleData = poles + poleIndex * dimension;
        for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
            result[coordinate] += weight * (poleData[coordinate] - origin[coordinate]);
        }
    }
    for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
        result[coordinate] += origin[coordinate];
    }
}

// class : BSplineCurveLocalBasis
// purpose: Table for the evaluation of the basis functions of a B-spline, with its values in the stack
class BSplineCurveLocalBasis {
public:
    BSplineCurveLocalBasis(int derivativeRequest, int order) : table(buffer[0], 1, derivativeRequest + 1, 1, order) {}

    RangedArray2D<double>& getTable() { return table; }

    double operator()(const int row, const int column) const { return table(row, column); }

private:
    // local buffer, to be sufficient for addressing by index [Degree+1][Degree+1]
    double buffer[27 * 27]{};
    RangedArray2D<double> table;
};

void
evaluateDeBoor(const double parameter, const int degree, double& knots, const int dimension, double& poles)
{
    if (degree == 0) {
        return;
    }
    const size_t poleSize = static_cast<size_t>(dimension);
    double localOrigin[16];
    RangedArray<double> originStorage =
        poleSize <= 16 ? RangedArray<double>(localOrigin, poleSize) : RangedArray<double>(poleSize);
    double* const origin = originStorage.getData();
    BSplineBasisRecurrence::translateControlPolygon(
        static_cast<size_t>(degree) + 1, poleSize,
        [&](size_t poleIndex, size_t coordinate) -> double& { return (&poles)[poleIndex * poleSize + coordinate]; },
        &origin[0]);
    const double* knotArray = &knots;
    for (int level = 0; level < degree; ++level) {
        double* currentPole = &poles;
        for (int poleIndex = 0; poleIndex < degree - level; ++poleIndex) {
            const double knotDistance = knotArray[degree + poleIndex] - knotArray[level + poleIndex];
            const double leftWeight = (knotArray[degree + poleIndex] - parameter) / knotDistance;
            // Anchor interpolation at the nearer pole to retain constant coordinates
            // and exact endpoints, including when the other pole is much larger.
            const bool isRightNear = leftWeight <= 0.5;
            // Compute the small weight from its own knot distance. Subtracting a
            // weight rounded to one would discard a valid endpoint contribution.
            const double weight = isRightNear ? leftWeight : (parameter - knotArray[level + poleIndex]) / knotDistance;
            const double* basePole = isRightNear ? currentPole + dimension : currentPole;
            const double* otherPole = isRightNear ? currentPole : currentPole + dimension;
            if (weight == 0.0) {
                std::memcpy(currentPole, basePole, poleSize * sizeof(double));
                currentPole += dimension;
                continue;
            }
            for (int coordinate = 0; coordinate < dimension; ++coordinate) {
                const double baseValue = basePole[coordinate];
                const double otherValue = otherPole[coordinate];
                // Opposite signs can overflow the difference despite a finite interpolation.
                const bool hasOppositeSigns =
                    (baseValue < 0.0 && otherValue > 0.0) || (baseValue > 0.0 && otherValue < 0.0);
                currentPole[coordinate] = hasOppositeSigns ? (1.0 - weight) * baseValue + weight * otherValue
                                                           : std::fma(weight, otherValue - baseValue, baseValue);
            }
            currentPole += dimension;
        }
    }
    // The first coordinate block holds the evaluated point.
    for (size_t coordinate = 0; coordinate < poleSize; ++coordinate) {
        (&poles)[coordinate] += origin[coordinate];
    }
}

} // namespace

void
BSplineCurveAlgorithms::reverse(RangedArray<double>& weights, const int last)
{
    _BSplineCurveComputation::reverse(weights, last);
}

bool
BSplineCurveAlgorithms::isRational(
    const RangedArray<double>& weights, const int firstIndex, const int lastIndex, const double)
{
    int lower = weights.getLower();
    int length = weights.getLength();
    int endOffset = lastIndex - lower;
    const double* weightArray = &weights(lower);
    weightArray -= lower;

    for (int offset = firstIndex - lower; offset < endOffset; offset++) {
        if (weightArray[lower + (offset % length)] != weightArray[lower + ((offset + 1) % length)]) {
            return true;
        }
    }
    return false;
}

void
BSplineCurveAlgorithms::evaluate(
    const double parameter, const int degree, double& knots, const int dimension, double& poles)
{
    if (degree > 3) {
        evaluateDerivativesWithBohmAlgorithm(parameter, degree, 0, knots, dimension, poles);
        return;
    }
    evaluateDeBoor(parameter, degree, knots, dimension, poles);
}

void
BSplineCurveAlgorithms::computePolesOfDerivative(
    const int degree, double& knots, const int dimension, const int length, const int order, double& poles)
{
    int coordinate;
    int span = degree;
    double* knotArray = &knots;

    for (int step = 1; step <= order; step++) {
        double* pole = &poles;
        const double minimumSpan = span / java::Double::MAX_VALUE;

        for (int poleIndex = step; poleIndex < length; poleIndex++) {
            const double knotSpan = knotArray[poleIndex + span] - knotArray[poleIndex];
            if (std::abs(knotSpan) > minimumSpan) {
                const double coefficient = -span / knotSpan;
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[coordinate] -= pole[coordinate + dimension];
                    pole[coordinate] *= coefficient;
                }
            } else {
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[coordinate] = span * ((pole[coordinate + dimension] - pole[coordinate]) / knotSpan);
                }
            }
            pole += dimension;
        }
        span--;
    }
}

void
BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(const double parameter, const int degree,
    const int derivativeRequest, double& knots, const int dimension, double& poles)
{
    if (degree == 0) {
        return;
    }
    const double* knotArray = &knots;
    if (knotArray[degree] <= knotArray[degree - 1]) {
        throw InvalidBSplineException(
            "BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm: invalid local knot span");
    }
    // Derivative evaluations share the basis across the control polygons.
    const bool isInSpan = parameter >= knotArray[degree - 1] && parameter <= knotArray[degree];
    const bool isFirstClamped = isInSpan && parameter == knotArray[0];
    const bool isLastClamped = isInSpan && parameter == knotArray[2 * degree - 1];
    const bool usesBasis = (derivativeRequest > 0 || degree > 3) && isInSpan;
    if (derivativeRequest == 0 && (isFirstClamped || isLastClamped)) {
        if (isLastClamped) {
            std::memmove(&poles, &poles + static_cast<size_t>(degree) * dimension,
                static_cast<size_t>(dimension) * sizeof(double));
        }
        return;
    }
    if (derivativeRequest == 0 && !usesBasis) {
        evaluateDeBoor(parameter, degree, knots, dimension, poles);
        return;
    }
    if (derivativeRequest < 0) {
        return;
    }
    const int derivativeOrder = java::Math::min(derivativeRequest, degree);
    // At a clamped endpoint, only adjacent poles contribute to the requested derivatives.
    const int firstPole = isLastClamped ? degree - derivativeOrder : 0;
    const int numberOfWorkingPoles = (isFirstClamped || isLastClamped ? derivativeOrder : degree) + 1;
    const size_t poleSize = static_cast<size_t>(dimension);
    const size_t numberOfCoordinates = static_cast<size_t>(degree + 1) * poleSize;
    const size_t numberOfKnots = static_cast<size_t>(2 * (degree + 1));
    double localKnotData[2 * (getMaximumDegree() + 1)];
    RangedArray<double> knotDataStorage = numberOfKnots <= 2 * (getMaximumDegree() + 1)
        ? RangedArray<double>(localKnotData, numberOfKnots)
        : RangedArray<double>(numberOfKnots);
    double* const knotData = knotDataStorage.getData();
    knotData[0] = knotArray[0];
    std::memcpy(knotData + 1, knotArray, static_cast<size_t>(2 * degree) * sizeof(double));
    knotData[2 * degree + 1] = knotArray[2 * degree - 1];
    const int firstBasisRow = degree + 1 - derivativeOrder;
    const size_t sizeOfBasis =
        usesBasis && !isFirstClamped && !isLastClamped ? static_cast<size_t>(derivativeOrder + 1) * (degree + 1) : 0;
    double localBasisData[4 * (getMaximumDegree() + 1)];
    RangedArray<double> basisDataStorage = sizeOfBasis <= 4 * (getMaximumDegree() + 1)
        ? RangedArray<double>(localBasisData, sizeOfBasis)
        : RangedArray<double>(sizeOfBasis);
    double* const basisData = basisDataStorage.getData();
    bool hasBasis = false;
    double noBasis = 0.0;
    RangedArray2D<double> basis(sizeOfBasis != 0 ? basisData[0] : noBasis, firstBasisRow, degree + 1, 1, degree + 1);
    if (sizeOfBasis != 0) {
        // Derivative control polygons share the basis for every lower degree.
        const RangedArray<double> flatKnots(knotData[0], 1, 2 * (degree + 1));
        int firstBasis = 0;
        hasBasis = BSplineBasisRecurrence::evaluateBSplineBasis<true>(
                       0, degree + 1, flatKnots, parameter, firstBasis, basis, false) == 0;
    }
    double localOrigin[4 * (getMaximumDegree() + 1)];
    RangedArray<double> originStorage = poleSize <= 4 * (getMaximumDegree() + 1)
        ? RangedArray<double>(localOrigin, poleSize)
        : RangedArray<double>(poleSize);
    double* const origin = originStorage.getData();
    double localResult[4 * (getMaximumDegree() + 1)];
    RangedArray<double> resultStorage = poleSize <= 4 * (getMaximumDegree() + 1)
        ? RangedArray<double>(localResult, poleSize)
        : RangedArray<double>(poleSize);
    double* const result = resultStorage.getData();
    double localWorkPoles[4 * (getMaximumDegree() + 1)];
    RangedArray<double> workPolesStorage;
    double* workPoles = nullptr;
    // Differentiation already leaves the constant control polygon at the highest order.
    for (int derivative = 0; derivative < degree && derivative <= derivativeOrder; ++derivative) {
        const int currentDegree = degree - derivative;
        bool hasValue = false;
        if (hasBasis) {
            const size_t numberOfPoles = static_cast<size_t>(currentDegree) + 1;
            // Reserve room for every weighted pole and the restored origin.
            const double limit = java::Double::MAX_VALUE / static_cast<double>(numberOfPoles + 1);
            hasValue = true;
            for (size_t coordinateIndex = 0; hasValue && coordinateIndex < numberOfPoles * poleSize;
                 ++coordinateIndex) {
                hasValue = std::abs((&poles)[coordinateIndex]) <= limit;
            }
            if (hasValue) {
                BSplineBasisRecurrence::controlPolygonOrigin(
                    numberOfPoles, poleSize,
                    [&](size_t poleIndex, size_t coordinate) -> double& {
                        return (&poles)[poleIndex * poleSize + coordinate];
                    },
                    &origin[0]);
                evaluateControlPolygon(
                    static_cast<size_t>(currentDegree), poleSize, &poles, &basis(currentDegree + 1, 1), origin, result);
            }
        } else if (isFirstClamped || isLastClamped) {
            const size_t poleIndex = isFirstClamped ? 0 : static_cast<size_t>(currentDegree);
            std::memcpy(&result[0], &poles + poleIndex * poleSize, poleSize * sizeof(double));
            hasValue = true;
        }
        double* resultData = &result[0];
        if (!hasValue && derivativeOrder == 0) {
            evaluateDeBoor(parameter, degree, knots, dimension, poles);
            return;
        }
        if (!hasValue) {
            if (workPoles == nullptr) {
                workPoles = localWorkPoles;
                if (numberOfCoordinates > 4 * (getMaximumDegree() + 1)) {
                    workPolesStorage = RangedArray<double>(numberOfCoordinates);
                    workPoles = workPolesStorage.getData();
                }
            }
            std::memcpy(&workPoles[0], &poles, static_cast<size_t>(currentDegree + 1) * poleSize * sizeof(double));
            evaluateDeBoor(parameter, currentDegree, knotData[derivative + 1], dimension, workPoles[0]);
            resultData = &workPoles[0];
        }
        if (derivativeOrder == 0) {
            std::memcpy(&poles, resultData, poleSize * sizeof(double));
            return;
        }
        if (derivative < derivativeOrder) {
            computePolesOfDerivative(currentDegree, knotData[derivative + firstPole], dimension,
                numberOfWorkingPoles - derivative, 1, (&poles)[static_cast<size_t>(firstPole) * poleSize]);
        }
        // Differentiation frees the last pole for the current result.
        std::memcpy(&poles + static_cast<size_t>(currentDegree) * poleSize, resultData, poleSize * sizeof(double));
    }
    // Results were stored from the last pole to the first pole.
    const size_t numberOfPairs = static_cast<size_t>(java::Math::min(derivativeOrder + 1, (degree + 1) / 2));
    for (size_t poleIndex = 0; poleIndex < numberOfPairs; ++poleIndex) {
        double* const firstPole = &poles + poleIndex * poleSize;
        double* const lastPole = &poles + (static_cast<size_t>(degree) - poleIndex) * poleSize;
        for (size_t coordinate = 0; coordinate < poleSize; ++coordinate) {
            const double firstCoordinate = firstPole[coordinate];
            firstPole[coordinate] = lastPole[coordinate];
            lastPole[coordinate] = firstCoordinate;
        }
    }
}

void
BSplineCurveAlgorithms::evaluate(const double parameter, const bool periodic, const int derivativeRequest,
    int& extrapolationMode, const int degree, const RangedArray<double>& flatKnots, const int dimension, double& poles,
    double& weights, double& polesResults, double& weightsResults)
{
    int derivativeRow;
    int functionIndex;
    int coordinate = 0;
    int resultIndex;
    int poleIndex;
    int modulus;
    int isExtrapolating[2];
    int order = degree + 1;
    int firstNonZeroBsplineIndex;
    int localRequest = derivativeRequest;
    double* polesArray = &poles;
    double* weightsArray = &weights;
    int* extrapolationModes = &extrapolationMode;
    double* poleResultArray = &polesResults;
    double* weightResultArray = &weightsResults;
    double localParameter = parameter;
    isExtrapolating[0] = isExtrapolating[1] = 0;
    //
    // check if we are extrapolating to a degree which is smaller than
    // the degree of the Bspline
    //
    if (periodic) {
        double period = flatKnots(flatKnots.getUpper() - 1) - flatKnots(2);

        while (localParameter > flatKnots(flatKnots.getUpper() - 1)) {
            localParameter -= period;
        }

        while (localParameter < flatKnots(2)) {
            localParameter += period;
        }
    }
    if (parameter < flatKnots(2) && localRequest < extrapolationModes[0] && extrapolationModes[0] < degree) {
        localRequest = extrapolationModes[0];
        localParameter = flatKnots(2);
        isExtrapolating[0] = 1;
    }
    if (parameter > flatKnots(flatKnots.getUpper() - 1) && localRequest < extrapolationModes[1] &&
        extrapolationModes[1] < degree) {
        localRequest = extrapolationModes[1];
        localParameter = flatKnots(flatKnots.getUpper() - 1);
        isExtrapolating[1] = 1;
    }
    double parameterOffset = parameter - localParameter;
    if (localRequest >= order) {
        localRequest = degree;
    }
    if (periodic) {
        modulus = flatKnots.getLength() - degree - 1;
    } else {
        modulus = flatKnots.getLength() - degree;
    }

    BSplineCurveLocalBasis bsplineBasis(localRequest, order);
    int errorCode = BSplineCurveAlgorithms::evaluateBSplineBasis(
        localRequest, order, flatKnots, localParameter, firstNonZeroBsplineIndex, bsplineBasis.getTable());
    if (errorCode != 0) {
        return;
    }
    if (isExtrapolating[0] == 0 && isExtrapolating[1] == 0) {
        resultIndex = 0;
        int weightIndex = 0;

        for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
            poleIndex = firstNonZeroBsplineIndex;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                poleResultArray[resultIndex + coordinate] = 0.0e0;
            }
            weightResultArray[weightIndex] = 0.0e0;

            for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    poleResultArray[resultIndex + coordinate] += polesArray[(poleIndex - 1) * dimension + coordinate] *
                        weightsArray[poleIndex - 1] * bsplineBasis(derivativeRow, functionIndex);
                }
                weightResultArray[weightIndex] +=
                    weightsArray[poleIndex - 1] * bsplineBasis(derivativeRow, functionIndex);

                poleIndex = poleIndex % modulus;
                poleIndex += 1;
            }
            resultIndex += dimension;
            weightIndex += 1;
        }
    } else {
        //
        //  store Taylor expansion in taylorCoefficients
        //
        int newRequest = derivativeRequest;
        if (newRequest > degree) {
            newRequest = degree;
        }
        RangedArray<double> taylorCoefficientsStorage(static_cast<size_t>(localRequest + 1) * dimension);
        double* const taylorCoefficients = taylorCoefficientsStorage.getData();
        resultIndex = 0;
        double inverseFactorial = 1.0e0;

        for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
            poleIndex = firstNonZeroBsplineIndex;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                taylorCoefficients[resultIndex + coordinate] = 0.0e0;
            }

            for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] +=
                        polesArray[(poleIndex - 1) * dimension + coordinate] * weightsArray[poleIndex - 1] *
                        bsplineBasis(derivativeRow, functionIndex);
                }
                poleIndex = poleIndex % modulus;
                poleIndex += 1;
            }

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                taylorCoefficients[resultIndex + coordinate] *= inverseFactorial;
            }
            resultIndex += dimension;
            inverseFactorial /= (double)derivativeRow;
        }
        PolynomialAlgorithms::evaluatePolynomial(
            parameterOffset, newRequest, localRequest, dimension, taylorCoefficients[0], polesResults);
        resultIndex = 0;
        inverseFactorial = 1.0e0;

        for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
            poleIndex = firstNonZeroBsplineIndex;
            taylorCoefficients[resultIndex] = 0.0e0;

            for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                taylorCoefficients[resultIndex] +=
                    weightsArray[poleIndex - 1] * bsplineBasis(derivativeRow, functionIndex);
                poleIndex = poleIndex % modulus;
                poleIndex += 1;
            }
            taylorCoefficients[resultIndex] *= inverseFactorial;
            resultIndex += 1;
            inverseFactorial /= (double)derivativeRow;
        }
        PolynomialAlgorithms::evaluatePolynomial(
            parameterOffset, newRequest, localRequest, 1, taylorCoefficients[0], weightsResults);
    }
}

void
BSplineCurveAlgorithms::evaluate(const double parameter, const bool periodic, const int derivativeRequest,
    int& extrapolationMode, const int degree, const RangedArray<double>& flatKnots, const int dimension, double& poles,
    double& results)
{
    int derivativeRow;
    int functionIndex;
    int coordinate;
    int resultIndex;
    int poleIndex;
    int modulus;
    int isExtrapolating[2];
    int order = degree + 1;
    int firstNonZeroBsplineIndex;
    int localRequest = derivativeRequest;

    double* polesArray = &poles;
    int* extrapolationModes = &extrapolationMode;
    double* resultArray = &results;
    double localParameter = parameter;
    isExtrapolating[0] = isExtrapolating[1] = 0;
    //
    // check if we are extrapolating to a degree which is smaller than
    // the degree of the Bspline
    //
    if (periodic) {
        double period = flatKnots(flatKnots.getUpper() - 1) - flatKnots(2);

        while (localParameter > flatKnots(flatKnots.getUpper() - 1)) {
            localParameter -= period;
        }

        while (localParameter < flatKnots(2)) {
            localParameter += period;
        }
    }
    if (parameter < flatKnots(2) && localRequest < extrapolationModes[0] && extrapolationModes[0] < degree) {
        localRequest = extrapolationModes[0];
        localParameter = flatKnots(2);
        isExtrapolating[0] = 1;
    }
    if (parameter > flatKnots(flatKnots.getUpper() - 1) && localRequest < extrapolationModes[1] &&
        extrapolationModes[1] < degree) {
        localRequest = extrapolationModes[1];
        localParameter = flatKnots(flatKnots.getUpper() - 1);
        isExtrapolating[1] = 1;
    }
    double parameterOffset = parameter - localParameter;
    if (localRequest >= order) {
        localRequest = degree;
    }

    if (periodic) {
        modulus = flatKnots.getLength() - degree - 1;
    } else {
        modulus = flatKnots.getLength() - degree;
    }

    BSplineCurveLocalBasis bsplineBasis(localRequest, order);

    int errorCode = BSplineCurveAlgorithms::evaluateBSplineBasis(
        localRequest, order, flatKnots, localParameter, firstNonZeroBsplineIndex, bsplineBasis.getTable());
    if (errorCode != 0) {
        return;
    }
    if (isExtrapolating[0] == 0 && isExtrapolating[1] == 0) {
        resultIndex = 0;

        for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
            poleIndex = firstNonZeroBsplineIndex;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                resultArray[resultIndex + coordinate] = 0.0e0;
            }

            for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    resultArray[resultIndex + coordinate] += polesArray[(poleIndex - 1) * dimension + coordinate] *
                        bsplineBasis(derivativeRow, functionIndex);
                }
                poleIndex = poleIndex % modulus;
                poleIndex += 1;
            }
            resultIndex += dimension;
        }
    } else {
        //
        //  store Taylor expansion in taylorCoefficients
        //
        int newRequest = derivativeRequest;
        if (newRequest > degree) {
            newRequest = degree;
        }
        RangedArray<double> taylorCoefficientsStorage(static_cast<size_t>(localRequest + 1) * dimension);
        double* const taylorCoefficients = taylorCoefficientsStorage.getData();

        resultIndex = 0;
        double inverseFactorial = 1.0e0;

        for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
            poleIndex = firstNonZeroBsplineIndex;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                taylorCoefficients[resultIndex + coordinate] = 0.0e0;
            }

            for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] +=
                        polesArray[(poleIndex - 1) * dimension + coordinate] *
                        bsplineBasis(derivativeRow, functionIndex);
                }
                poleIndex = poleIndex % modulus;
                poleIndex += 1;
            }

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                taylorCoefficients[resultIndex + coordinate] *= inverseFactorial;
            }
            resultIndex += dimension;
            inverseFactorial /= (double)derivativeRow;
        }
        PolynomialAlgorithms::evaluatePolynomial(
            parameterOffset, newRequest, localRequest, dimension, taylorCoefficients[0], results);
    }
}

void
BSplineCurveAlgorithms::reverse(RangedArray<Vector2Dd>& poles, const int last)
{
    _BSplineCurveComputation::reverse(poles, last);
}

void
BSplineCurveAlgorithms::computePoint(const double parameter, const int index, const int degree, const bool periodic,
    const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>* multiplicities, Vector2Dd& point)
{
    _BSplineCurveComputation::computePoint<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point);
}

void
BSplineCurveAlgorithms::computeUpToFirstDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
    Vector2Dd& firstDerivative)
{
    _BSplineCurveComputation::computeUpToFirstDerivative<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative);
}

void
BSplineCurveAlgorithms::computeUpToSecondDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
    Vector2Dd& firstDerivative, Vector2Dd& secondDerivative)
{
    _BSplineCurveComputation::computeUpToSecondDerivative<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(parameter,
        index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative);
}

void
BSplineCurveAlgorithms::computeUpToThirdDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
    Vector2Dd& firstDerivative, Vector2Dd& secondDerivative, Vector2Dd& thirdDerivative)
{
    _BSplineCurveComputation::computeUpToThirdDerivative<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(parameter,
        index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative,
        thirdDerivative);
}

void
BSplineCurveAlgorithms::computeDerivative(const double parameter, const int derivativeOrder, const int index,
    const int degree, const bool periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& derivative)
{
    _BSplineCurveComputation::computeDerivative<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(
        parameter, derivativeOrder, index, degree, periodic, poles, weights, knots, multiplicities, derivative);
}

// methods for 1 dimensional BSplines
void
BSplineCurveAlgorithms::buildEvaluationPoles(const int degree, const int index, const RangedArray<double>& poles,
    const RangedArray<double>* weights, double& localPoles)
{
    _BSplineCurveComputation::buildEvaluationPoles<double, double, RangedArray<double>, 1>(
        degree, index, poles, weights, localPoles);
}

void
BSplineCurveAlgorithms::computePoint(const double parameter, const int index, const int degree, const bool periodic,
    const RangedArray<double>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>* multiplicities, double& point)
{
    _BSplineCurveComputation::computePoint<double, double, RangedArray<double>, 1>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point);
}

void
BSplineCurveAlgorithms::computeUpToFirstDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point, double& firstDerivative)
{
    _BSplineCurveComputation::computeUpToFirstDerivative<double, double, RangedArray<double>, 1>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative);
}

void
BSplineCurveAlgorithms::computeUpToSecondDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point, double& firstDerivative,
    double& secondDerivative)
{
    _BSplineCurveComputation::computeUpToSecondDerivative<double, double, RangedArray<double>, 1>(parameter, index,
        degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative);
}

void
BSplineCurveAlgorithms::computeUpToThirdDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point, double& firstDerivative,
    double& secondDerivative, double& thirdDerivative)
{
    _BSplineCurveComputation::computeUpToThirdDerivative<double, double, RangedArray<double>, 1>(parameter, index,
        degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative,
        thirdDerivative);
}

void
BSplineCurveAlgorithms::computeDerivative(const double parameter, const int derivativeOrder, const int index,
    const int degree, const bool periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& derivative)
{
    _BSplineCurveComputation::computeDerivative<double, double, RangedArray<double>, 1>(
        parameter, derivativeOrder, index, degree, periodic, poles, weights, knots, multiplicities, derivative);
}

int
BSplineCurveAlgorithms::evaluateBSplineBasis(const int derivativeRequest, const int order,
    const RangedArray<double>& flatKnots, const double parameter, int& firstIndex, RangedArray2D<double>& basis,
    const bool periodic)
{
    return BSplineBasisRecurrence::evaluateBSplineBasis<false>(
        derivativeRequest, order, flatKnots, parameter, firstIndex, basis, periodic);
}

void
BSplineCurveAlgorithms::reverse(RangedArray<Vector3Dd>& poles, const int last)
{
    _BSplineCurveComputation::reverse(poles, last);
}

void
BSplineCurveAlgorithms::computePoint(const double parameter, const int index, const int degree, const bool periodic,
    const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>* multiplicities, Vector3Dd& point)
{
    _BSplineCurveComputation::computePoint<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point);
}

void
BSplineCurveAlgorithms::computeUpToFirstDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
    Vector3Dd& firstDerivative)
{
    _BSplineCurveComputation::computeUpToFirstDerivative<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(
        parameter, index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative);
}

void
BSplineCurveAlgorithms::computeUpToSecondDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
    Vector3Dd& firstDerivative, Vector3Dd& secondDerivative)
{
    _BSplineCurveComputation::computeUpToSecondDerivative<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(parameter,
        index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative);
}

void
BSplineCurveAlgorithms::computeUpToThirdDerivative(const double parameter, const int index, const int degree,
    const bool periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
    Vector3Dd& firstDerivative, Vector3Dd& secondDerivative, Vector3Dd& thirdDerivative)
{
    _BSplineCurveComputation::computeUpToThirdDerivative<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(parameter,
        index, degree, periodic, poles, weights, knots, multiplicities, point, firstDerivative, secondDerivative,
        thirdDerivative);
}

void
BSplineCurveAlgorithms::computeDerivative(const double parameter, const int derivativeOrder, const int index,
    const int degree, const bool periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& derivative)
{
    _BSplineCurveComputation::computeDerivative<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(
        parameter, derivativeOrder, index, degree, periodic, poles, weights, knots, multiplicities, derivative);
}

void
BSplineCurveAlgorithms::computePoint(
    const double parameter, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, Vector3Dd& point)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computePoint(
        parameter, 1, degree, false, poles, weights, bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point);
}

void
BSplineCurveAlgorithms::computePoint(
    const double parameter, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, Vector2Dd& point)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computePoint(
        parameter, 1, degree, false, poles, weights, bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point);
}

void
BSplineCurveAlgorithms::computeUpToFirstDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToFirstDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative);
}

void
BSplineCurveAlgorithms::computeUpToFirstDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToFirstDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative);
}

void
BSplineCurveAlgorithms::computeUpToSecondDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToSecondDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative, secondDerivative);
}

void
BSplineCurveAlgorithms::computeUpToSecondDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative, Vector2Dd& secondDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToSecondDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative, secondDerivative);
}

void
BSplineCurveAlgorithms::computeUpToThirdDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative,
    Vector3Dd& thirdDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToThirdDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative, secondDerivative,
        thirdDerivative);
}

void
BSplineCurveAlgorithms::computeUpToThirdDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative, Vector2Dd& secondDerivative,
    Vector2Dd& thirdDerivative)
{
    const int degree = poles.getLength() - 1;
    _BSplineCurveKnotArrays<2> bezierKnots(degree);
    BSplineCurveAlgorithms::computeUpToThirdDerivative(parameter, 1, degree, false, poles, weights,
        bezierKnots.getKnot(), &bezierKnots.getMultiplicity(), point, firstDerivative, secondDerivative,
        thirdDerivative);
}
