#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasisRecurrence.h"

#include <float.h>
#include <math.h>
#include <string.h>

#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"

int
BSplineBasisRecurrence::weightScaleExponent(double minimumMagnitude, double maximumMagnitude)
{
    int maximumExponent = 0;
    frexp(maximumMagnitude, &maximumExponent);
    if (maximumExponent <= 0) {
        return maximumExponent;
    }
    int minimumExponent = 0;
    frexp(minimumMagnitude, &minimumExponent);
    return Math::max(0, Math::min(maximumExponent, minimumExponent - DBL_MIN_EXP));
}

void
BSplineBasisRecurrence::controlPolygonOrigin(
    const size_t numberOfPoles, const size_t dimension, const double* poles, double* origin)
{
    for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
        double offset = poles[coordinate];
        // Like-signed double coordinates within a factor of two subtract exactly.
        // Other coordinates keep their original values.
        for (size_t poleIndex = 1; offset != 0.0 && poleIndex < numberOfPoles; ++poleIndex) {
            const double value = poles[poleIndex * dimension + coordinate];
            if (offset > 0.0
                    ? (value < 0.5 * offset || 0.5 * value > offset)
                    : (value > 0.5 * offset || 0.5 * value < offset)) {
                offset = 0.0;
                break;
            }
        }
        origin[coordinate] = offset;
    }
}

void
BSplineBasisRecurrence::translateControlPolygon(
    const size_t numberOfPoles, const size_t dimension, double* poles, double* origin)
{
    controlPolygonOrigin(numberOfPoles, dimension, poles, origin);
    for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
        const double offset = origin[coordinate];
        if (offset != 0.0) {
            for (size_t poleIndex = 0; poleIndex < numberOfPoles; ++poleIndex) {
                poles[poleIndex * dimension + coordinate] = poles[poleIndex * dimension + coordinate] - offset;
            }
        }
    }
}

int
BSplineBasisRecurrence::evaluateBSplineBasis(const BOOLEAN localSpanOnly, const int derivativeRequest, const int order,
    const RangedArray<double>& flatKnots, const double parameter, int& firstIndex, RangedArray2D<double>& basis,
    BOOLEAN periodic)
{
    // Rows hold values followed by derivatives; columns hold the nonzero basis functions.
    firstIndex = 0;
    const int localRequest = Math::min(derivativeRequest, order - 1);

    if (!localSpanOnly) {
        if (basis.getLowerCol() != 1 || basis.getUpperCol() < order || basis.getLowerRow() != 1 ||
            basis.getUpperRow() <= localRequest) {
            return 1;
        }
    }

    int spanIndex = 0;
    double newParameter = parameter;
    if (localSpanOnly) {
        spanIndex = flatKnots.getLower() + order - 1;
    } else {
        spanIndex = flatKnots.getLower() + order - 2;
        BSplineKnotAlgorithms::locateParameter(order - 1, flatKnots, BSplineKnotAlgorithms::noMultiplicities(),
            parameter, periodic, spanIndex, newParameter);
    }

    firstIndex = spanIndex - order + 1;

    // Use raw pointers for basis and flatKnots to bypass accessor overhead
    // (RangedArray2D::getValue -> RangedArray::at with bounds checks and DYLD stubs in tight loops).
    const int numberOfColumns = basis.getNumberOfColumns();
    const int firstRow = basis.getLowerRow();
    double* basisData = &basis(firstRow, 1);
    const double* knotsData = &flatKnots(flatKnots.getLower());
    const double resolution = Double::MIN_NORMAL;
    spanIndex -= flatKnots.getLower(); // rebase to zero-based indexing into knotsData

    double* const rowsData = basisData;
    if (localSpanOnly) {
        basisData += (order - firstRow) * numberOfColumns;
        if (firstRow == 1) {
            rowsData[0] = 1.0;
        }
    }
    basisData[0] = 1.0;
    int currentOrder;
    for (currentOrder = 2; currentOrder <= order - localRequest; currentOrder++) {
        basisData[currentOrder - 1] = 0.0;

        for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
            const double knotDistance =
                knotsData[spanIndex + functionIndex] - knotsData[spanIndex - currentOrder + functionIndex + 1];
            if (!localSpanOnly) {
                if (fabs(knotDistance) < resolution) {
                    return 2;
                }
            }

            const double factor =
                (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) / knotDistance;
            const double leftFactor = localSpanOnly
                ? (knotsData[spanIndex + functionIndex] - newParameter) / knotDistance
                : (1.0 - factor);
            const double value = basisData[functionIndex - 1];
            const double rightValue = factor * value;
            const double leftValue = leftFactor * value;
            if (localSpanOnly) {
                // A small basis product can still give a finite coordinate after pole scaling.
                if (value != 0.0 &&
                    ((factor != 0.0 && rightValue < Double::MIN_NORMAL) ||
                        (leftFactor != 0.0 && leftValue < Double::MIN_NORMAL))) {
                    return 3;
                }
            }
            basisData[functionIndex - 1] = leftValue + basisData[currentOrder - 1];
            basisData[currentOrder - 1] = rightValue;
        }
        if (localSpanOnly) {
            if (currentOrder >= firstRow && currentOrder < order) {
                memcpy(rowsData + (currentOrder - firstRow) * numberOfColumns, basisData,
                    (size_t)currentOrder * sizeof(double));
            }
        }
    }

    for (currentOrder = order - localRequest + 1; currentOrder <= order; currentOrder++) {
        int functionIndex;
        for (functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
            basisData[(order - currentOrder + 1) * numberOfColumns + (functionIndex - 1)] =
                basisData[functionIndex - 1];
        }
        basisData[currentOrder - 1] = 0.0;

        for (int derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
            basisData[(order - derivativeRow + 1) * numberOfColumns + (currentOrder - 1)] = 0.0;
        }

        for (functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
            const double knotDistance =
                knotsData[spanIndex + functionIndex] - knotsData[spanIndex - currentOrder + functionIndex + 1];
            if (!localSpanOnly) {
                if (fabs(knotDistance) < resolution) {
                    return 2;
                }
            }

            const double inverse = 1.0 / knotDistance;
            const double factor = localSpanOnly
                ? (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) / knotDistance
                : (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) * inverse;
            double rightValue = factor * basisData[functionIndex - 1];
            basisData[functionIndex - 1] *= localSpanOnly
                ? (knotsData[spanIndex + functionIndex] - newParameter) / knotDistance
                : (1.0 - factor);
            basisData[functionIndex - 1] += basisData[currentOrder - 1];
            basisData[currentOrder - 1] = rightValue;
            const double derivativeFactor = (double)(currentOrder - 1) * inverse;

            for (int derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                double* derivativeData = basisData + (order - derivativeRow + 1) * numberOfColumns;
                rightValue = derivativeFactor * derivativeData[functionIndex - 1];
                derivativeData[functionIndex - 1] *= -derivativeFactor;
                derivativeData[functionIndex - 1] += derivativeData[currentOrder - 1];
                derivativeData[currentOrder - 1] = rightValue;
            }
        }
    }

    return 0;
}
