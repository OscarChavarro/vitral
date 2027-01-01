#ifndef __B_SPLINE_BASIS_RECURRENCE__
#define __B_SPLINE_BASIS_RECURRENCE__

#include <cfloat>
#include <cmath>
#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"

class BSplineBasisRecurrence {
public:
    // Shift all homogeneous weights by the same binary exponent. Preserve the smallest nonzero weight.
    static int weightScaleExponent(double minimumMagnitude, double maximumMagnitude)
    {
        int maximumExponent = 0;
        std::frexp(maximumMagnitude, &maximumExponent);
        if (maximumExponent <= 0) {
            return maximumExponent;
        }
        int minimumExponent = 0;
        std::frexp(minimumMagnitude, &minimumExponent);
        return java::Math::max(0, java::Math::min(maximumExponent, minimumExponent - DBL_MIN_EXP));
    }

    // Find a common coordinate origin whose subtraction preserves every pole.
    // The positive pole count and dimension bound the zero-based mutable accessor and origin.
    template <class Real, class PoleAccessor>
    static void controlPolygonOrigin(
        const size_t numberOfPoles, const size_t dimension, const PoleAccessor& pole, Real* origin)
    {
        for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
            Real offset = pole(0, coordinate);
            // Like-signed double coordinates within a factor of two subtract exactly.
            // Other coordinates keep their original values.
            for (size_t poleIndex = 1; static_cast<double>(offset) != 0.0 && poleIndex < numberOfPoles; ++poleIndex) {
                const double value = static_cast<double>(pole(poleIndex, coordinate));
                if (static_cast<double>(offset) > 0.0
                        ? (value < 0.5 * static_cast<double>(offset) || 0.5 * value > static_cast<double>(offset))
                        : (value > 0.5 * static_cast<double>(offset) || 0.5 * value < static_cast<double>(offset))) {
                    offset = 0.0;
                    break;
                }
            }
            origin[coordinate] = offset;
        }
    }

    // Subtract the common coordinate origin from the control polygon.
    template <class Real, class PoleAccessor>
    static void translateControlPolygon(
        const size_t numberOfPoles, const size_t dimension, const PoleAccessor& pole, Real* origin)
    {
        controlPolygonOrigin(numberOfPoles, dimension, pole, origin);
        for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
            const Real offset = origin[coordinate];
            if (static_cast<double>(offset) != 0.0) {
                for (size_t poleIndex = 0; poleIndex < numberOfPoles; ++poleIndex) {
                    pole(poleIndex, coordinate) = pole(poleIndex, coordinate) - offset;
                }
            }
        }
    }

    // Evaluate the shared basis recurrence. Local knots use exact knot distances for both weights.
    // Local callers request the rows they need and provide a positive middle knot span.
    // This mode stores degree d in row d + 1; it requires derivative request zero.
    // Local evaluation returns 3 when a scalar basis product loses its normal exponent range.
    template <bool LocalSpanOnly>
    static int evaluateBSplineBasis(const int derivativeRequest, const int order, const RangedArray<double>& flatKnots,
        const double parameter, int& firstIndex, RangedArray2D<double>& basis, bool periodic)
    {
        // Rows hold values followed by derivatives; columns hold the nonzero basis functions.
        firstIndex = 0;
        const int localRequest = java::Math::min(derivativeRequest, order - 1);

        if (!LocalSpanOnly) {
            if (basis.getLowerCol() != 1 || basis.getUpperCol() < order || basis.getLowerRow() != 1 ||
                basis.getUpperRow() <= localRequest) {
                return 1;
            }
        }

        int spanIndex = 0;
        double newParameter = parameter;
        if (LocalSpanOnly) {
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
        constexpr double resolution = java::Double::MIN_NORMAL;
        spanIndex -= flatKnots.getLower(); // rebase to zero-based indexing into knotsData

        double* const rowsData = basisData;
        if (LocalSpanOnly) {
            basisData += (order - firstRow) * numberOfColumns;
            if (firstRow == 1) {
                rowsData[0] = 1.0;
            }
        }
        basisData[0] = 1.0;
        for (int currentOrder = 2; currentOrder <= order - localRequest; currentOrder++) {
            basisData[currentOrder - 1] = 0.0;

            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                const double knotDistance =
                    knotsData[spanIndex + functionIndex] - knotsData[spanIndex - currentOrder + functionIndex + 1];
                if (!LocalSpanOnly) {
                    if (std::abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                const double factor =
                    (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) / knotDistance;
                const double leftFactor = LocalSpanOnly
                    ? (knotsData[spanIndex + functionIndex] - newParameter) / knotDistance
                    : (1.0 - factor);
                const double value = basisData[functionIndex - 1];
                const double rightValue = factor * value;
                const double leftValue = leftFactor * value;
                if (LocalSpanOnly) {
                    // A small basis product can still give a finite coordinate after pole scaling.
                    if (value != 0.0 &&
                        ((factor != 0.0 && rightValue < java::Double::MIN_NORMAL) ||
                            (leftFactor != 0.0 && leftValue < java::Double::MIN_NORMAL))) {
                        return 3;
                    }
                }
                basisData[functionIndex - 1] = leftValue + basisData[currentOrder - 1];
                basisData[currentOrder - 1] = rightValue;
            }
            if (LocalSpanOnly) {
                if (currentOrder >= firstRow && currentOrder < order) {
                    std::memcpy(rowsData + (currentOrder - firstRow) * numberOfColumns, basisData,
                        static_cast<size_t>(currentOrder) * sizeof(double));
                }
            }
        }

        for (int currentOrder = order - localRequest + 1; currentOrder <= order; currentOrder++) {
            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                basisData[(order - currentOrder + 1) * numberOfColumns + (functionIndex - 1)] =
                    basisData[functionIndex - 1];
            }
            basisData[currentOrder - 1] = 0.0;

            for (int derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                basisData[(order - derivativeRow + 1) * numberOfColumns + (currentOrder - 1)] = 0.0;
            }

            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                const double knotDistance =
                    knotsData[spanIndex + functionIndex] - knotsData[spanIndex - currentOrder + functionIndex + 1];
                if (!LocalSpanOnly) {
                    if (std::abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                const double inverse = 1.0 / knotDistance;
                const double factor = LocalSpanOnly
                    ? (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) / knotDistance
                    : (newParameter - knotsData[spanIndex - currentOrder + functionIndex + 1]) * inverse;
                double rightValue = factor * basisData[functionIndex - 1];
                basisData[functionIndex - 1] *= LocalSpanOnly
                    ? (knotsData[spanIndex + functionIndex] - newParameter) / knotDistance
                    : (1.0 - factor);
                basisData[functionIndex - 1] += basisData[currentOrder - 1];
                basisData[currentOrder - 1] = rightValue;
                const double derivativeFactor = static_cast<double>(currentOrder - 1) * inverse;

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
};

#endif
