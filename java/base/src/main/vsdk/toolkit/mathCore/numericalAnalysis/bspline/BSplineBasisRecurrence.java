package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;

/** Recurrence of the basis functions of a B-spline, and the scaling and the origin of the poles that it multiplies. */
public class BSplineBasisRecurrence
{
    /** Binary exponent of the least normal number, as the one of a number in [0.5, 1) times a power of 2. */
    private static final int MINIMUM_NORMAL_EXPONENT = -1021;

    /**
     * Exponent of the power of 2 that makes the magnitude of a number be in [0.5, 1); 0 for zero and for the infinity.
     */
    private static int getBinaryExponent(double value)
    {
        if (value == 0.0 || Double.isInfinite(value) || Double.isNaN(value)) {
            return 0;
        }
        if (Math.abs(value) < Double.MIN_NORMAL) {
            return Math.getExponent(value * 0x1.0p54) + 1 - 54;
        }
        return Math.getExponent(value) + 1;
    }

    /** Shift all homogeneous weights by the same binary exponent. Preserve the smallest nonzero weight. */
    public static int weightScaleExponent(double minimumMagnitude, double maximumMagnitude)
    {
        int maximumExponent = getBinaryExponent(maximumMagnitude);
        if (maximumExponent <= 0) {
            return maximumExponent;
        }
        int minimumExponent = getBinaryExponent(minimumMagnitude);
        return Math.max(0, Math.min(maximumExponent, minimumExponent - MINIMUM_NORMAL_EXPONENT));
    }

    /**
     * Find a common coordinate origin whose subtraction preserves every pole.
     * The poles are consecutive blocks with as many coordinates as the dimension.
     */
    public static void controlPolygonOrigin(int numberOfPoles, int dimension, double[] poles, int polesOffset,
        double[] origin, int originOffset)
    {
        for (int coordinate = 0; coordinate < dimension; ++coordinate) {
            double offset = poles[polesOffset + coordinate];
            // Like-signed double coordinates within a factor of two subtract exactly.
            // Other coordinates keep their original values.
            for (int poleIndex = 1; offset != 0.0 && poleIndex < numberOfPoles; ++poleIndex) {
                double value = poles[polesOffset + poleIndex * dimension + coordinate];
                if (offset > 0.0 ? (value < 0.5 * offset || 0.5 * value > offset) : (value > 0.5 * offset ||
                    0.5 * value < offset)) {
                    offset = 0.0;
                    break;
                }
            }
            origin[originOffset + coordinate] = offset;
        }
    }

    /** Subtract the common coordinate origin from the control polygon. */
    public static void translateControlPolygon(int numberOfPoles, int dimension, double[] poles, int polesOffset,
        double[] origin, int originOffset)
    {
        controlPolygonOrigin(numberOfPoles, dimension, poles, polesOffset, origin, originOffset);
        for (int coordinate = 0; coordinate < dimension; ++coordinate) {
            double offset = origin[originOffset + coordinate];
            if (offset != 0.0) {
                for (int poleIndex = 0; poleIndex < numberOfPoles; ++poleIndex) {
                    poles[polesOffset + poleIndex * dimension + coordinate] -= offset;
                }
            }
        }
    }

    /**
     * Evaluate the shared basis recurrence. Local knots use exact knot distances for both weights.
     * Local callers request the rows they need and provide a positive middle knot span.
     * This mode stores degree d in row d + 1; it requires derivative request zero.
     * Local evaluation returns 3 when a scalar basis product loses its normal exponent range.
     */
    public static int evaluateBSplineBasis(boolean localSpanOnly, int derivativeRequest, int order,
        RangedArrayOfDoubles flatKnots, double parameter, int[] firstIndex, RangedArray2DOfDoubles basis,
        boolean periodic)
    {
        // Rows hold values followed by derivatives; columns hold the nonzero basis functions.
        firstIndex[0] = 0;
        int localRequest = Math.min(derivativeRequest, order - 1);

        if (!localSpanOnly) {
            if (basis.getLowerCol() != 1 || basis.getUpperCol() < order || basis.getLowerRow() != 1 ||
                basis.getUpperRow() <= localRequest) {
                return 1;
            }
        }

        int[] spanIndex = {0};
        double[] newParameter = {parameter};
        if (localSpanOnly) {
            spanIndex[0] = flatKnots.getLower() + order - 1;
        } else {
            spanIndex[0] = flatKnots.getLower() + order - 2;
            BSplineKnotAlgorithms.locateParameter(order - 1, flatKnots, BSplineKnotAlgorithms.noMultiplicities(),
                parameter, periodic, spanIndex, newParameter);
        }

        firstIndex[0] = spanIndex[0] - order + 1;

        // Access the data of basis and flatKnots to avoid the accessors in the loops.
        int numberOfColumns = basis.getNumberOfColumns();
        int firstRow = basis.getLowerRow();
        double[] basisData = basis.getData();
        int basisDataOffset = basis.getPosition(firstRow, 1);
        double[] knotsData = flatKnots.getData();
        int knotsDataOffset = flatKnots.getPosition(flatKnots.getLower());
        double resolution = Double.MIN_NORMAL;
        spanIndex[0] -= flatKnots.getLower(); // rebase to zero-based indexing into knotsData

        double[] rowsData = basisData;
        int rowsDataOffset = basisDataOffset;
        if (localSpanOnly) {
            basisDataOffset += (order - firstRow) * numberOfColumns;
            if (firstRow == 1) {
                rowsData[rowsDataOffset] = 1.0;
            }
        }
        basisData[basisDataOffset] = 1.0;
        for (int currentOrder = 2; currentOrder <= order - localRequest; currentOrder++) {
            basisData[basisDataOffset + currentOrder - 1] = 0.0;

            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                double knotDistance = knotsData[knotsDataOffset + spanIndex[0] + functionIndex] - knotsData[
                    knotsDataOffset + spanIndex[0] - currentOrder + functionIndex + 1];
                if (!localSpanOnly) {
                    if (Math.abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                double factor = (newParameter[0] - knotsData[knotsDataOffset + spanIndex[0] - currentOrder +
                    functionIndex + 1]) / knotDistance;
                double leftFactor = localSpanOnly ? (knotsData[knotsDataOffset + spanIndex[0] + functionIndex] -
                    newParameter[0]) / knotDistance : (1.0 - factor);
                double value = basisData[basisDataOffset + functionIndex - 1];
                double rightValue = factor * value;
                double leftValue = leftFactor * value;
                if (localSpanOnly) {
                    // A small basis product can still give a finite coordinate after pole scaling.
                    if (value != 0.0 && ((factor != 0.0 && rightValue < Double.MIN_NORMAL) || (leftFactor != 0.0 &&
                        leftValue < Double.MIN_NORMAL))) {
                        return 3;
                    }
                }
                basisData[basisDataOffset + functionIndex - 1] =
                    leftValue + basisData[basisDataOffset + currentOrder - 1];
                basisData[basisDataOffset + currentOrder - 1] = rightValue;
            }
            if (localSpanOnly) {
                if (currentOrder >= firstRow && currentOrder < order) {
                    System.arraycopy(basisData, basisDataOffset, rowsData,
                        rowsDataOffset + (currentOrder - firstRow) * numberOfColumns, currentOrder);
                }
            }
        }

        for (int currentOrder = order - localRequest + 1; currentOrder <= order; currentOrder++) {
            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                basisData[basisDataOffset + (order - currentOrder + 1) * numberOfColumns + (functionIndex - 1)] =
                    basisData[basisDataOffset + functionIndex - 1];
            }
            basisData[basisDataOffset + currentOrder - 1] = 0.0;

            for (int derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                basisData[basisDataOffset + (order - derivativeRow + 1) * numberOfColumns + (currentOrder - 1)] = 0.0;
            }

            for (int functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                double knotDistance = knotsData[knotsDataOffset + spanIndex[0] + functionIndex] - knotsData[
                    knotsDataOffset + spanIndex[0] - currentOrder + functionIndex + 1];
                if (!localSpanOnly) {
                    if (Math.abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                double inverse = 1.0 / knotDistance;
                double factor = localSpanOnly ? (newParameter[0] - knotsData[knotsDataOffset + spanIndex[0] -
                    currentOrder + functionIndex + 1]) / knotDistance
                    : (newParameter[0] - knotsData[knotsDataOffset + spanIndex[0] - currentOrder + functionIndex + 1]) *
                    inverse;
                double rightValue = factor * basisData[basisDataOffset + functionIndex - 1];
                basisData[basisDataOffset + functionIndex - 1] *= localSpanOnly
                    ? (knotsData[knotsDataOffset + spanIndex[0] + functionIndex] - newParameter[0]) / knotDistance
                    : (1.0 - factor);
                basisData[basisDataOffset + functionIndex - 1] += basisData[basisDataOffset + currentOrder - 1];
                basisData[basisDataOffset + currentOrder - 1] = rightValue;
                double derivativeFactor = (double)(currentOrder - 1) * inverse;

                for (int derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                    double[] derivativeData = basisData;
                    int derivativeDataOffset = basisDataOffset + (order - derivativeRow + 1) * numberOfColumns;
                    rightValue = derivativeFactor * derivativeData[derivativeDataOffset + functionIndex - 1];
                    derivativeData[derivativeDataOffset + functionIndex - 1] *= -derivativeFactor;
                    derivativeData[derivativeDataOffset + functionIndex - 1] += derivativeData[derivativeDataOffset +
                        currentOrder - 1];
                    derivativeData[derivativeDataOffset + currentOrder - 1] = rightValue;
                }
            }
        }

        return 0;
    }
}
