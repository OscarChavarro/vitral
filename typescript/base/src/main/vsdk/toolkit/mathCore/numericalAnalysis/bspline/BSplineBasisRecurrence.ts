import { Double } from "../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import type { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";

/** Recurrence of the basis functions of a B-spline, and the scaling and the origin of the poles that it multiplies. */
export class BSplineBasisRecurrence {
    /** Binary exponent of the least normal number, as the one of a number in [0.5, 1) times a power of 2. */
    private static readonly MINIMUM_NORMAL_EXPONENT: number = -1021;

    /** Exponent of the power of 2 that makes the magnitude of a number be in [0.5, 1); 0 for zero and for the infinity. */
    private static getBinaryExponent(value: number): number {
        if (value === 0.0 || Double.isInfinite(value) || Number.isNaN(value)) {
            return 0;
        }
        if (Math.abs(value) < Double.MIN_NORMAL) {
            return JavaMath.getExponent(value * 18014398509481984) + 1 - 54;
        }
        return JavaMath.getExponent(value) + 1;
    }

    /** Shift all homogeneous weights by the same binary exponent. Preserve the smallest nonzero weight. */
    public static weightScaleExponent(minimumMagnitude: number, maximumMagnitude: number): number {
        const maximumExponent = BSplineBasisRecurrence.getBinaryExponent(maximumMagnitude);
        if (maximumExponent <= 0) {
            return maximumExponent;
        }
        const minimumExponent = BSplineBasisRecurrence.getBinaryExponent(minimumMagnitude);
        return Math.max(0, Math.min(maximumExponent, minimumExponent - BSplineBasisRecurrence.MINIMUM_NORMAL_EXPONENT));
    }

    /**
     * Find a common coordinate origin whose subtraction preserves every pole.
     * The poles are consecutive blocks with as many coordinates as the dimension.
     */
    public static controlPolygonOrigin(
        numberOfPoles: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        origin: Float64Array,
        originOffset: number,
    ): void {
        for (let coordinate = 0; coordinate < dimension; ++coordinate) {
            let offset = poles[polesOffset + coordinate]!;
            // Like-signed double coordinates within a factor of two subtract exactly.
            // Other coordinates keep their original values.
            for (let poleIndex = 1; offset !== 0.0 && poleIndex < numberOfPoles; ++poleIndex) {
                const value = poles[polesOffset + poleIndex * dimension + coordinate]!;
                if (
                    offset > 0.0
                        ? value < 0.5 * offset || 0.5 * value > offset
                        : value > 0.5 * offset || 0.5 * value < offset
                ) {
                    offset = 0.0;
                    break;
                }
            }
            origin[originOffset + coordinate] = offset;
        }
    }

    /** Subtract the common coordinate origin from the control polygon. */
    public static translateControlPolygon(
        numberOfPoles: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        origin: Float64Array,
        originOffset: number,
    ): void {
        BSplineBasisRecurrence.controlPolygonOrigin(numberOfPoles, dimension, poles, polesOffset, origin, originOffset);
        for (let coordinate = 0; coordinate < dimension; ++coordinate) {
            const offset = origin[originOffset + coordinate]!;
            if (offset !== 0.0) {
                for (let poleIndex = 0; poleIndex < numberOfPoles; ++poleIndex) {
                    poles[polesOffset + poleIndex * dimension + coordinate]! -= offset;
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
    public static evaluateBSplineBasis(
        localSpanOnly: boolean,
        derivativeRequest: number,
        order: number,
        flatKnots: RangedArrayOfDoubles,
        parameter: number,
        firstIndex: Int32Array,
        basis: RangedArray2DOfDoubles,
        periodic: boolean,
    ): number {
        // Rows hold values followed by derivatives; columns hold the nonzero basis functions.
        firstIndex[0] = 0;
        const localRequest = Math.min(derivativeRequest, order - 1);

        if (!localSpanOnly) {
            if (
                basis.getLowerCol() !== 1 ||
                basis.getUpperCol() < order ||
                basis.getLowerRow() !== 1 ||
                basis.getUpperRow() <= localRequest
            ) {
                return 1;
            }
        }

        const spanIndex = Int32Array.of(0);
        const newParameter = Float64Array.of(parameter);
        if (localSpanOnly) {
            spanIndex[0] = flatKnots.getLower() + order - 1;
        } else {
            spanIndex[0] = flatKnots.getLower() + order - 2;
            BSplineKnotAlgorithms.locateParameter(
                order - 1,
                flatKnots,
                BSplineKnotAlgorithms.noMultiplicities(),
                parameter,
                periodic,
                spanIndex,
                newParameter,
            );
        }

        firstIndex[0] = spanIndex[0]! - order + 1;

        // Use raw pointers for basis and flatKnots to bypass accessor overhead
        // (RangedArray2D.getValue -> RangedArray.at with bounds checks and DYLD stubs in tight loops).
        const numberOfColumns = basis.getNumberOfColumns();
        const firstRow = basis.getLowerRow();
        const basisData = basis.getData();
        let basisDataOffset = basis.getPosition(firstRow, 1);
        const knotsData = flatKnots.getData();
        const knotsDataOffset = flatKnots.getPosition(flatKnots.getLower());
        const resolution = Double.MIN_NORMAL;
        spanIndex[0]! -= flatKnots.getLower(); // rebase to zero-based indexing into knotsData

        const rowsData = basisData;
        const rowsDataOffset = basisDataOffset;
        if (localSpanOnly) {
            basisDataOffset += (order - firstRow) * numberOfColumns;
            if (firstRow === 1) {
                rowsData[rowsDataOffset] = 1.0;
            }
        }
        basisData[basisDataOffset] = 1.0;
        for (let currentOrder = 2; currentOrder <= order - localRequest; currentOrder++) {
            basisData[basisDataOffset + currentOrder - 1] = 0.0;

            for (let functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                const knotDistance =
                    knotsData[knotsDataOffset + spanIndex[0]! + functionIndex]! -
                    knotsData[knotsDataOffset + spanIndex[0]! - currentOrder + functionIndex + 1]!;
                if (!localSpanOnly) {
                    if (Math.abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                const factor =
                    (newParameter[0]! -
                        knotsData[knotsDataOffset + spanIndex[0]! - currentOrder + functionIndex + 1]!) /
                    knotDistance;
                const leftFactor = localSpanOnly
                    ? (knotsData[knotsDataOffset + spanIndex[0]! + functionIndex]! - newParameter[0]!) / knotDistance
                    : 1.0 - factor;
                const value = basisData[basisDataOffset + functionIndex - 1]!;
                const rightValue = factor * value;
                const leftValue = leftFactor * value;
                if (localSpanOnly) {
                    // A small basis product can still give a finite coordinate after pole scaling.
                    if (
                        value !== 0.0 &&
                        ((factor !== 0.0 && rightValue < Double.MIN_NORMAL) ||
                            (leftFactor !== 0.0 && leftValue < Double.MIN_NORMAL))
                    ) {
                        return 3;
                    }
                }
                basisData[basisDataOffset + functionIndex - 1] =
                    leftValue + basisData[basisDataOffset + currentOrder - 1]!;
                basisData[basisDataOffset + currentOrder - 1] = rightValue;
            }
            if (localSpanOnly) {
                if (currentOrder >= firstRow && currentOrder < order) {
                    rowsData.set(
                        basisData.subarray(basisDataOffset, basisDataOffset + currentOrder),
                        rowsDataOffset + (currentOrder - firstRow) * numberOfColumns,
                    );
                }
            }
        }

        for (let currentOrder = order - localRequest + 1; currentOrder <= order; currentOrder++) {
            for (let functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                basisData[basisDataOffset + (order - currentOrder + 1) * numberOfColumns + (functionIndex - 1)] =
                    basisData[basisDataOffset + functionIndex - 1]!;
            }
            basisData[basisDataOffset + currentOrder - 1] = 0.0;

            for (let derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                basisData[basisDataOffset + (order - derivativeRow + 1) * numberOfColumns + (currentOrder - 1)] = 0.0;
            }

            for (let functionIndex = 1; functionIndex <= currentOrder - 1; functionIndex++) {
                const knotDistance =
                    knotsData[knotsDataOffset + spanIndex[0]! + functionIndex]! -
                    knotsData[knotsDataOffset + spanIndex[0]! - currentOrder + functionIndex + 1]!;
                if (!localSpanOnly) {
                    if (Math.abs(knotDistance) < resolution) {
                        return 2;
                    }
                }

                const inverse = 1.0 / knotDistance;
                const factor = localSpanOnly
                    ? (newParameter[0]! -
                          knotsData[knotsDataOffset + spanIndex[0]! - currentOrder + functionIndex + 1]!) /
                      knotDistance
                    : (newParameter[0]! -
                          knotsData[knotsDataOffset + spanIndex[0]! - currentOrder + functionIndex + 1]!) *
                      inverse;
                let rightValue = factor * basisData[basisDataOffset + functionIndex - 1]!;
                basisData[basisDataOffset + functionIndex - 1]! *= localSpanOnly
                    ? (knotsData[knotsDataOffset + spanIndex[0]! + functionIndex]! - newParameter[0]!) / knotDistance
                    : 1.0 - factor;
                basisData[basisDataOffset + functionIndex - 1]! += basisData[basisDataOffset + currentOrder - 1]!;
                basisData[basisDataOffset + currentOrder - 1] = rightValue;
                const derivativeFactor = (currentOrder - 1) * inverse;

                for (let derivativeRow = order - localRequest + 1; derivativeRow <= currentOrder; derivativeRow++) {
                    const derivativeData = basisData;
                    const derivativeDataOffset = basisDataOffset + (order - derivativeRow + 1) * numberOfColumns;
                    rightValue = derivativeFactor * derivativeData[derivativeDataOffset + functionIndex - 1]!;
                    derivativeData[derivativeDataOffset + functionIndex - 1]! *= -derivativeFactor;
                    derivativeData[derivativeDataOffset + functionIndex - 1]! +=
                        derivativeData[derivativeDataOffset + currentOrder - 1]!;
                    derivativeData[derivativeDataOffset + currentOrder - 1] = rightValue;
                }
            }
        }

        return 0;
    }
}
