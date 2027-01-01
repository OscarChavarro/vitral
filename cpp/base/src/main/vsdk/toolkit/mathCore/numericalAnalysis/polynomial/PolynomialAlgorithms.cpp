// Created on: 1995-08-28
// Created by: Laurent BOURESCHE

#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialEvaluation.h"

// To convert points array into Real ..

void
PolynomialAlgorithms::copyPolesToCoordinates(const RangedArray<Vector2Dd>& poles, RangedArray<double>& poleCoordinates)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        const Vector2Dd& point = poles(poleIndex);
        poleCoordinates(coordinateIndex) = point.x();
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.y();
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyPolesToCoordinates(
    const RangedArray<Vector2Dd>& poles, const RangedArray<double>& weights, RangedArray<double>& poleCoordinates)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        double weight = weights(poleIndex);
        const Vector2Dd& point = poles(poleIndex);
        poleCoordinates(coordinateIndex) = point.x() * weight;
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.y() * weight;
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = weight;
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates, RangedArray<Vector2Dd>& poles)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        Vector2Dd& point = poles(poleIndex);
        point = point.withX(poleCoordinates(coordinateIndex));
        coordinateIndex++;
        point = point.withY(poleCoordinates(coordinateIndex));
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyCoordinatesToPoles(
    const RangedArray<double>& poleCoordinates, RangedArray<Vector2Dd>& poles, RangedArray<double>& weights)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        double weight = poleCoordinates(coordinateIndex + 2);
        weights(poleIndex) = weight;
        Vector2Dd& point = poles(poleIndex);
        point = point.withX(poleCoordinates(coordinateIndex) / weight);
        coordinateIndex++;
        point = point.withY(poleCoordinates(coordinateIndex) / weight);
        coordinateIndex++;
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyPolesToCoordinates(const RangedArray<Vector3Dd>& poles, RangedArray<double>& poleCoordinates)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        const Vector3Dd& point = poles(poleIndex);
        poleCoordinates(coordinateIndex) = point.x();
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.y();
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.z();
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyPolesToCoordinates(
    const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights, RangedArray<double>& poleCoordinates)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        double weight = weights(poleIndex);
        const Vector3Dd& point = poles(poleIndex);
        poleCoordinates(coordinateIndex) = point.x() * weight;
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.y() * weight;
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = point.z() * weight;
        coordinateIndex++;
        poleCoordinates(coordinateIndex) = weight;
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates, RangedArray<Vector3Dd>& poles)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        Vector3Dd& point = poles(poleIndex);
        point = point.withX(poleCoordinates(coordinateIndex));
        coordinateIndex++;
        point = point.withY(poleCoordinates(coordinateIndex));
        coordinateIndex++;
        point = point.withZ(poleCoordinates(coordinateIndex));
        coordinateIndex++;
    }
}

void
PolynomialAlgorithms::copyCoordinatesToPoles(
    const RangedArray<double>& poleCoordinates, RangedArray<Vector3Dd>& poles, RangedArray<double>& weights)
{
    int coordinateIndex = poleCoordinates.getLower();
    int lowerIndex = poles.getLower();
    int upperIndex = poles.getUpper();

    for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
        double weight = poleCoordinates(coordinateIndex + 3);
        weights(poleIndex) = weight;
        Vector3Dd& point = poles(poleIndex);
        point = point.withX(poleCoordinates(coordinateIndex) / weight);
        coordinateIndex++;
        point = point.withY(poleCoordinates(coordinateIndex) / weight);
        coordinateIndex++;
        point = point.withZ(poleCoordinates(coordinateIndex) / weight);
        coordinateIndex++;
        coordinateIndex++;
    }
}

namespace {
// Triangle of Pascal: the row n has the binomial coefficients C(n, k), with k from 0 to n
constexpr int BINOMIAL_COEFFICIENTS[PolynomialAlgorithms::MAXIMUM_DEGREE + 1][PolynomialAlgorithms::MAXIMUM_DEGREE +
    1] = {{1}, {1, 1}, {1, 2, 1}, {1, 3, 3, 1}, {1, 4, 6, 4, 1}, {1, 5, 10, 10, 5, 1}, {1, 6, 15, 20, 15, 6, 1},
    {1, 7, 21, 35, 35, 21, 7, 1}, {1, 8, 28, 56, 70, 56, 28, 8, 1}, {1, 9, 36, 84, 126, 126, 84, 36, 9, 1},
    {1, 10, 45, 120, 210, 252, 210, 120, 45, 10, 1}, {1, 11, 55, 165, 330, 462, 462, 330, 165, 55, 11, 1},
    {1, 12, 66, 220, 495, 792, 924, 792, 495, 220, 66, 12, 1},
    {1, 13, 78, 286, 715, 1287, 1716, 1716, 1287, 715, 286, 78, 13, 1},
    {1, 14, 91, 364, 1001, 2002, 3003, 3432, 3003, 2002, 1001, 364, 91, 14, 1},
    {1, 15, 105, 455, 1365, 3003, 5005, 6435, 6435, 5005, 3003, 1365, 455, 105, 15, 1},
    {1, 16, 120, 560, 1820, 4368, 8008, 11440, 12870, 11440, 8008, 4368, 1820, 560, 120, 16, 1},
    {1, 17, 136, 680, 2380, 6188, 12376, 19448, 24310, 24310, 19448, 12376, 6188, 2380, 680, 136, 17, 1},
    {1, 18, 153, 816, 3060, 8568, 18564, 31824, 43758, 48620, 43758, 31824, 18564, 8568, 3060, 816, 153, 18, 1},
    {1, 19, 171, 969, 3876, 11628, 27132, 50388, 75582, 92378, 92378, 75582, 50388, 27132, 11628, 3876, 969, 171, 19,
        1},
    {1, 20, 190, 1140, 4845, 15504, 38760, 77520, 125970, 167960, 184756, 167960, 125970, 77520, 38760, 15504, 4845,
        1140, 190, 20, 1},
    {1, 21, 210, 1330, 5985, 20349, 54264, 116280, 203490, 293930, 352716, 352716, 293930, 203490, 116280, 54264, 20349,
        5985, 1330, 210, 21, 1},
    {1, 22, 231, 1540, 7315, 26334, 74613, 170544, 319770, 497420, 646646, 705432, 646646, 497420, 319770, 170544,
        74613, 26334, 7315, 1540, 231, 22, 1},
    {1, 23, 253, 1771, 8855, 33649, 100947, 245157, 490314, 817190, 1144066, 1352078, 1352078, 1144066, 817190, 490314,
        245157, 100947, 33649, 8855, 1771, 253, 23, 1},
    {1, 24, 276, 2024, 10626, 42504, 134596, 346104, 735471, 1307504, 1961256, 2496144, 2704156, 2496144, 1961256,
        1307504, 735471, 346104, 134596, 42504, 10626, 2024, 276, 24, 1},
    {1, 25, 300, 2300, 12650, 53130, 177100, 480700, 1081575, 2042975, 3268760, 4457400, 5200300, 5200300, 4457400,
        3268760, 2042975, 1081575, 480700, 177100, 53130, 12650, 2300, 300, 25, 1}};
} // namespace

double
PolynomialAlgorithms::getBinomialCoefficient(const int total, const int chosen)
{
    return double(BINOMIAL_COEFFICIENTS[total][chosen]);
}

// Auxiliary template functions used for optimized evaluation of polynome
// and its derivatives for smaller dimensions of the polynome.
// Uses local arrays to enable register allocation and avoids memcpy/memset.

namespace {
// Maximum dimension for optimized template dispatch
constexpr int MAXIMUM_OPTIMIZED_DIMENSION = 15;

// Evaluation of only value using local array (register-friendly).
// Writes to output only at the end.
template <int Dimension>
inline void
evaluateValues(double* result, const double* coefficients, int degree, double parameter)
{
    double values[Dimension];
    PolynomialEvaluation::evaluatePolynomialValue(
        static_cast<size_t>(java::Math::max(degree, 0)), static_cast<size_t>(Dimension), parameter,
        [&](size_t step) { return coefficients - step * Dimension; }, values);

    for (int component = 0; component < Dimension; ++component) {
        result[component] = values[component];
    }
}

// Evaluation of value and first derivative using local arrays.
// Fuses derivative and value loops to read each value only once per iteration.
template <int Dimension>
inline void
evaluateUpToFirstDerivatives(double* result, const double* coefficients, int degree, double parameter)
{
    double values[Dimension];
    double firstDerivatives[Dimension];

    for (int component = 0; component < Dimension; ++component) {
        values[component] = coefficients[component];
        firstDerivatives[component] = 0.0;
    }

    const double* stepCoefficients = coefficients;
    for (int step = 0; step < degree; ++step) {
        stepCoefficients -= Dimension;
        for (int component = 0; component < Dimension; ++component) {
            const double value = values[component];
            firstDerivatives[component] = firstDerivatives[component] * parameter + value;
            values[component] = value * parameter + stepCoefficients[component];
        }
    }

    for (int component = 0; component < Dimension; ++component) {
        result[component] = values[component];
        result[Dimension + component] = firstDerivatives[component];
    }
}

// Evaluation of value and first and second derivatives using local arrays.
// Fuses all three loops for better cache utilization.
template <int Dimension>
inline void
evaluateUpToSecondDerivatives(double* result, const double* coefficients, int degree, double parameter)
{
    double values[Dimension];
    double firstDerivatives[Dimension];
    double secondDerivatives[Dimension];

    for (int component = 0; component < Dimension; ++component) {
        values[component] = coefficients[component];
        firstDerivatives[component] = 0.0;
        secondDerivatives[component] = 0.0;
    }

    const double* stepCoefficients = coefficients;
    for (int step = 0; step < degree; ++step) {
        stepCoefficients -= Dimension;
        for (int component = 0; component < Dimension; ++component) {
            const double firstDerivative = firstDerivatives[component];
            const double value = values[component];
            secondDerivatives[component] = secondDerivatives[component] * parameter + firstDerivative * 2.0;
            firstDerivatives[component] = firstDerivative * parameter + value;
            values[component] = value * parameter + stepCoefficients[component];
        }
    }

    for (int component = 0; component < Dimension; ++component) {
        result[component] = values[component];
        result[Dimension + component] = firstDerivatives[component];
        result[2 * Dimension + component] = secondDerivatives[component];
    }
}

// Runtime evaluation for dimension > MAXIMUM_OPTIMIZED_DIMENSION (value only)
inline void
evaluateValuesOfAnyDimension(double* result, const double* coefficients, int degree, double parameter, int dimension)
{
    const size_t numberOfComponents = static_cast<size_t>(java::Math::max(dimension, 0));
    PolynomialEvaluation::evaluatePolynomialValue(
        static_cast<size_t>(java::Math::max(degree, 0)), numberOfComponents, parameter,
        [&](size_t step) { return coefficients - step * numberOfComponents; }, result);
}

// Runtime evaluation for dimension > MAXIMUM_OPTIMIZED_DIMENSION (value + 1st derivative)
inline void
evaluateUpToFirstDerivativesOfAnyDimension(
    double* result, const double* coefficients, int degree, double parameter, int dimension)
{
    // Keep coefficient traversal contiguous and retain coefficients until
    // each component block is complete, including in-place evaluation.
    constexpr size_t blockDimension = 32;
    const size_t numberOfComponents = static_cast<size_t>(dimension);
    const size_t numberOfSteps = static_cast<size_t>(degree);
    double values[blockDimension];
    double derivatives[blockDimension];
    for (size_t blockStart = 0; blockStart < numberOfComponents; blockStart += blockDimension) {
        const size_t numberOfBlockComponents =
            numberOfComponents - blockStart < blockDimension ? numberOfComponents - blockStart : blockDimension;
        for (size_t component = 0; component < numberOfBlockComponents; ++component) {
            values[component] = coefficients[blockStart + component];
            derivatives[component] = 0.0;
        }

        const double* stepCoefficients = coefficients + blockStart;
        for (size_t step = 0; step < numberOfSteps; ++step) {
            stepCoefficients -= numberOfComponents;
            for (size_t component = 0; component < numberOfBlockComponents; ++component) {
                const double value = values[component];
                derivatives[component] = derivatives[component] * parameter + value;
                values[component] = value * parameter + stepCoefficients[component];
            }
        }
        for (size_t component = 0; component < numberOfBlockComponents; ++component) {
            result[blockStart + component] = values[component];
            result[numberOfComponents + blockStart + component] = derivatives[component];
        }
    }
}

// Runtime evaluation for dimension > MAXIMUM_OPTIMIZED_DIMENSION (value + 1st + 2nd derivatives)
inline void
evaluateUpToSecondDerivativesOfAnyDimension(
    double* result, const double* coefficients, int degree, double parameter, int dimension)
{
    double* values = result;
    double* firstDerivatives = result + dimension;
    double* secondDerivatives = result + 2 * dimension;

    for (int component = 0; component < dimension; ++component) {
        values[component] = coefficients[component];
        firstDerivatives[component] = 0.0;
        secondDerivatives[component] = 0.0;
    }

    const double* stepCoefficients = coefficients;
    for (int step = 0; step < degree; ++step) {
        stepCoefficients -= dimension;
        for (int component = 0; component < dimension; ++component) {
            const double firstDerivative = firstDerivatives[component];
            const double value = values[component];
            secondDerivatives[component] = secondDerivatives[component] * parameter + firstDerivative * 2.0;
            firstDerivatives[component] = firstDerivative * parameter + value;
            values[component] = value * parameter + stepCoefficients[component];
        }
    }
}

// Evaluation with a number of dimensions known when compiling
using PolynomialEvaluator = void (*)(double*, const double*, int, double);

// Evaluators for dimensions 1..15
constexpr PolynomialEvaluator VALUE_EVALUATORS[MAXIMUM_OPTIMIZED_DIMENSION] = {evaluateValues<1>, evaluateValues<2>,
    evaluateValues<3>, evaluateValues<4>, evaluateValues<5>, evaluateValues<6>, evaluateValues<7>, evaluateValues<8>,
    evaluateValues<9>, evaluateValues<10>, evaluateValues<11>, evaluateValues<12>, evaluateValues<13>,
    evaluateValues<14>, evaluateValues<15>};

constexpr PolynomialEvaluator FIRST_DERIVATIVE_EVALUATORS[MAXIMUM_OPTIMIZED_DIMENSION] = {
    evaluateUpToFirstDerivatives<1>, evaluateUpToFirstDerivatives<2>, evaluateUpToFirstDerivatives<3>,
    evaluateUpToFirstDerivatives<4>, evaluateUpToFirstDerivatives<5>, evaluateUpToFirstDerivatives<6>,
    evaluateUpToFirstDerivatives<7>, evaluateUpToFirstDerivatives<8>, evaluateUpToFirstDerivatives<9>,
    evaluateUpToFirstDerivatives<10>, evaluateUpToFirstDerivatives<11>, evaluateUpToFirstDerivatives<12>,
    evaluateUpToFirstDerivatives<13>, evaluateUpToFirstDerivatives<14>, evaluateUpToFirstDerivatives<15>};

constexpr PolynomialEvaluator SECOND_DERIVATIVE_EVALUATORS[MAXIMUM_OPTIMIZED_DIMENSION] = {
    evaluateUpToSecondDerivatives<1>, evaluateUpToSecondDerivatives<2>, evaluateUpToSecondDerivatives<3>,
    evaluateUpToSecondDerivatives<4>, evaluateUpToSecondDerivatives<5>, evaluateUpToSecondDerivatives<6>,
    evaluateUpToSecondDerivatives<7>, evaluateUpToSecondDerivatives<8>, evaluateUpToSecondDerivatives<9>,
    evaluateUpToSecondDerivatives<10>, evaluateUpToSecondDerivatives<11>, evaluateUpToSecondDerivatives<12>,
    evaluateUpToSecondDerivatives<13>, evaluateUpToSecondDerivatives<14>, evaluateUpToSecondDerivatives<15>};

} // namespace

void
PolynomialAlgorithms::evaluatePolynomial(const double parameter, const int derivativeRequest, const int degree,
    const int dimension, const double& polynomialCoefficients, double& results)
//
// the polynomial coefficients are assumed to be stored as follows :
//                                                      0
// [0]                  [dimension -1]                 X     coefficient
//                                                      1
// [dimension]          [dimension + dimension -1]     X     coefficient
//                                                      2
// [2 * dimension]      [2 * dimension + dimension-1]  X     coefficient
//
//   ...................................................
//
//
//                                                      d
// [d * dimension]      [d * dimension + dimension-1]  X     coefficient
//
//  where d is the degree
//
{
    const double* coefficients = &polynomialCoefficients + degree * dimension;
    double* resultArray = &results;

    switch (derivativeRequest) {
        case 1: {
            if (dimension >= 1 && dimension <= MAXIMUM_OPTIMIZED_DIMENSION) {
                FIRST_DERIVATIVE_EVALUATORS[dimension - 1](resultArray, coefficients, degree, parameter);
            } else {
                evaluateUpToFirstDerivativesOfAnyDimension(resultArray, coefficients, degree, parameter, dimension);
            }
            break;
        }
        case 2: {
            if (dimension >= 1 && dimension <= MAXIMUM_OPTIMIZED_DIMENSION) {
                SECOND_DERIVATIVE_EVALUATORS[dimension - 1](resultArray, coefficients, degree, parameter);
            } else {
                evaluateUpToSecondDerivativesOfAnyDimension(resultArray, coefficients, degree, parameter, dimension);
            }
            break;
        }
        default: {
            // General case for derivativeRequest > 2
            const int resultSize = (1 + derivativeRequest) * dimension;
            for (int resultIndex = 0; resultIndex < resultSize; ++resultIndex) {
                resultArray[resultIndex] = 0.0;
            }

            for (int step = 0; step <= degree; ++step) {
                double* derivativeValues = resultArray + resultSize - dimension;
                // Calculating derivatives of the polynomial
                for (int derivativeOrder = derivativeRequest; derivativeOrder > 0; --derivativeOrder) {
                    double* lowerValues = derivativeValues - dimension;
                    for (int component = 0; component < dimension; ++component) {
                        derivativeValues[component] =
                            derivativeValues[component] * parameter + lowerValues[component] * derivativeOrder;
                    }
                    derivativeValues = lowerValues;
                }
                // Calculating the value of the polynomial
                for (int component = 0; component < dimension; ++component) {
                    derivativeValues[component] = derivativeValues[component] * parameter + coefficients[component];
                }
                coefficients -= dimension;
            }
        }
    }
}

void
PolynomialAlgorithms::evaluatePolynomialWithoutDerivatives(const double parameter, const int degree,
    const int dimension, const int degreeDimension, const double& polynomialCoefficients, double& results)
{
    const double* coefficients = &polynomialCoefficients + degreeDimension;
    double* resultArray = &results;

    if (dimension >= 1 && dimension <= MAXIMUM_OPTIMIZED_DIMENSION) {
        VALUE_EVALUATORS[dimension - 1](resultArray, coefficients, degree, parameter);
    } else {
        evaluateValuesOfAnyDimension(resultArray, coefficients, degree, parameter, dimension);
    }
}

// function : This evaluates a polynomial of 2 variables
// purpose  : or its derivative at the requested orders

void
PolynomialAlgorithms::evaluateTwoVariablePolynomial(const double uParameter, const double vParameter,
    const int uDerivativeRequest, const int vDerivativeRequest, const int uDegree, const int vDegree,
    const int dimension, double& polynomialCoefficients, double& results)
//
// the polynomial coefficients are assumed to be stored as follows :
//                                                      0 0
// [0]                  [dimension -1]                 U V    coefficient
//                                                      1 0
// [dimension]          [dimension + dimension -1]     U V    coefficient
//                                                      2 0
// [2 * dimension]      [2 * dimension + dimension-1]  U V    coefficient
//
//   ...................................................
//
//
//                                                      m 0
// [m * dimension]      [m * dimension + dimension-1]  U V    coefficient
//
//  where m = uDegree
//
//                                                           0 1
// [(m+1) * dimension]  [(m+1) * dimension + dimension-1]   U V   coefficient
//
//   ...................................................
//
//                                                          m 1
// [2*m * dimension]      [2*m * dimension + dimension-1]  U V    coefficient
//
//   ...................................................
//
//                                                          m n
// [m*n * dimension]      [m*n * dimension + dimension-1]  U V    coefficient
//
//  where n = vDegree
{
    int uDimension = (vDegree + 1) * dimension;
    int index = uDimension * uDerivativeRequest;
    RangedArray<double> curve(1, uDimension * (uDerivativeRequest + 1));
    RangedArray<double> point(1, dimension * (vDerivativeRequest + 1));
    double* curveArray = (double*)&curve.changeValue(1);
    double* pointArray = (double*)&point.changeValue(1);
    double* resultArray = &results;

    PolynomialAlgorithms::evaluatePolynomial(
        uParameter, uDerivativeRequest, uDegree, uDimension, polynomialCoefficients, curveArray[0]);

    PolynomialAlgorithms::evaluatePolynomial(
        vParameter, vDerivativeRequest, vDegree, dimension, curveArray[index], pointArray[0]);

    index = dimension * vDerivativeRequest;

    for (int component = 0; component < dimension; component++) {
        resultArray[component] = pointArray[index + component];
    }
}

// function : This evaluates the lagrange polynomial and its derivatives
// purpose  : up to the requested order that interpolates a series of
// points of dimension <Dimension> with given assigned parameters

int
PolynomialAlgorithms::evaluateLagrange(const double parameter, const int derivativeRequest, const int degree,
    const int dimension, double& values, double& parameters, double& results)
{
    //
    // the points  are assumed to be stored as follows in the values array :
    //
    // [0]              [dimension -1]                first  point   coefficients
    //
    // [dimension]      [dimension + dimension -1]    second point   coefficients
    //
    // [2 * dimension]  [2 * dimension + dimension-1] third  point   coefficients
    //
    //   ...................................................
    //
    //
    //
    // [d * dimension]  [d * dimension + dimension-1] d + 1 point   coefficients
    //
    //  where d is the degree
    //
    //  The parameterArray stores the parameter value assign to each point in
    //  order described above, that is
    //  [0]   is assign to first  point
    //  [1]   is assign to second point
    //
    int coordinate;
    int rowStart;
    int previousRowStart;
    int returnCode = 0;
    int localRequest = derivativeRequest;
    double* parameterArray = nullptr;
    double difference;
    double* pointsArray = nullptr;
    double* resultArray = nullptr;

    pointsArray = &values;
    parameterArray = &parameters;
    resultArray = &results;
    if (localRequest >= degree) {
        localRequest = degree;
    }
    const size_t numberOfDifferences = static_cast<size_t>(degree + 1) * dimension;
    double localDividedDifferencesArray[64];
    RangedArray<double> dividedDifferencesArrayStorage = numberOfDifferences <= 64
        ? RangedArray<double>(localDividedDifferencesArray, numberOfDifferences)
        : RangedArray<double>(numberOfDifferences);
    double* const dividedDifferencesArray = dividedDifferencesArrayStorage.getData();
    //
    //  Build the divided differences array
    //

    for (int coordinateIndex = 0; coordinateIndex < (degree + 1) * dimension; coordinateIndex++) {
        dividedDifferencesArray[coordinateIndex] = pointsArray[coordinateIndex];
    }

    for (int level = degree; level >= 0; level--) {

        for (int pointIndex = degree; pointIndex > degree - level; pointIndex--) {
            rowStart = pointIndex * dimension;
            previousRowStart = rowStart - dimension;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                dividedDifferencesArray[rowStart + coordinate] -=
                    dividedDifferencesArray[previousRowStart + coordinate];
            }
            difference = parameterArray[pointIndex] - parameterArray[pointIndex - degree - 1 + level];
            if (std::abs(difference) < java::Double::MIN_NORMAL) {
                returnCode = 1;
                return returnCode;
            }
            difference = 1.0e0 / difference;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                dividedDifferencesArray[rowStart + coordinate] *= difference;
            }
        }
    }
    //
    //
    // Evaluate the divided difference array polynomial which expresses as
    //
    //  P(t) = [t1] P + (t - t1) [t1,t2] P + (t - t1)(t - t2)[t1,t2,t3] P + ...
    //         + (t - t1)(t - t2)(t - t3)...(t - td) [t1,t2,...,td+1] P
    //
    // The ith slot in the dividedDifferencesArray is [t1,t2,...,ti+1]
    //
    //
    rowStart = degree * dimension;

    for (coordinate = 0; coordinate < dimension; coordinate++) {
        resultArray[coordinate] = dividedDifferencesArray[rowStart + coordinate];
    }

    for (int coordinateIndex = dimension; coordinateIndex < (localRequest + 1) * dimension; coordinateIndex++) {
        resultArray[coordinateIndex] = 0.0e0;
    }

    for (int pointIndex = degree; pointIndex >= 1; pointIndex--) {
        difference = parameter - parameterArray[pointIndex - 1];

        for (int derivativeOrder = localRequest; derivativeOrder > 0; derivativeOrder--) {
            rowStart = derivativeOrder * dimension;
            previousRowStart = rowStart - dimension;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                resultArray[rowStart + coordinate] *= difference;
                resultArray[rowStart + coordinate] +=
                    resultArray[previousRowStart + coordinate] * (double)derivativeOrder;
            }
        }
        rowStart = (pointIndex - 1) * dimension;

        for (coordinate = 0; coordinate < dimension; coordinate++) {
            resultArray[coordinate] *= difference;
            resultArray[coordinate] += dividedDifferencesArray[rowStart + coordinate];
        }
    }
    return returnCode;
}
