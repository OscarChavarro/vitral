import { Double } from "../../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import type { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { Vector2Dd } from "../../linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialEvaluation } from "./PolynomialEvaluation.js";

/**
 * Basic operations with polynomials of one and two variables, and with the poles, weights and coefficients that define
 * them. It is the `PLib` of OCCT.
 * Note: weight arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights passed.
 */
export class PolynomialAlgorithms {
    /** Triangle of Pascal: the row n has the binomial coefficients C(n, k), with k from 0 to n */
    private static readonly BINOMIAL_COEFFICIENTS: Int32Array[] = [
        Int32Array.of(1),
        Int32Array.of(1, 1),
        Int32Array.of(1, 2, 1),
        Int32Array.of(1, 3, 3, 1),
        Int32Array.of(1, 4, 6, 4, 1),
        Int32Array.of(1, 5, 10, 10, 5, 1),
        Int32Array.of(1, 6, 15, 20, 15, 6, 1),
        Int32Array.of(1, 7, 21, 35, 35, 21, 7, 1),
        Int32Array.of(1, 8, 28, 56, 70, 56, 28, 8, 1),
        Int32Array.of(1, 9, 36, 84, 126, 126, 84, 36, 9, 1),
        Int32Array.of(1, 10, 45, 120, 210, 252, 210, 120, 45, 10, 1),
        Int32Array.of(1, 11, 55, 165, 330, 462, 462, 330, 165, 55, 11, 1),
        Int32Array.of(1, 12, 66, 220, 495, 792, 924, 792, 495, 220, 66, 12, 1),
        Int32Array.of(1, 13, 78, 286, 715, 1287, 1716, 1716, 1287, 715, 286, 78, 13, 1),
        Int32Array.of(1, 14, 91, 364, 1001, 2002, 3003, 3432, 3003, 2002, 1001, 364, 91, 14, 1),
        Int32Array.of(1, 15, 105, 455, 1365, 3003, 5005, 6435, 6435, 5005, 3003, 1365, 455, 105, 15, 1),
        Int32Array.of(1, 16, 120, 560, 1820, 4368, 8008, 11440, 12870, 11440, 8008, 4368, 1820, 560, 120, 16, 1),
        Int32Array.of(
            1,
            17,
            136,
            680,
            2380,
            6188,
            12376,
            19448,
            24310,
            24310,
            19448,
            12376,
            6188,
            2380,
            680,
            136,
            17,
            1,
        ),
        Int32Array.of(
            1,
            18,
            153,
            816,
            3060,
            8568,
            18564,
            31824,
            43758,
            48620,
            43758,
            31824,
            18564,
            8568,
            3060,
            816,
            153,
            18,
            1,
        ),
        Int32Array.of(
            1,
            19,
            171,
            969,
            3876,
            11628,
            27132,
            50388,
            75582,
            92378,
            92378,
            75582,
            50388,
            27132,
            11628,
            3876,
            969,
            171,
            19,
            1,
        ),
        Int32Array.of(
            1,
            20,
            190,
            1140,
            4845,
            15504,
            38760,
            77520,
            125970,
            167960,
            184756,
            167960,
            125970,
            77520,
            38760,
            15504,
            4845,
            1140,
            190,
            20,
            1,
        ),
        Int32Array.of(
            1,
            21,
            210,
            1330,
            5985,
            20349,
            54264,
            116280,
            203490,
            293930,
            352716,
            352716,
            293930,
            203490,
            116280,
            54264,
            20349,
            5985,
            1330,
            210,
            21,
            1,
        ),
        Int32Array.of(
            1,
            22,
            231,
            1540,
            7315,
            26334,
            74613,
            170544,
            319770,
            497420,
            646646,
            705432,
            646646,
            497420,
            319770,
            170544,
            74613,
            26334,
            7315,
            1540,
            231,
            22,
            1,
        ),
        Int32Array.of(
            1,
            23,
            253,
            1771,
            8855,
            33649,
            100947,
            245157,
            490314,
            817190,
            1144066,
            1352078,
            1352078,
            1144066,
            817190,
            490314,
            245157,
            100947,
            33649,
            8855,
            1771,
            253,
            23,
            1,
        ),
        Int32Array.of(
            1,
            24,
            276,
            2024,
            10626,
            42504,
            134596,
            346104,
            735471,
            1307504,
            1961256,
            2496144,
            2704156,
            2496144,
            1961256,
            1307504,
            735471,
            346104,
            134596,
            42504,
            10626,
            2024,
            276,
            24,
            1,
        ),
        Int32Array.of(
            1,
            25,
            300,
            2300,
            12650,
            53130,
            177100,
            480700,
            1081575,
            2042975,
            3268760,
            4457400,
            5200300,
            5200300,
            4457400,
            3268760,
            2042975,
            1081575,
            480700,
            177100,
            53130,
            12650,
            2300,
            300,
            25,
            1,
        ),
    ];
    /** Greatest degree of the polynomials, and so of the B-spline curves and surfaces. */
    public static readonly MAXIMUM_DEGREE: number = 25;

    /** Used as argument for a non rational functions */
    public static noWeights(): RangedArrayOfDoubles | null {
        return null;
    }

    /** Used as argument for a non rational functions */
    public static noSurfaceWeights(): RangedArray2DOfDoubles | null {
        return null;
    }

    /** Copies in poleCoordinates the coordinates of the poles, which are Vector2Dd or Vector3Dd. */
    public static copyPolesToCoordinates<Point>(poles: RangedArray<Point>, poleCoordinates: RangedArrayOfDoubles): void;

    /** Copies in poleCoordinates the coordinates of the poles multiplied by their weights, and the weights. */
    public static copyPolesToCoordinates<Point>(
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        poleCoordinates: RangedArrayOfDoubles,
    ): void;
    public static copyPolesToCoordinates(...args: unknown[]): void {
        if (args.length === 2) {
            PolynomialAlgorithms.copyPolesToCoordinatesWithoutWeights(
                ...(args as [poles: RangedArray<Vector3Dd>, poleCoordinates: RangedArrayOfDoubles]),
            );
            return;
        }
        PolynomialAlgorithms.copyPolesToCoordinatesWithWeights(
            ...(args as [
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                poleCoordinates: RangedArrayOfDoubles,
            ]),
        );
    }

    private static copyPolesToCoordinatesWithoutWeights<Point>(
        poles: RangedArray<Point>,
        poleCoordinates: RangedArrayOfDoubles,
    ): void {
        let coordinateIndex = poleCoordinates.getLower();
        const lowerIndex = poles.getLower();
        const upperIndex = poles.getUpper();

        for (let poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            for (const coordinate of PolynomialAlgorithms.getCoordinates(poles.getValue(poleIndex))) {
                poleCoordinates.setValue(coordinateIndex, coordinate);
                coordinateIndex++;
            }
        }
    }

    private static copyPolesToCoordinatesWithWeights<Point>(
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        poleCoordinates: RangedArrayOfDoubles,
    ): void {
        let coordinateIndex = poleCoordinates.getLower();
        const lowerIndex = poles.getLower();
        const upperIndex = poles.getUpper();

        for (let poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            const weight = weights!.getValue(poleIndex);
            for (const coordinate of PolynomialAlgorithms.getCoordinates(poles.getValue(poleIndex))) {
                poleCoordinates.setValue(coordinateIndex, coordinate * weight);
                coordinateIndex++;
            }
            poleCoordinates.setValue(coordinateIndex, weight);
            coordinateIndex++;
        }
    }

    /** Copies from poleCoordinates the coordinates of the poles, whose type is the one of the elements of the array. */
    public static copyCoordinatesToPoles<Point>(poleCoordinates: RangedArrayOfDoubles, poles: RangedArray<Point>): void;

    /** Copies from poleCoordinates the weights and the coordinates of the poles divided by them. */
    public static copyCoordinatesToPoles<Point>(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): void;
    public static copyCoordinatesToPoles(...args: unknown[]): void {
        if (args.length === 2) {
            PolynomialAlgorithms.copyCoordinatesToPolesWithoutWeights(
                ...(args as [poleCoordinates: RangedArrayOfDoubles, poles: RangedArray<Vector3Dd>]),
            );
            return;
        }
        PolynomialAlgorithms.copyCoordinatesToPolesWithWeights(
            ...(args as [
                poleCoordinates: RangedArrayOfDoubles,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles,
            ]),
        );
    }

    private static copyCoordinatesToPolesWithoutWeights<Point>(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
    ): void {
        let coordinateIndex = poleCoordinates.getLower();
        const lowerIndex = poles.getLower();
        const upperIndex = poles.getUpper();

        for (let poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            const point = poles.getValue(poleIndex);
            const coordinates = PolynomialAlgorithms.getCoordinates(point);
            for (let coordinate = 0; coordinate < coordinates.length; coordinate++) {
                coordinates[coordinate] = poleCoordinates.getValue(coordinateIndex);
                coordinateIndex++;
            }
            poles.setValue(poleIndex, PolynomialAlgorithms.createPoint(point, coordinates));
        }
    }

    private static copyCoordinatesToPolesWithWeights<Point>(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
    ): void {
        let coordinateIndex = poleCoordinates.getLower();
        const lowerIndex = poles.getLower();
        const upperIndex = poles.getUpper();

        for (let poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            const point = poles.getValue(poleIndex);
            const coordinates = PolynomialAlgorithms.getCoordinates(point);
            const weight = poleCoordinates.getValue(coordinateIndex + coordinates.length);
            weights!.setValue(poleIndex, weight);
            for (let coordinate = 0; coordinate < coordinates.length; coordinate++) {
                coordinates[coordinate] = poleCoordinates.getValue(coordinateIndex) / weight;
                coordinateIndex++;
            }
            poles.setValue(poleIndex, PolynomialAlgorithms.createPoint(point, coordinates));
            coordinateIndex++;
        }
    }

    private static getCoordinates(point: unknown): Float64Array {
        if (point instanceof Vector3Dd) {
            const point3D = point as Vector3Dd;
            return Float64Array.of(point3D.x(), point3D.y(), point3D.z());
        }
        if (point instanceof Vector2Dd) {
            const point2D = point as Vector2Dd;
            return Float64Array.of(point2D.x(), point2D.y());
        }
        throw new IllegalArgumentException("PolynomialAlgorithms: unsupported type of point");
    }

    /** A point of the same type as the sample. */
    private static createPoint<Point>(sample: Point, coordinates: Float64Array): Point {
        if (sample instanceof Vector3Dd) {
            return new Vector3Dd(coordinates[0]!, coordinates[1]!, coordinates[2]!) as Point;
        }
        return new Vector2Dd(coordinates[0]!, coordinates[1]!) as Point;
    }

    /** Returns the number of combinations of chosen elements from total ones. total should be <= MAXIMUM_DEGREE. */
    public static getBinomialCoefficient(total: number, chosen: number): number {
        const row = PolynomialAlgorithms.BINOMIAL_COEFFICIENTS[total]!;
        return chosen > total ? 0.0 : row[chosen]!;
    }

    /**
     * Performs Horner method with synthetic division for derivatives
     * parameter <U>, with <degree> and <dimension>.
     * polynomialCoefficients are stored in the following fashion
     * <pre>
     * c0(1)      c0(2) ....       c0(dimension)
     * c1(1)      c1(2) ....       c1(dimension)
     *
     * cDegree(1) cDegree(2) ....  cDegree(dimension)
     * </pre>
     * where the polynomial is defined as :
     * <pre>
     * 2                     degree
     * c0 + c1 X + c2 X  +  ....   cDegree X
     * </pre>
     * results stores the result in the following format
     * <pre>
     * f(1)             f(2)  ....     f(dimension)
     * (1)           (1)              (1)
     * f  (1)        f   (2) ....     f   (dimension)
     *
     * (derivativeRequest)            (derivativeRequest)
     * f  (1)                         f   (dimension)
     * </pre>
     * this just evaluates the point at parameter U
     *
     * Warning: <results> and <polynomialCoefficients> must be dimensioned properly
     */
    public static evaluatePolynomial(
        parameter: number,
        derivativeRequest: number,
        degree: number,
        dimension: number,
        polynomialCoefficients: Float64Array,
        polynomialCoefficientsOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): void {
        const coefficients = polynomialCoefficients;
        let coefficientsOffset = polynomialCoefficientsOffset + degree * dimension;
        const resultArray = results;
        const resultArrayOffset = resultsOffset;

        switch (derivativeRequest) {
            case 1: {
                PolynomialAlgorithms.evaluateUpToFirstDerivatives(
                    resultArray,
                    resultArrayOffset,
                    coefficients,
                    coefficientsOffset,
                    degree,
                    parameter,
                    dimension,
                );
                break;
            }
            case 2: {
                PolynomialAlgorithms.evaluateUpToSecondDerivatives(
                    resultArray,
                    resultArrayOffset,
                    coefficients,
                    coefficientsOffset,
                    degree,
                    parameter,
                    dimension,
                );
                break;
            }
            default: {
                // General case for derivativeRequest > 2
                const resultSize = (1 + derivativeRequest) * dimension;
                for (let resultIndex = 0; resultIndex < resultSize; ++resultIndex) {
                    resultArray[resultArrayOffset + resultIndex] = 0.0;
                }

                for (let step = 0; step <= degree; ++step) {
                    let derivativeValues = resultArray;
                    let derivativeValuesOffset = resultArrayOffset + resultSize - dimension;
                    // Calculating derivatives of the polynomial
                    for (let derivativeOrder = derivativeRequest; derivativeOrder > 0; --derivativeOrder) {
                        const lowerValues = derivativeValues;
                        const lowerValuesOffset = derivativeValuesOffset - dimension;
                        for (let component = 0; component < dimension; ++component) {
                            derivativeValues[derivativeValuesOffset + component] =
                                derivativeValues[derivativeValuesOffset + component]! * parameter +
                                lowerValues[lowerValuesOffset + component]! * derivativeOrder;
                        }
                        derivativeValues = lowerValues;
                        derivativeValuesOffset = lowerValuesOffset;
                    }
                    // Calculating the value of the polynomial
                    for (let component = 0; component < dimension; ++component) {
                        derivativeValues[derivativeValuesOffset + component] =
                            derivativeValues[derivativeValuesOffset + component]! * parameter +
                            coefficients[coefficientsOffset + component]!;
                    }
                    coefficientsOffset -= dimension;
                }
            }
        }
    }

    /** Same as above with DerivativeOrder = 0; */
    public static evaluatePolynomialWithoutDerivatives(
        parameter: number,
        degree: number,
        dimension: number,
        degreeDimension: number,
        polynomialCoefficients: Float64Array,
        polynomialCoefficientsOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): void {
        const coefficients = polynomialCoefficients;
        const coefficientsOffset = polynomialCoefficientsOffset + degreeDimension;
        const resultArray = results;
        const resultArrayOffset = resultsOffset;

        PolynomialAlgorithms.evaluateValues(
            resultArray,
            resultArrayOffset,
            coefficients,
            coefficientsOffset,
            degree,
            parameter,
            dimension,
        );
    }

    /**
     * Applies evalPolynomial twice to evaluate the derivative
     * of orders uDerivativeRequest in U, vDerivativeRequest in V
     * at parameters U,V
     *
     * polynomialCoefficients are stored in the following fashion
     * <pre>
     * c00(1)  ....       c00(dimension)
     * c10(1)  ....       c10(dimension)
     * ....
     * cm0(1)  ....       cm0(dimension)
     * ....
     * c01(1)  ....       c01(dimension)
     * c11(1)  ....       c11(dimension)
     * ....
     * cm1(1)  ....       cm1(dimension)
     * ....
     * c0n(1)  ....       c0n(dimension)
     * c1n(1)  ....       c1n(dimension)
     * ....
     * cmn(1)  ....       cmn(dimension)
     * </pre>
     * where the polynomial is defined as :
     * <pre>
     * 2                 m
     * c00 + c10 U + c20 U  +  ....  + cm0 U
     * 2                   m
     * + c01 V + c11 UV + c21 U V  +  ....  + cm1 U  V
     * n               m n
     * + .... + c0n V +  ....  + cmn U V
     * </pre>
     * with m = uDegree and n = vDegree
     *
     * results stores the result in the following format
     * <pre>
     * f(1)             f(2)  ....     f(dimension)
     * </pre>
     * Warning: <results> and <polynomialCoefficients> must be dimensioned properly
     */
    public static evaluateTwoVariablePolynomial(
        uParameter: number,
        vParameter: number,
        uDerivativeRequest: number,
        vDerivativeRequest: number,
        uDegree: number,
        vDegree: number,
        dimension: number,
        polynomialCoefficients: Float64Array,
        polynomialCoefficientsOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): void {
        const uDimension = (vDegree + 1) * dimension;
        let index = uDimension * uDerivativeRequest;
        const curve = new RangedArrayOfDoubles(1, uDimension * (uDerivativeRequest + 1));
        const point = new RangedArrayOfDoubles(1, dimension * (vDerivativeRequest + 1));
        const curveArray = curve.getData();
        const curveArrayOffset = curve.getPosition(1);
        const pointArray = point.getData();
        const pointArrayOffset = point.getPosition(1);
        const resultArray = results;
        const resultArrayOffset = resultsOffset;

        PolynomialAlgorithms.evaluatePolynomial(
            uParameter,
            uDerivativeRequest,
            uDegree,
            uDimension,
            polynomialCoefficients,
            polynomialCoefficientsOffset,
            curveArray,
            curveArrayOffset,
        );

        PolynomialAlgorithms.evaluatePolynomial(
            vParameter,
            vDerivativeRequest,
            vDegree,
            dimension,
            curveArray,
            curveArrayOffset + index,
            pointArray,
            pointArrayOffset,
        );

        index = dimension * vDerivativeRequest;

        for (let component = 0; component < dimension; component++) {
            resultArray[resultArrayOffset + component] = pointArray[pointArrayOffset + index + component]!;
        }
    }

    /**
     * Performs the Lagrange Interpolation of
     * given series of points with given parameters
     * with the requested derivative order
     * results will store things in the following format
     * with d = derivativeRequest
     * <pre>
     * [0],             [dimension-1]              : value
     * [dimension],     [dimension  + dimension-1] : first derivative
     *
     * [d *dimension],  [d*dimension + dimension-1]: dth   derivative
     * </pre>
     */
    public static evaluateLagrange(
        parameter: number,
        derivativeRequest: number,
        degree: number,
        dimension: number,
        values: Float64Array,
        valuesOffset: number,
        parameters: Float64Array,
        parametersOffset: number,
        results: Float64Array,
        resultsOffset: number,
    ): number {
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
        let coordinate: number;
        let rowStart: number;
        let previousRowStart: number;
        let returnCode = 0;
        let localRequest = derivativeRequest;
        let parameterArray: Float64Array | null = null;
        let parameterArrayOffset = 0;
        let difference: number;
        let pointsArray: Float64Array | null = null;
        let pointsArrayOffset = 0;
        let resultArray: Float64Array | null = null;
        let resultArrayOffset = 0;

        pointsArray = values;
        pointsArrayOffset = valuesOffset;
        parameterArray = parameters;
        parameterArrayOffset = parametersOffset;
        resultArray = results;
        resultArrayOffset = resultsOffset;
        if (localRequest >= degree) {
            localRequest = degree;
        }
        const numberOfDifferences = (degree + 1) * dimension;
        const dividedDifferencesArray = new Float64Array(numberOfDifferences);
        //
        //  Build the divided differences array
        //
        for (let coordinateIndex = 0; coordinateIndex < (degree + 1) * dimension; coordinateIndex++) {
            dividedDifferencesArray[coordinateIndex] = pointsArray[pointsArrayOffset + coordinateIndex]!;
        }

        for (let level = degree; level >= 0; level--) {
            for (let pointIndex = degree; pointIndex > degree - level; pointIndex--) {
                rowStart = pointIndex * dimension;
                previousRowStart = rowStart - dimension;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    dividedDifferencesArray[rowStart + coordinate]! -=
                        dividedDifferencesArray[previousRowStart + coordinate]!;
                }
                difference =
                    parameterArray[parameterArrayOffset + pointIndex]! -
                    parameterArray[parameterArrayOffset + pointIndex - degree - 1 + level]!;
                if (Math.abs(difference) < Double.MIN_NORMAL) {
                    returnCode = 1;
                    return returnCode;
                }
                difference = 1.0 / difference;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    dividedDifferencesArray[rowStart + coordinate]! *= difference;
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
            resultArray[resultArrayOffset + coordinate] = dividedDifferencesArray[rowStart + coordinate]!;
        }

        for (let coordinateIndex = dimension; coordinateIndex < (localRequest + 1) * dimension; coordinateIndex++) {
            resultArray[resultArrayOffset + coordinateIndex] = 0.0;
        }

        for (let pointIndex = degree; pointIndex >= 1; pointIndex--) {
            difference = parameter - parameterArray[parameterArrayOffset + pointIndex - 1]!;

            for (let derivativeOrder = localRequest; derivativeOrder > 0; derivativeOrder--) {
                rowStart = derivativeOrder * dimension;
                previousRowStart = rowStart - dimension;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    resultArray[resultArrayOffset + rowStart + coordinate]! *= difference;
                    resultArray[resultArrayOffset + rowStart + coordinate]! +=
                        resultArray[resultArrayOffset + previousRowStart + coordinate]! * derivativeOrder;
                }
            }
            rowStart = (pointIndex - 1) * dimension;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                resultArray[resultArrayOffset + coordinate]! *= difference;
                resultArray[resultArrayOffset + coordinate]! += dividedDifferencesArray[rowStart + coordinate]!;
            }
        }
        return returnCode;
    }

    /**
     * Evaluation of only value using a local array.
     * Writes to output only at the end.
     */
    private static evaluateValues(
        result: Float64Array,
        resultOffset: number,
        coefficients: Float64Array,
        coefficientsOffset: number,
        degree: number,
        parameter: number,
        dimension: number,
    ): void {
        const values = new Float64Array(dimension);
        PolynomialEvaluation.evaluatePolynomialValue(
            Math.max(degree, 0),
            dimension,
            parameter,
            coefficients,
            (step) => coefficientsOffset - step * dimension,
            values,
            0,
        );

        for (let component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component]!;
        }
    }

    /**
     * Evaluation of value and first derivative using local arrays.
     * Fuses derivative and value loops to read each value only once per iteration.
     */
    private static evaluateUpToFirstDerivatives(
        result: Float64Array,
        resultOffset: number,
        coefficients: Float64Array,
        coefficientsOffset: number,
        degree: number,
        parameter: number,
        dimension: number,
    ): void {
        const values = new Float64Array(dimension);
        const firstDerivatives = new Float64Array(dimension);

        for (let component = 0; component < dimension; ++component) {
            values[component] = coefficients[coefficientsOffset + component]!;
            firstDerivatives[component] = 0.0;
        }

        const stepCoefficients = coefficients;
        let stepCoefficientsOffset = coefficientsOffset;
        for (let step = 0; step < degree; ++step) {
            stepCoefficientsOffset -= dimension;
            for (let component = 0; component < dimension; ++component) {
                const value = values[component]!;
                firstDerivatives[component] = firstDerivatives[component]! * parameter + value;
                values[component] = value * parameter + stepCoefficients[stepCoefficientsOffset + component]!;
            }
        }

        for (let component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component]!;
            result[resultOffset + dimension + component] = firstDerivatives[component]!;
        }
    }

    /**
     * Evaluation of value and first and second derivatives using local arrays.
     * Fuses all three loops for better cache utilization.
     */
    private static evaluateUpToSecondDerivatives(
        result: Float64Array,
        resultOffset: number,
        coefficients: Float64Array,
        coefficientsOffset: number,
        degree: number,
        parameter: number,
        dimension: number,
    ): void {
        const values = new Float64Array(dimension);
        const firstDerivatives = new Float64Array(dimension);
        const secondDerivatives = new Float64Array(dimension);

        for (let component = 0; component < dimension; ++component) {
            values[component] = coefficients[coefficientsOffset + component]!;
            firstDerivatives[component] = 0.0;
            secondDerivatives[component] = 0.0;
        }

        const stepCoefficients = coefficients;
        let stepCoefficientsOffset = coefficientsOffset;
        for (let step = 0; step < degree; ++step) {
            stepCoefficientsOffset -= dimension;
            for (let component = 0; component < dimension; ++component) {
                const firstDerivative = firstDerivatives[component]!;
                const value = values[component]!;
                secondDerivatives[component] = secondDerivatives[component]! * parameter + firstDerivative * 2.0;
                firstDerivatives[component] = firstDerivative * parameter + value;
                values[component] = value * parameter + stepCoefficients[stepCoefficientsOffset + component]!;
            }
        }

        for (let component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component]!;
            result[resultOffset + dimension + component] = firstDerivatives[component]!;
            result[resultOffset + 2 * dimension + component] = secondDerivatives[component]!;
        }
    }
}
