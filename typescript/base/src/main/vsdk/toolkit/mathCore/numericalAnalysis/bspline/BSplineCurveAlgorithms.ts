import { Double } from "../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineBasisRecurrence } from "./BSplineBasisRecurrence.js";
import { InvalidBSplineException } from "./InvalidBSplineException.js";
import { _BSplineCurveComputation } from "./_BSplineCurveComputation.js";
import { _BSplineCurveKnotArrays } from "./_BSplineCurveKnotArrays.js";
import { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/** class : BSplineCurveLocalBasis */
class BSplineCurveLocalBasis {
    private readonly table: RangedArray2DOfDoubles;
    public constructor(derivativeRequest: number, order: number) {
        this.table = new RangedArray2DOfDoubles(1, derivativeRequest + 1, 1, order);
    }

    public getTable(): RangedArray2DOfDoubles {
        return this.table;
    }

    public getValue(row: number, column: number): number {
        return this.table.getValue(row, column);
    }
}

/**
 * Evaluation of the B-spline curves: points, derivatives and basis functions, over arrays of poles, weights and knots.
 *
 * It is the part of the `BSplCLib` of OCCT that evaluates. The others are BSplineKnotAlgorithms (knots and multiplicities),
 * BSplineCurveKnotModification, BSplineCurveDegreeElevation, BSplineCurveDeformation and
 * BSplineCurveParametricTolerance. All of them have the same conventions, which are described here.
 *
 * * Multi-Dimensions spline methods. BSpline methods where
 * poles have an arbitrary number of dimensions. They divides
 * in two groups:
 *
 * - Global methods modifying the whole set of poles. The
 * poles are described by an array of Reals and a
 * Dimension. Example: Inserting knots.
 *
 * - Local methods computing points and derivatives. The
 * poles are described by a pointer on a local array of
 * Reals and a Dimension. The local array is modified.
 *
 * * 2D and 3D spline curves methods.
 *
 * Methods for 2d and 3d BSplines curves rational or not
 * rational.
 *
 * Those methods have the following structure:
 *
 * - They extract the pole information in a working array.
 *
 * - They process the working array with the multi-
 * dimension methods. (for example a 3d rational curve
 * is processed as a 4 dimension curve).
 *
 * - They get back the result in the original dimension.
 *
 * The methods of surfaces, in BSplineSurfaceAlgorithms, have the same structure and use this class.
 *
 * In the following list of methods the 2d and 3d curve
 * methods will be described with the corresponding
 * multi-dimension method.
 *
 * The 3d or 2d B-spline curve is defined with:
 *
 * . its control points : RangedArray<Vector3Dd>(2d)        Poles
 * . its weights        : RangedArray<double>          Weights
 * . its knots          : RangedArray<double>          Knots
 * . its multiplicities : RangedArray<int>       multiplicities
 * . its degree         : int              Degree
 * . its periodicity    : bool              Periodic
 *
 * Warnings :
 * The bounds of Poles and Weights should be the same.
 * The bounds of Knots and multiplicities should be the same.
 *
 * Note: weight and multiplicity arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights/no multiplicities passed.
 *
 * No weights (BSplineCurveAlgorithms.noWeights()) means the curve is non rational.
 * No multiplicities (BSplineKnotAlgorithms.noMultiplicities()) means the knots are "flat" knots.
 *
 * KeyWords :
 * B-spline curve, Functions, Library
 *
 * References:
 * - [BOHM1984] Bohm, W., Farin, G., Kahmann, J. "A survey of curve and surface
 *   methods in CAGD". Computer Aided Geometric Design 1(1), 1984, pp. 1-60.
 * - [BOEH1988] Boehm, W. "On de Boor-like algorithms and blossoming". Computer
 *   Aided Geometric Design 5(1), 1988, pp. 71-79.
 * - [GOLD1990] Goldman, R. "Blossoming and knot insertion algorithms for B-spline
 *   curves". Computer Aided Geometric Design 7(1-4), 1990, pp. 69-81.
 * - [GIAUnd] Giaume, H. "Modelisation des surfaces en CAO". Peugeot SA, no date.
 * - [FARInd] Farin, G. "Curves and Surfaces for Computer Aided Geometric Design: A
 *   Practical Guide". Academic Press (the original comment gives no edition).
 */
export class BSplineCurveAlgorithms {
    /**
     * Reverses the array of poles. last is the index of
     * the new first pole. On a non periodic curve last
     * is poles.getUpper(). On a periodic curve last is
     *
     * (number of flat knots - degree - 1)
     *
     * or
     *
     * (sum of multiplicities(but for the last) + degree - 1)
     */
    public static reverse<Point>(poles: RangedArray<Point>, last: number): void;

    /** Reverses the array of poles. */
    public static reverse(weights: RangedArrayOfDoubles, last: number): void;
    public static reverse(...args: unknown[]): void {
        if (args[0] instanceof RangedArray) {
            BSplineCurveAlgorithms.reversePoles(...(args as [poles: RangedArray<Vector3Dd>, last: number]));
            return;
        }
        BSplineCurveAlgorithms.reverseWeights(...(args as [weights: RangedArrayOfDoubles, last: number]));
    }

    private static reversePoles<Point>(poles: RangedArray<Point>, last: number): void {
        _BSplineCurveComputation.reverse(_BSplineCurveTraits.of(poles), poles, last);
    }

    private static reverseWeights(weights: RangedArrayOfDoubles, last: number): void {
        _BSplineCurveComputation.reverse(_BSplineCurveTraits.ONE_DIMENSION, weights, last);
    }

    /**
     * Returns False if all the weights of the array <weights>
     * between I1 an I2 are identic. epsilon is used for
     * comparing weights. If epsilon is 0. the epsilon of the
     * first weight is used.
     */
    public static isRational(
        weights: RangedArrayOfDoubles,
        firstIndex: number,
        lastIndex: number,
        _epsilon = 0.0,
    ): boolean {
        const lower = weights.getLower();
        const length = weights.getLength();
        const endOffset = lastIndex - lower;
        const weightArray = weights.getData();
        let weightArrayOffset = weights.getPosition(lower);
        weightArrayOffset -= lower;

        for (let offset = firstIndex - lower; offset < endOffset; offset++) {
            if (
                weightArray[weightArrayOffset + lower + (offset % length)]! !==
                weightArray[weightArrayOffset + lower + ((offset + 1) % length)]!
            ) {
                return true;
            }
        }
        return false;
    }

    /** returns the degree maxima for a BSplineCurve. */
    public static getMaximumDegree(): number {
        return PolynomialAlgorithms.MAXIMUM_DEGREE;
    }

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <dimension>.
     *
     * poles is an array of Reals of size
     *
     * <dimension> * <degree>+1
     *
     * Containing the poles. At the end <poles> contains
     * the current point.
     */
    public static evaluate(
        parameter: number,
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
    ): void;

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <Dimension>.
     *
     * poles is an array of Reals of size
     *
     * <Dimension> * <degree>+1
     *
     * Containing the poles. At the end <poles> contains
     * the current point. poles Contain all the poles of
     * the BsplineCurve, Knots also Contains all the knots
     * of the BsplineCurve. extrapolationMode has two slots [0] =
     * degree used to extrapolate before the first knot [1]
     * = Degre used to extrapolate after the last knot has
     * to be between 1 and degree
     */
    public static evaluate(
        parameter: number,
        periodic: boolean,
        derivativeRequest: number,
        extrapolationMode: Int32Array,
        extrapolationModeOffset: number,
        degree: number,
        flatKnots: RangedArrayOfDoubles,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): void;

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <Dimension>.
     * Evaluates by multiplying the poles by the weights and
     * gives the homogeneous result in polesResults that is
     * the results of the evaluation of the numerator once it
     * has been multiplied by the weights and in
     * weightsResults one has the result of the evaluation of
     * the denominator
     *
     * Warning: <polesResults> and <weightsResults> must be
     * dimensioned properly.
     */
    public static evaluate(
        parameter: number,
        periodic: boolean,
        derivativeRequest: number,
        extrapolationMode: Int32Array,
        extrapolationModeOffset: number,
        degree: number,
        flatKnots: RangedArrayOfDoubles,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        weights: Float64Array,
        weightsOffset: number,
        polesResults: Float64Array,
        polesResultsOffset: number,
        weightsResults: Float64Array,
        weightsResultsOffset: number,
    ): void;
    public static evaluate(...args: unknown[]): void {
        if (args.length === 7) {
            BSplineCurveAlgorithms.evaluateBezierSpan(
                ...(args as [
                    parameter: number,
                    degree: number,
                    knots: Float64Array,
                    knotsOffset: number,
                    dimension: number,
                    poles: Float64Array,
                    polesOffset: number,
                ]),
            );
            return;
        }
        if (args.length === 12) {
            BSplineCurveAlgorithms.evaluateDerivatives(
                ...(args as [
                    parameter: number,
                    periodic: boolean,
                    derivativeRequest: number,
                    extrapolationMode: Int32Array,
                    extrapolationModeOffset: number,
                    degree: number,
                    flatKnots: RangedArrayOfDoubles,
                    dimension: number,
                    poles: Float64Array,
                    polesOffset: number,
                    results: Float64Array,
                    resultsOffset: number,
                ]),
            );
            return;
        }
        BSplineCurveAlgorithms.evaluateRationalDerivatives(
            ...(args as [
                parameter: number,
                periodic: boolean,
                derivativeRequest: number,
                extrapolationMode: Int32Array,
                extrapolationModeOffset: number,
                degree: number,
                flatKnots: RangedArrayOfDoubles,
                dimension: number,
                poles: Float64Array,
                polesOffset: number,
                weights: Float64Array,
                weightsOffset: number,
                polesResults: Float64Array,
                polesResultsOffset: number,
                weightsResults: Float64Array,
                weightsResultsOffset: number,
            ]),
        );
    }

    private static evaluateBezierSpan(
        parameter: number,
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
    ): void {
        if (degree > 3) {
            BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                parameter,
                degree,
                0,
                knots,
                knotsOffset,
                dimension,
                poles,
                polesOffset,
            );
            return;
        }
        BSplineCurveAlgorithms.evaluateDeBoor(parameter, degree, knots, knotsOffset, dimension, poles, polesOffset);
    }

    private static evaluateDerivatives(
        parameter: number,
        periodic: boolean,
        derivativeRequest: number,
        extrapolationMode: Int32Array,
        extrapolationModeOffset: number,
        degree: number,
        flatKnots: RangedArrayOfDoubles,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): void {
        let derivativeRow: number;
        let functionIndex: number;
        let coordinate: number;
        let resultIndex: number;
        let poleIndex: number;
        let modulus: number;
        const isExtrapolating = new Int32Array(2);
        const order = degree + 1;
        const firstNonZeroBsplineIndex = new Int32Array(1);
        let localRequest = derivativeRequest;

        const polesArray = poles;
        const polesArrayOffset = polesOffset;
        const extrapolationModes = extrapolationMode;
        const extrapolationModesOffset = extrapolationModeOffset;
        const resultArray = results;
        const resultArrayOffset = resultsOffset;
        let localParameter = parameter;
        isExtrapolating[0] = isExtrapolating[1] = 0;
        //
        // check if we are extrapolating to a degree which is smaller than
        // the degree of the Bspline
        //
        if (periodic) {
            const period = flatKnots.getValue(flatKnots.getUpper() - 1) - flatKnots.getValue(2);

            while (localParameter > flatKnots.getValue(flatKnots.getUpper() - 1)) {
                localParameter -= period;
            }

            while (localParameter < flatKnots.getValue(2)) {
                localParameter += period;
            }
        }
        if (
            parameter < flatKnots.getValue(2) &&
            localRequest < extrapolationModes[extrapolationModesOffset]! &&
            extrapolationModes[extrapolationModesOffset]! < degree
        ) {
            localRequest = extrapolationModes[extrapolationModesOffset]!;
            localParameter = flatKnots.getValue(2);
            isExtrapolating[0] = 1;
        }
        if (
            parameter > flatKnots.getValue(flatKnots.getUpper() - 1) &&
            localRequest < extrapolationModes[extrapolationModesOffset + 1]! &&
            extrapolationModes[extrapolationModesOffset + 1]! < degree
        ) {
            localRequest = extrapolationModes[extrapolationModesOffset + 1]!;
            localParameter = flatKnots.getValue(flatKnots.getUpper() - 1);
            isExtrapolating[1] = 1;
        }
        const parameterOffset = parameter - localParameter;
        if (localRequest >= order) {
            localRequest = degree;
        }

        if (periodic) {
            modulus = flatKnots.getLength() - degree - 1;
        } else {
            modulus = flatKnots.getLength() - degree;
        }

        const bsplineBasis = new BSplineCurveLocalBasis(localRequest, order);

        const errorCode = BSplineCurveAlgorithms.evaluateBSplineBasis(
            localRequest,
            order,
            flatKnots,
            localParameter,
            firstNonZeroBsplineIndex,
            bsplineBasis.getTable(),
        );
        if (errorCode !== 0) {
            return;
        }
        if (isExtrapolating[0]! === 0 && isExtrapolating[1]! === 0) {
            resultIndex = 0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0]!;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    resultArray[resultArrayOffset + resultIndex + coordinate] = 0.0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        resultArray[resultArrayOffset + resultIndex + coordinate]! +=
                            polesArray[polesArrayOffset + (poleIndex - 1) * dimension + coordinate]! *
                            bsplineBasis.getValue(derivativeRow, functionIndex);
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
            let newRequest = derivativeRequest;
            if (newRequest > degree) {
                newRequest = degree;
            }
            const taylorCoefficients = new Float64Array((localRequest + 1) * dimension);

            resultIndex = 0;
            let inverseFactorial = 1.0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0]!;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] = 0.0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        taylorCoefficients[resultIndex + coordinate]! +=
                            polesArray[polesArrayOffset + (poleIndex - 1) * dimension + coordinate]! *
                            bsplineBasis.getValue(derivativeRow, functionIndex);
                    }
                    poleIndex = poleIndex % modulus;
                    poleIndex += 1;
                }

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate]! *= inverseFactorial;
                }
                resultIndex += dimension;
                inverseFactorial /= derivativeRow;
            }
            PolynomialAlgorithms.evaluatePolynomial(
                parameterOffset,
                newRequest,
                localRequest,
                dimension,
                taylorCoefficients,
                0,
                results,
                resultsOffset,
            );
        }
    }

    private static evaluateRationalDerivatives(
        parameter: number,
        periodic: boolean,
        derivativeRequest: number,
        extrapolationMode: Int32Array,
        extrapolationModeOffset: number,
        degree: number,
        flatKnots: RangedArrayOfDoubles,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        weights: Float64Array,
        weightsOffset: number,
        polesResults: Float64Array,
        polesResultsOffset: number,
        weightsResults: Float64Array,
        weightsResultsOffset: number,
    ): void {
        let derivativeRow: number;
        let functionIndex: number;
        let coordinate = 0;
        let resultIndex: number;
        let poleIndex: number;
        let modulus: number;
        const isExtrapolating = new Int32Array(2);
        const order = degree + 1;
        const firstNonZeroBsplineIndex = new Int32Array(1);
        let localRequest = derivativeRequest;
        const polesArray = poles;
        const polesArrayOffset = polesOffset;
        const weightsArray = weights;
        const weightsArrayOffset = weightsOffset;
        const extrapolationModes = extrapolationMode;
        const extrapolationModesOffset = extrapolationModeOffset;
        const poleResultArray = polesResults;
        const poleResultArrayOffset = polesResultsOffset;
        const weightResultArray = weightsResults;
        const weightResultArrayOffset = weightsResultsOffset;
        let localParameter = parameter;
        isExtrapolating[0] = isExtrapolating[1] = 0;
        //
        // check if we are extrapolating to a degree which is smaller than
        // the degree of the Bspline
        //
        if (periodic) {
            const period = flatKnots.getValue(flatKnots.getUpper() - 1) - flatKnots.getValue(2);

            while (localParameter > flatKnots.getValue(flatKnots.getUpper() - 1)) {
                localParameter -= period;
            }

            while (localParameter < flatKnots.getValue(2)) {
                localParameter += period;
            }
        }
        if (
            parameter < flatKnots.getValue(2) &&
            localRequest < extrapolationModes[extrapolationModesOffset]! &&
            extrapolationModes[extrapolationModesOffset]! < degree
        ) {
            localRequest = extrapolationModes[extrapolationModesOffset]!;
            localParameter = flatKnots.getValue(2);
            isExtrapolating[0] = 1;
        }
        if (
            parameter > flatKnots.getValue(flatKnots.getUpper() - 1) &&
            localRequest < extrapolationModes[extrapolationModesOffset + 1]! &&
            extrapolationModes[extrapolationModesOffset + 1]! < degree
        ) {
            localRequest = extrapolationModes[extrapolationModesOffset + 1]!;
            localParameter = flatKnots.getValue(flatKnots.getUpper() - 1);
            isExtrapolating[1] = 1;
        }
        const parameterOffset = parameter - localParameter;
        if (localRequest >= order) {
            localRequest = degree;
        }
        if (periodic) {
            modulus = flatKnots.getLength() - degree - 1;
        } else {
            modulus = flatKnots.getLength() - degree;
        }

        const bsplineBasis = new BSplineCurveLocalBasis(localRequest, order);
        const errorCode = BSplineCurveAlgorithms.evaluateBSplineBasis(
            localRequest,
            order,
            flatKnots,
            localParameter,
            firstNonZeroBsplineIndex,
            bsplineBasis.getTable(),
        );
        if (errorCode !== 0) {
            return;
        }
        if (isExtrapolating[0]! === 0 && isExtrapolating[1]! === 0) {
            resultIndex = 0;
            let weightIndex = 0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0]!;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    poleResultArray[poleResultArrayOffset + resultIndex + coordinate] = 0.0;
                }
                weightResultArray[weightResultArrayOffset + weightIndex] = 0.0;

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        poleResultArray[poleResultArrayOffset + resultIndex + coordinate]! +=
                            polesArray[polesArrayOffset + (poleIndex - 1) * dimension + coordinate]! *
                            weightsArray[weightsArrayOffset + poleIndex - 1]! *
                            bsplineBasis.getValue(derivativeRow, functionIndex);
                    }
                    weightResultArray[weightResultArrayOffset + weightIndex]! +=
                        weightsArray[weightsArrayOffset + poleIndex - 1]! *
                        bsplineBasis.getValue(derivativeRow, functionIndex);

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
            let newRequest = derivativeRequest;
            if (newRequest > degree) {
                newRequest = degree;
            }
            const taylorCoefficients = new Float64Array((localRequest + 1) * dimension);
            resultIndex = 0;
            let inverseFactorial = 1.0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0]!;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] = 0.0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        taylorCoefficients[resultIndex + coordinate]! +=
                            polesArray[polesArrayOffset + (poleIndex - 1) * dimension + coordinate]! *
                            weightsArray[weightsArrayOffset + poleIndex - 1]! *
                            bsplineBasis.getValue(derivativeRow, functionIndex);
                    }
                    poleIndex = poleIndex % modulus;
                    poleIndex += 1;
                }

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate]! *= inverseFactorial;
                }
                resultIndex += dimension;
                inverseFactorial /= derivativeRow;
            }
            PolynomialAlgorithms.evaluatePolynomial(
                parameterOffset,
                newRequest,
                localRequest,
                dimension,
                taylorCoefficients,
                0,
                polesResults,
                polesResultsOffset,
            );
            resultIndex = 0;
            inverseFactorial = 1.0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0]!;
                taylorCoefficients[resultIndex] = 0.0;

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    taylorCoefficients[resultIndex]! +=
                        weightsArray[weightsArrayOffset + poleIndex - 1]! *
                        bsplineBasis.getValue(derivativeRow, functionIndex);
                    poleIndex = poleIndex % modulus;
                    poleIndex += 1;
                }
                taylorCoefficients[resultIndex]! *= inverseFactorial;
                resultIndex += 1;
                inverseFactorial /= derivativeRow;
            }
            PolynomialAlgorithms.evaluatePolynomial(
                parameterOffset,
                newRequest,
                localRequest,
                1,
                taylorCoefficients,
                0,
                weightsResults,
                weightsResultsOffset,
            );
        }
    }

    /**
     * Computes the poles of the BSpline giving the
     * derivatives of order <order>.
     *
     * The formula for the first order is
     *
     * newPole(i) = degree * (pole(i+1) - pole(i)) /
     * (knots(i+degree+1) - knots(i+1))
     *
     * This formula is repeated (degree is decremented at
     * each step).
     */
    public static computePolesOfDerivative(
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        length: number,
        order: number,
        poles: Float64Array,
        polesOffset: number,
    ): void {
        let coordinate: number;
        let span = degree;
        const knotArray = knots;
        const knotArrayOffset = knotsOffset;

        for (let step = 1; step <= order; step++) {
            const pole = poles;
            let poleOffset = polesOffset;
            const minimumSpan = span / Double.MAX_VALUE;

            for (let poleIndex = step; poleIndex < length; poleIndex++) {
                const knotSpan =
                    knotArray[knotArrayOffset + poleIndex + span]! - knotArray[knotArrayOffset + poleIndex]!;
                if (Math.abs(knotSpan) > minimumSpan) {
                    const coefficient = -span / knotSpan;
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        pole[poleOffset + coordinate]! -= pole[poleOffset + coordinate + dimension]!;
                        pole[poleOffset + coordinate]! *= coefficient;
                    }
                } else {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        pole[poleOffset + coordinate] =
                            span *
                            ((pole[poleOffset + coordinate + dimension]! - pole[poleOffset + coordinate]!) / knotSpan);
                    }
                }
                poleOffset += dimension;
            }
            span--;
        }
    }

    /**
     * Evaluates the value and derivatives at U from the local B-spline basis.
     * @param parameter parameter on the local knot span
     * @param degree polynomial degree
     * @param derivativeRequest highest derivative order; orders above degree are ignored
     * @param knots first element of the local flat knot array of 2 * degree values
     * @param dimension number of coordinates per pole
     * @param poles first element of (degree + 1) * dimension coordinates;
     * replaced by the point followed by derivatives up to min(N, degree)
     * @throws InvalidBSplineException if the local knot span cannot be evaluated
     */
    public static evaluateDerivativesWithBohmAlgorithm(
        parameter: number,
        degree: number,
        derivativeRequest: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
    ): void {
        if (degree === 0) {
            return;
        }
        const knotArray = knots;
        const knotArrayOffset = knotsOffset;
        if (knotArray[knotArrayOffset + degree]! <= knotArray[knotArrayOffset + degree - 1]!) {
            throw new InvalidBSplineException(
                "BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm: invalid local knot span",
            );
        }
        // Derivative evaluations share the basis across the control polygons.
        const isInSpan =
            parameter >= knotArray[knotArrayOffset + degree - 1]! && parameter <= knotArray[knotArrayOffset + degree]!;
        const isFirstClamped = isInSpan && parameter === knotArray[knotArrayOffset]!;
        const isLastClamped = isInSpan && parameter === knotArray[knotArrayOffset + 2 * degree - 1]!;
        const usesBasis = (derivativeRequest > 0 || degree > 3) && isInSpan;
        if (derivativeRequest === 0 && (isFirstClamped || isLastClamped)) {
            if (isLastClamped) {
                poles.set(
                    poles.subarray(polesOffset + degree * dimension, polesOffset + degree * dimension + dimension),
                    polesOffset,
                );
            }
            return;
        }
        if (derivativeRequest === 0 && !usesBasis) {
            BSplineCurveAlgorithms.evaluateDeBoor(parameter, degree, knots, knotsOffset, dimension, poles, polesOffset);
            return;
        }
        if (derivativeRequest < 0) {
            return;
        }
        const derivativeOrder = Math.min(derivativeRequest, degree);
        // At a clamped endpoint, only adjacent poles contribute to the requested derivatives.
        const firstPole = isLastClamped ? degree - derivativeOrder : 0;
        const numberOfWorkingPoles = (isFirstClamped || isLastClamped ? derivativeOrder : degree) + 1;
        const poleSize = dimension;
        const numberOfCoordinates = (degree + 1) * poleSize;
        const numberOfKnots = 2 * (degree + 1);
        const knotData = new Float64Array(numberOfKnots);
        knotData[0] = knotArray[knotArrayOffset]!;
        knotData.set(knotArray.subarray(knotArrayOffset, knotArrayOffset + 2 * degree), 1);
        knotData[2 * degree + 1] = knotArray[knotArrayOffset + 2 * degree - 1]!;
        const firstBasisRow = degree + 1 - derivativeOrder;
        const sizeOfBasis = usesBasis && !isFirstClamped && !isLastClamped ? (derivativeOrder + 1) * (degree + 1) : 0;
        let hasBasis = false;
        let basis: RangedArray2DOfDoubles | null = null;
        if (sizeOfBasis !== 0) {
            basis = new RangedArray2DOfDoubles(firstBasisRow, degree + 1, 1, degree + 1);
            // Derivative control polygons share the basis for every lower degree.
            const flatKnots = new RangedArrayOfDoubles(knotData, 0, 1, 2 * (degree + 1));
            const firstBasis = Int32Array.of(0);
            hasBasis =
                BSplineBasisRecurrence.evaluateBSplineBasis(
                    true,
                    0,
                    degree + 1,
                    flatKnots,
                    parameter,
                    firstBasis,
                    basis,
                    false,
                ) === 0;
        }
        const origin: Float64Array = new Float64Array(poleSize);
        const result: Float64Array = new Float64Array(poleSize);
        let workPoles: Float64Array | null = null;
        // Differentiation already leaves the constant control polygon at the highest order.
        for (let derivative = 0; derivative < degree && derivative <= derivativeOrder; ++derivative) {
            const currentDegree = degree - derivative;
            let hasValue = false;
            if (hasBasis) {
                const numberOfPoles = currentDegree + 1;
                // Reserve room for every weighted pole and the restored origin.
                const limit = Double.MAX_VALUE / (numberOfPoles + 1);
                hasValue = true;
                for (
                    let coordinateIndex = 0;
                    hasValue && coordinateIndex < numberOfPoles * poleSize;
                    ++coordinateIndex
                ) {
                    hasValue = Math.abs(poles[polesOffset + coordinateIndex]!) <= limit;
                }
                if (hasValue) {
                    BSplineBasisRecurrence.controlPolygonOrigin(numberOfPoles, poleSize, poles, polesOffset, origin, 0);
                    BSplineCurveAlgorithms.evaluateControlPolygon(
                        currentDegree,
                        poleSize,
                        poles,
                        polesOffset,
                        basis!.getData(),
                        basis!.getPosition(currentDegree + 1, 1),
                        origin,
                        0,
                        result,
                        0,
                    );
                }
            } else if (isFirstClamped || isLastClamped) {
                const poleIndex = isFirstClamped ? 0 : currentDegree;
                result.set(
                    poles.subarray(polesOffset + poleIndex * poleSize, polesOffset + poleIndex * poleSize + poleSize),
                    0,
                );
                hasValue = true;
            }
            let resultData = result;
            let resultDataOffset = 0;
            if (!hasValue && derivativeOrder === 0) {
                BSplineCurveAlgorithms.evaluateDeBoor(
                    parameter,
                    degree,
                    knots,
                    knotsOffset,
                    dimension,
                    poles,
                    polesOffset,
                );
                return;
            }
            if (!hasValue) {
                if (workPoles === null) {
                    workPoles = new Float64Array(numberOfCoordinates);
                }
                workPoles.set(poles.subarray(polesOffset, polesOffset + (currentDegree + 1) * poleSize), 0);
                BSplineCurveAlgorithms.evaluateDeBoor(
                    parameter,
                    currentDegree,
                    knotData,
                    derivative + 1,
                    dimension,
                    workPoles,
                    0,
                );
                resultData = workPoles;
                resultDataOffset = 0;
            }
            if (derivativeOrder === 0) {
                poles.set(resultData.subarray(resultDataOffset, resultDataOffset + poleSize), polesOffset);
                return;
            }
            if (derivative < derivativeOrder) {
                BSplineCurveAlgorithms.computePolesOfDerivative(
                    currentDegree,
                    knotData,
                    derivative + firstPole,
                    dimension,
                    numberOfWorkingPoles - derivative,
                    1,
                    poles,
                    polesOffset + firstPole * poleSize,
                );
            }
            // Differentiation frees the last pole for the current result.
            poles.set(
                resultData.subarray(resultDataOffset, resultDataOffset + poleSize),
                polesOffset + currentDegree * poleSize,
            );
        }
        // Results were stored from the last pole to the first pole.
        const numberOfPairs = Math.min(derivativeOrder + 1, Math.trunc((degree + 1) / 2));
        for (let poleIndex = 0; poleIndex < numberOfPairs; ++poleIndex) {
            const firstPosition = polesOffset + poleIndex * poleSize;
            const lastPosition = polesOffset + (degree - poleIndex) * poleSize;
            for (let coordinate = 0; coordinate < poleSize; ++coordinate) {
                const firstCoordinate = poles[firstPosition + coordinate]!;
                poles[firstPosition + coordinate] = poles[lastPosition + coordinate]!;
                poles[lastPosition + coordinate] = firstCoordinate;
            }
        }
    }

    /** Used as argument for a non rational curve. */
    public static noWeights(): RangedArrayOfDoubles | null {
        return null;
    }

    /** methods for 1 dimensional BSplines */
    public static buildEvaluationPoles(
        degree: number,
        index: number,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        localPoles: Float64Array,
        localPolesOffset: number,
    ): void {
        _BSplineCurveComputation.buildEvaluationPoles(
            _BSplineCurveTraits.ONE_DIMENSION,
            degree,
            index,
            poles,
            weights,
            localPoles,
            localPolesOffset,
            false,
        );
    }

    public static computePoint(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): number;
    public static computePoint<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point;
    public static computePoint<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point;
    public static computePoint(...args: unknown[]): unknown {
        if (args[4] instanceof RangedArrayOfDoubles) {
            return BSplineCurveAlgorithms.computePointInOneDimension(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArrayOfDoubles,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        if (args.length !== 3) {
            return BSplineCurveAlgorithms.computePointOfBSpline(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArray<Vector3Dd>,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        return BSplineCurveAlgorithms.computePointOfBezier(
            ...(args as [parameter: number, poles: RangedArray<Vector3Dd>, weights: RangedArrayOfDoubles]),
        );
    }

    private static computePointInOneDimension(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): number {
        return _BSplineCurveComputation.computePoint(
            _BSplineCurveTraits.ONE_DIMENSION,
            parameter,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computePointOfBSpline<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point {
        return _BSplineCurveComputation.computePoint(
            _BSplineCurveTraits.of(poles),
            parameter,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computePointOfBezier<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point {
        const degree = poles.getLength() - 1;
        const bezierKnots = new _BSplineCurveKnotArrays(degree);
        return BSplineCurveAlgorithms.computePoint(
            parameter,
            1,
            degree,
            false,
            poles,
            weights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
        );
    }

    public static computeUpToFirstDerivative(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array;
    public static computeUpToFirstDerivative<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[];
    public static computeUpToFirstDerivative<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[];
    public static computeUpToFirstDerivative(...args: unknown[]): Float64Array | unknown[] {
        if (args[4] instanceof RangedArrayOfDoubles) {
            return BSplineCurveAlgorithms.computeUpToFirstDerivativeInOneDimension(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArrayOfDoubles,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        if (args.length !== 3) {
            return BSplineCurveAlgorithms.computeUpToFirstDerivativeOfBSpline(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArray<Vector3Dd>,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        return BSplineCurveAlgorithms.computeUpToFirstDerivativeOfBezier(
            ...(args as [parameter: number, poles: RangedArray<Vector3Dd>, weights: RangedArrayOfDoubles]),
        );
    }

    private static computeUpToFirstDerivativeInOneDimension(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array {
        return BSplineCurveAlgorithms.getValues(
            _BSplineCurveComputation.computeUpToFirstDerivative(
                _BSplineCurveTraits.ONE_DIMENSION,
                parameter,
                index,
                degree,
                periodic,
                poles,
                weights,
                knots,
                multiplicities,
            ),
        );
    }

    private static computeUpToFirstDerivativeOfBSpline<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToFirstDerivative(
            _BSplineCurveTraits.of(poles),
            parameter,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computeUpToFirstDerivativeOfBezier<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[] {
        const degree = poles.getLength() - 1;
        const bezierKnots = new _BSplineCurveKnotArrays(degree);
        return BSplineCurveAlgorithms.computeUpToFirstDerivative(
            parameter,
            1,
            degree,
            false,
            poles,
            weights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
        );
    }

    public static computeUpToSecondDerivative(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array;
    public static computeUpToSecondDerivative<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[];
    public static computeUpToSecondDerivative<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[];
    public static computeUpToSecondDerivative(...args: unknown[]): Float64Array | unknown[] {
        if (args[4] instanceof RangedArrayOfDoubles) {
            return BSplineCurveAlgorithms.computeUpToSecondDerivativeInOneDimension(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArrayOfDoubles,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        if (args.length !== 3) {
            return BSplineCurveAlgorithms.computeUpToSecondDerivativeOfBSpline(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArray<Vector3Dd>,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        return BSplineCurveAlgorithms.computeUpToSecondDerivativeOfBezier(
            ...(args as [parameter: number, poles: RangedArray<Vector3Dd>, weights: RangedArrayOfDoubles]),
        );
    }

    private static computeUpToSecondDerivativeInOneDimension(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array {
        return BSplineCurveAlgorithms.getValues(
            _BSplineCurveComputation.computeUpToSecondDerivative(
                _BSplineCurveTraits.ONE_DIMENSION,
                parameter,
                index,
                degree,
                periodic,
                poles,
                weights,
                knots,
                multiplicities,
            ),
        );
    }

    private static computeUpToSecondDerivativeOfBSpline<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToSecondDerivative(
            _BSplineCurveTraits.of(poles),
            parameter,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computeUpToSecondDerivativeOfBezier<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[] {
        const degree = poles.getLength() - 1;
        const bezierKnots = new _BSplineCurveKnotArrays(degree);
        return BSplineCurveAlgorithms.computeUpToSecondDerivative(
            parameter,
            1,
            degree,
            false,
            poles,
            weights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
        );
    }

    public static computeUpToThirdDerivative(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array;
    public static computeUpToThirdDerivative<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[];
    public static computeUpToThirdDerivative<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[];
    public static computeUpToThirdDerivative(...args: unknown[]): Float64Array | unknown[] {
        if (args[4] instanceof RangedArrayOfDoubles) {
            return BSplineCurveAlgorithms.computeUpToThirdDerivativeInOneDimension(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArrayOfDoubles,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        if (args.length !== 3) {
            return BSplineCurveAlgorithms.computeUpToThirdDerivativeOfBSpline(
                ...(args as [
                    parameter: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArray<Vector3Dd>,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        return BSplineCurveAlgorithms.computeUpToThirdDerivativeOfBezier(
            ...(args as [parameter: number, poles: RangedArray<Vector3Dd>, weights: RangedArrayOfDoubles]),
        );
    }

    private static computeUpToThirdDerivativeInOneDimension(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Float64Array {
        return BSplineCurveAlgorithms.getValues(
            _BSplineCurveComputation.computeUpToThirdDerivative(
                _BSplineCurveTraits.ONE_DIMENSION,
                parameter,
                index,
                degree,
                periodic,
                poles,
                weights,
                knots,
                multiplicities,
            ),
        );
    }

    private static computeUpToThirdDerivativeOfBSpline<Point>(
        parameter: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToThirdDerivative(
            _BSplineCurveTraits.of(poles),
            parameter,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computeUpToThirdDerivativeOfBezier<Point>(
        parameter: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): Point[] {
        const degree = poles.getLength() - 1;
        const bezierKnots = new _BSplineCurveKnotArrays(degree);
        return BSplineCurveAlgorithms.computeUpToThirdDerivative(
            parameter,
            1,
            degree,
            false,
            poles,
            weights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
        );
    }

    public static computeDerivative(
        parameter: number,
        derivativeOrder: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): number;
    public static computeDerivative<Point>(
        parameter: number,
        derivativeOrder: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point;
    public static computeDerivative(...args: unknown[]): unknown {
        if (args[5] instanceof RangedArrayOfDoubles) {
            return BSplineCurveAlgorithms.computeDerivativeInOneDimension(
                ...(args as [
                    parameter: number,
                    derivativeOrder: number,
                    index: number,
                    degree: number,
                    periodic: boolean,
                    poles: RangedArrayOfDoubles,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                ]),
            );
        }
        return BSplineCurveAlgorithms.computeDerivativeOfBSpline(
            ...(args as [
                parameter: number,
                derivativeOrder: number,
                index: number,
                degree: number,
                periodic: boolean,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
            ]),
        );
    }

    private static computeDerivativeInOneDimension(
        parameter: number,
        derivativeOrder: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArrayOfDoubles,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): number {
        return _BSplineCurveComputation.computeDerivative(
            _BSplineCurveTraits.ONE_DIMENSION,
            parameter,
            derivativeOrder,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    private static computeDerivativeOfBSpline<Point>(
        parameter: number,
        derivativeOrder: number,
        index: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point {
        return _BSplineCurveComputation.computeDerivative(
            _BSplineCurveTraits.of(poles),
            parameter,
            derivativeOrder,
            index,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    /**
     * This evaluates the Bspline Basis at a
     * given parameter up to the
     * requested derivativeRequest and store the
     * result in the array basis in the
     * following fashion
     * BSplineBasis(1,1)   =
     * value of first non vanishing
     * Bspline function which has Index firstIndex
     * basis(1,2)   =
     * value of second non vanishing
     * Bspline function which has Index
     * firstIndex + 1
     * basis(1,n)   =
     * value of second non vanishing non vanishing
     * Bspline function which has Index
     * firstIndex + n (n <= order)
     * BSplineBasis(2,1)   =
     * value of derivative of first non vanishing
     * Bspline function which has Index firstIndex
     * BSplineBasis(N,1)   =
     * value of Nth derivative of first non vanishing
     * Bspline function which has Index firstIndex
     * if N <= derivativeRequest + 1
     */
    public static evaluateBSplineBasis(
        derivativeRequest: number,
        order: number,
        flatKnots: RangedArrayOfDoubles,
        parameter: number,
        firstIndex: Int32Array,
        basis: RangedArray2DOfDoubles,
        periodic = false,
    ): number {
        return BSplineBasisRecurrence.evaluateBSplineBasis(
            false,
            derivativeRequest,
            order,
            flatKnots,
            parameter,
            firstIndex,
            basis,
            periodic,
        );
    }

    private static getValues(points: number[]): Float64Array {
        const values = new Float64Array(points.length);
        for (let index = 0; index < points.length; index++) {
            values[index] = points[index]!;
        }
        return values;
    }

    private static evaluateControlPolygon(
        degree: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        weights: Float64Array,
        weightsOffset: number,
        origin: Float64Array,
        originOffset: number,
        result: Float64Array,
        resultOffset: number,
    ): void {
        // Accumulate coordinates together for contiguous access to each pole.
        for (let coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate] = 0.0;
        }
        for (let poleIndex = 0; poleIndex <= degree; ++poleIndex) {
            const weight = weights[weightsOffset + poleIndex]!;
            if (weight === 0.0) {
                continue;
            }
            const poleData = poles;
            const poleDataOffset = polesOffset + poleIndex * dimension;
            for (let coordinate = 0; coordinate < dimension; ++coordinate) {
                result[resultOffset + coordinate]! +=
                    weight * (poleData[poleDataOffset + coordinate]! - origin[originOffset + coordinate]!);
            }
        }
        for (let coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate]! += origin[originOffset + coordinate]!;
        }
    }

    private static evaluateDeBoor(
        parameter: number,
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
    ): void {
        if (degree === 0) {
            return;
        }
        const poleSize = dimension;
        const origin: Float64Array = new Float64Array(poleSize);
        BSplineBasisRecurrence.translateControlPolygon(degree + 1, poleSize, poles, polesOffset, origin, 0);
        const knotArray = knots;
        const knotArrayOffset = knotsOffset;
        for (let level = 0; level < degree; ++level) {
            const currentPole = poles;
            let currentPoleOffset = polesOffset;
            for (let poleIndex = 0; poleIndex < degree - level; ++poleIndex) {
                const knotDistance =
                    knotArray[knotArrayOffset + degree + poleIndex]! - knotArray[knotArrayOffset + level + poleIndex]!;
                const leftWeight = (knotArray[knotArrayOffset + degree + poleIndex]! - parameter) / knotDistance;
                // Anchor interpolation at the nearer pole to retain constant coordinates
                // and exact endpoints, including when the other pole is much larger.
                const isRightNear = leftWeight <= 0.5;
                // Compute the small weight from its own knot distance. Subtracting a
                // weight rounded to one would discard a valid endpoint contribution.
                const weight = isRightNear
                    ? leftWeight
                    : (parameter - knotArray[knotArrayOffset + level + poleIndex]!) / knotDistance;
                const basePole = currentPole;
                const basePoleOffset = isRightNear ? currentPoleOffset + dimension : currentPoleOffset;
                const otherPole = currentPole;
                const otherPoleOffset = isRightNear ? currentPoleOffset : currentPoleOffset + dimension;
                if (weight === 0.0) {
                    currentPole.set(basePole.subarray(basePoleOffset, basePoleOffset + poleSize), currentPoleOffset);
                    currentPoleOffset += dimension;
                    continue;
                }
                for (let coordinate = 0; coordinate < dimension; ++coordinate) {
                    const baseValue = basePole[basePoleOffset + coordinate]!;
                    const otherValue = otherPole[otherPoleOffset + coordinate]!;
                    // Opposite signs can overflow the difference despite a finite interpolation.
                    const hasOppositeSigns =
                        (baseValue < 0.0 && otherValue > 0.0) || (baseValue > 0.0 && otherValue < 0.0);
                    currentPole[currentPoleOffset + coordinate] = hasOppositeSigns
                        ? (1.0 - weight) * baseValue + weight * otherValue
                        : JavaMath.fma(weight, otherValue - baseValue, baseValue);
                }
                currentPoleOffset += dimension;
            }
        }
        // The first coordinate block holds the evaluated point.
        for (let coordinate = 0; coordinate < poleSize; ++coordinate) {
            poles[polesOffset + coordinate]! += origin[coordinate]!;
        }
    }
}
