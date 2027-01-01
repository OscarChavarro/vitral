package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Basic operations with polynomials of one and two variables, and with the poles, weights and coefficients that define
 * them. It is the `PLib` of OCCT.
 * Note: some functions accept null as array of weights.
 * That means no weights passed.
 */
public class PolynomialAlgorithms
{
    /** Triangle of Pascal: the row n has the binomial coefficients C(n, k), with k from 0 to n */
    private static final int[][] BINOMIAL_COEFFICIENTS = {
        {1},
        {1, 1},
        {1, 2, 1},
        {1, 3, 3, 1},
        {1, 4, 6, 4, 1},
        {1, 5, 10, 10, 5, 1},
        {1, 6, 15, 20, 15, 6, 1},
        {1, 7, 21, 35, 35, 21, 7, 1},
        {1, 8, 28, 56, 70, 56, 28, 8, 1},
        {1, 9, 36, 84, 126, 126, 84, 36, 9, 1},
        {1, 10, 45, 120, 210, 252, 210, 120, 45, 10, 1},
        {1, 11, 55, 165, 330, 462, 462, 330, 165, 55, 11, 1},
        {1, 12, 66, 220, 495, 792, 924, 792, 495, 220, 66, 12, 1},
        {1, 13, 78, 286, 715, 1287, 1716, 1716, 1287, 715, 286, 78, 13, 1},
        {1, 14, 91, 364, 1001, 2002, 3003, 3432, 3003, 2002, 1001, 364, 91, 14, 1},
        {1, 15, 105, 455, 1365, 3003, 5005, 6435, 6435, 5005, 3003, 1365, 455, 105, 15, 1},
        {1, 16, 120, 560, 1820, 4368, 8008, 11440, 12870, 11440, 8008, 4368, 1820, 560, 120, 16, 1},
        {1, 17, 136, 680, 2380, 6188, 12376, 19448, 24310, 24310, 19448, 12376, 6188, 2380, 680, 136, 17, 1},
        {1, 18, 153, 816, 3060, 8568, 18564, 31824, 43758, 48620, 43758, 31824, 18564, 8568, 3060, 816, 153, 18, 1},
        {1, 19, 171, 969, 3876, 11628, 27132, 50388, 75582, 92378, 92378, 75582, 50388, 27132, 11628, 3876, 969,
            171, 19, 1},
        {1, 20, 190, 1140, 4845, 15504, 38760, 77520, 125970, 167960, 184756, 167960, 125970, 77520, 38760, 15504,
            4845, 1140, 190, 20, 1},
        {1, 21, 210, 1330, 5985, 20349, 54264, 116280, 203490, 293930, 352716, 352716, 293930, 203490, 116280,
            54264, 20349, 5985, 1330, 210, 21, 1},
        {1, 22, 231, 1540, 7315, 26334, 74613, 170544, 319770, 497420, 646646, 705432, 646646, 497420, 319770,
            170544, 74613, 26334, 7315, 1540, 231, 22, 1},
        {1, 23, 253, 1771, 8855, 33649, 100947, 245157, 490314, 817190, 1144066, 1352078, 1352078, 1144066, 817190,
            490314, 245157, 100947, 33649, 8855, 1771, 253, 23, 1},
        {1, 24, 276, 2024, 10626, 42504, 134596, 346104, 735471, 1307504, 1961256, 2496144, 2704156, 2496144,
            1961256, 1307504, 735471, 346104, 134596, 42504, 10626, 2024, 276, 24, 1},
        {1, 25, 300, 2300, 12650, 53130, 177100, 480700, 1081575, 2042975, 3268760, 4457400, 5200300, 5200300,
            4457400, 3268760, 2042975, 1081575, 480700, 177100, 53130, 12650, 2300, 300, 25, 1}
    };
    /** Greatest degree of the polynomials, and so of the B-spline curves and surfaces. */
    public static final int MAXIMUM_DEGREE = 25;

    /** Used as argument for a non rational functions */
    public static RangedArrayOfDoubles noWeights()
    {
        return null;
    }

    /** Used as argument for a non rational functions */
    public static RangedArray2DOfDoubles noSurfaceWeights()
    {
        return null;
    }

    /** Copies in poleCoordinates the coordinates of the poles, which are Vector2Dd or Vector3Dd. */
    public static <Point> void copyPolesToCoordinates(RangedArray<Point> poles, RangedArrayOfDoubles poleCoordinates)
    {
        int coordinateIndex = poleCoordinates.getLower();
        int lowerIndex = poles.getLower();
        int upperIndex = poles.getUpper();

        for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            for (double coordinate : getCoordinates(poles.getValue(poleIndex))) {
                poleCoordinates.setValue(coordinateIndex, coordinate);
                coordinateIndex++;
            }
        }
    }

    /** Copies in poleCoordinates the coordinates of the poles multiplied by their weights, and the weights. */
    public static <Point> void copyPolesToCoordinates(RangedArray<Point> poles, RangedArrayOfDoubles weights,
        RangedArrayOfDoubles poleCoordinates)
    {
        int coordinateIndex = poleCoordinates.getLower();
        int lowerIndex = poles.getLower();
        int upperIndex = poles.getUpper();

        for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            double weight = weights.getValue(poleIndex);
            for (double coordinate : getCoordinates(poles.getValue(poleIndex))) {
                poleCoordinates.setValue(coordinateIndex, coordinate * weight);
                coordinateIndex++;
            }
            poleCoordinates.setValue(coordinateIndex, weight);
            coordinateIndex++;
        }
    }

    /** Copies from poleCoordinates the coordinates of the poles, whose type is the one of the elements of the array. */
    public static <Point> void copyCoordinatesToPoles(RangedArrayOfDoubles poleCoordinates, RangedArray<Point> poles)
    {
        int coordinateIndex = poleCoordinates.getLower();
        int lowerIndex = poles.getLower();
        int upperIndex = poles.getUpper();

        for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            Point point = poles.getValue(poleIndex);
            double[] coordinates = getCoordinates(point);
            for (int coordinate = 0; coordinate < coordinates.length; coordinate++) {
                coordinates[coordinate] = poleCoordinates.getValue(coordinateIndex);
                coordinateIndex++;
            }
            poles.setValue(poleIndex, createPoint(point, coordinates));
        }
    }

    /** Copies from poleCoordinates the weights and the coordinates of the poles divided by them. */
    public static <Point> void copyCoordinatesToPoles(RangedArrayOfDoubles poleCoordinates, RangedArray<Point> poles,
        RangedArrayOfDoubles weights)
    {
        int coordinateIndex = poleCoordinates.getLower();
        int lowerIndex = poles.getLower();
        int upperIndex = poles.getUpper();

        for (int poleIndex = lowerIndex; poleIndex <= upperIndex; poleIndex++) {
            Point point = poles.getValue(poleIndex);
            double[] coordinates = getCoordinates(point);
            double weight = poleCoordinates.getValue(coordinateIndex + coordinates.length);
            weights.setValue(poleIndex, weight);
            for (int coordinate = 0; coordinate < coordinates.length; coordinate++) {
                coordinates[coordinate] = poleCoordinates.getValue(coordinateIndex) / weight;
                coordinateIndex++;
            }
            poles.setValue(poleIndex, createPoint(point, coordinates));
            coordinateIndex++;
        }
    }

    private static double[] getCoordinates(Object point)
    {
        if (point instanceof Vector3Dd) {
            Vector3Dd point3D = (Vector3Dd)point;
            return new double[] {point3D.x(), point3D.y(), point3D.z()};
        }
        if (point instanceof Vector2Dd) {
            Vector2Dd point2D = (Vector2Dd)point;
            return new double[] {point2D.x(), point2D.y()};
        }
        throw new IllegalArgumentException("PolynomialAlgorithms: unsupported type of point");
    }

    /** A point of the same type as the sample. */
    @SuppressWarnings("unchecked")
    private static <Point> Point createPoint(Point sample, double[] coordinates)
    {
        if (sample instanceof Vector3Dd) {
            return (Point)new Vector3Dd(coordinates[0], coordinates[1], coordinates[2]);
        }
        return (Point)new Vector2Dd(coordinates[0], coordinates[1]);
    }

    /** Returns the number of combinations of chosen elements from total ones. total should be <= MAXIMUM_DEGREE. */
    public static double getBinomialCoefficient(int total, int chosen)
    {
        int[] row = BINOMIAL_COEFFICIENTS[total];
        return chosen > total ? 0.0 : (double)row[chosen];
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
    public static void evaluatePolynomial(double parameter, int derivativeRequest, int degree, int dimension,
        double[] polynomialCoefficients, int polynomialCoefficientsOffset, double[] results, int resultsOffset)
    {
        double[] coefficients = polynomialCoefficients;
        int coefficientsOffset = polynomialCoefficientsOffset + degree * dimension;
        double[] resultArray = results;
        int resultArrayOffset = resultsOffset;

        switch (derivativeRequest) {
            case 1:
                {
                    evaluateUpToFirstDerivatives(resultArray, resultArrayOffset, coefficients, coefficientsOffset,
                        degree, parameter, dimension);
                    break;
                }
            case 2:
                {
                    evaluateUpToSecondDerivatives(resultArray, resultArrayOffset, coefficients, coefficientsOffset,
                        degree, parameter, dimension);
                    break;
                }
            default:
                {
                    // General case for derivativeRequest > 2
                    int resultSize = (1 + derivativeRequest) * dimension;
                    for (int resultIndex = 0; resultIndex < resultSize; ++resultIndex) {
                        resultArray[resultArrayOffset + resultIndex] = 0.0;
                    }

                    for (int step = 0; step <= degree; ++step) {
                        double[] derivativeValues = resultArray;
                        int derivativeValuesOffset = resultArrayOffset + resultSize - dimension;
                        // Calculating derivatives of the polynomial
                        for (int derivativeOrder = derivativeRequest; derivativeOrder > 0; --derivativeOrder) {
                            double[] lowerValues = derivativeValues;
                            int lowerValuesOffset = derivativeValuesOffset - dimension;
                            for (int component = 0; component < dimension; ++component) {
                                derivativeValues[derivativeValuesOffset + component] =
                                    derivativeValues[derivativeValuesOffset + component] * parameter + lowerValues[
                                    lowerValuesOffset + component] * derivativeOrder;
                            }
                            derivativeValues = lowerValues;
                            derivativeValuesOffset = lowerValuesOffset;
                        }
                        // Calculating the value of the polynomial
                        for (int component = 0; component < dimension; ++component) {
                            derivativeValues[derivativeValuesOffset + component] =
                                derivativeValues[derivativeValuesOffset + component] * parameter + coefficients[
                                coefficientsOffset + component];
                        }
                        coefficientsOffset -= dimension;
                    }
                }
        }
    }

    /** Same as above with DerivativeOrder = 0; */
    public static void evaluatePolynomialWithoutDerivatives(double parameter, int degree, int dimension,
        int degreeDimension, double[] polynomialCoefficients, int polynomialCoefficientsOffset, double[] results,
        int resultsOffset)
    {
        double[] coefficients = polynomialCoefficients;
        int coefficientsOffset = polynomialCoefficientsOffset + degreeDimension;
        double[] resultArray = results;
        int resultArrayOffset = resultsOffset;

        evaluateValues(resultArray, resultArrayOffset, coefficients, coefficientsOffset, degree, parameter, dimension);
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
    public static void evaluateTwoVariablePolynomial(double uParameter, double vParameter, int uDerivativeRequest,
        int vDerivativeRequest, int uDegree, int vDegree, int dimension, double[] polynomialCoefficients,
        int polynomialCoefficientsOffset, double[] results, int resultsOffset)
    {
        int uDimension = (vDegree + 1) * dimension;
        int index = uDimension * uDerivativeRequest;
        RangedArrayOfDoubles curve = new RangedArrayOfDoubles(1, uDimension * (uDerivativeRequest + 1));
        RangedArrayOfDoubles point = new RangedArrayOfDoubles(1, dimension * (vDerivativeRequest + 1));
        double[] curveArray = curve.getData();
        int curveArrayOffset = curve.getPosition(1);
        double[] pointArray = point.getData();
        int pointArrayOffset = point.getPosition(1);
        double[] resultArray = results;
        int resultArrayOffset = resultsOffset;

        evaluatePolynomial(uParameter, uDerivativeRequest, uDegree, uDimension, polynomialCoefficients,
            polynomialCoefficientsOffset, curveArray, curveArrayOffset);

        evaluatePolynomial(vParameter, vDerivativeRequest, vDegree, dimension, curveArray, curveArrayOffset + index,
            pointArray, pointArrayOffset);

        index = dimension * vDerivativeRequest;

        for (int component = 0; component < dimension; component++) {
            resultArray[resultArrayOffset + component] = pointArray[pointArrayOffset + index + component];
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
    public static int evaluateLagrange(double parameter, int derivativeRequest, int degree, int dimension,
        double[] values, int valuesOffset, double[] parameters, int parametersOffset, double[] results,
        int resultsOffset)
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
        double[] parameterArray = null;
        int parameterArrayOffset = 0;
        double difference;
        double[] pointsArray = null;
        int pointsArrayOffset = 0;
        double[] resultArray = null;
        int resultArrayOffset = 0;

        pointsArray = values;
        pointsArrayOffset = valuesOffset;
        parameterArray = parameters;
        parameterArrayOffset = parametersOffset;
        resultArray = results;
        resultArrayOffset = resultsOffset;
        if (localRequest >= degree) {
            localRequest = degree;
        }
        int numberOfDifferences = (degree + 1) * dimension;
        double[] dividedDifferencesArray = new double[numberOfDifferences];
        //
        //  Build the divided differences array
        //
        for (int coordinateIndex = 0; coordinateIndex < (degree + 1) * dimension; coordinateIndex++) {
            dividedDifferencesArray[coordinateIndex] =
                pointsArray[pointsArrayOffset + coordinateIndex];
        }

        for (int level = degree; level >= 0; level--) {
            for (int pointIndex = degree; pointIndex > degree - level; pointIndex--) {
                rowStart = pointIndex * dimension;
                previousRowStart = rowStart - dimension;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    dividedDifferencesArray[rowStart +
                        coordinate] -= dividedDifferencesArray[previousRowStart +
                        coordinate];
                }
                difference = parameterArray[parameterArrayOffset + pointIndex] - parameterArray[parameterArrayOffset +
                    pointIndex - degree - 1 + level];
                if (Math.abs(difference) < Double.MIN_NORMAL) {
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
            resultArray[resultArrayOffset + coordinate] =
                dividedDifferencesArray[rowStart + coordinate];
        }

        for (int coordinateIndex = dimension; coordinateIndex < (localRequest + 1) * dimension; coordinateIndex++) {
            resultArray[resultArrayOffset + coordinateIndex] = 0.0e0;
        }

        for (int pointIndex = degree; pointIndex >= 1; pointIndex--) {
            difference = parameter - parameterArray[parameterArrayOffset + pointIndex - 1];

            for (int derivativeOrder = localRequest; derivativeOrder > 0; derivativeOrder--) {
                rowStart = derivativeOrder * dimension;
                previousRowStart = rowStart - dimension;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    resultArray[resultArrayOffset + rowStart + coordinate] *= difference;
                    resultArray[resultArrayOffset + rowStart + coordinate] += resultArray[resultArrayOffset +
                        previousRowStart + coordinate] * (double)derivativeOrder;
                }
            }
            rowStart = (pointIndex - 1) * dimension;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                resultArray[resultArrayOffset + coordinate] *= difference;
                resultArray[resultArrayOffset + coordinate] += dividedDifferencesArray[rowStart + coordinate];
            }
        }
        return returnCode;
    }

    /**
     * Evaluation of only value using a local array.
     * Writes to output only at the end.
     */
    private static void evaluateValues(double[] result, int resultOffset, double[] coefficients, int coefficientsOffset,
        int degree, double parameter, int dimension)
    {
        double[] values = new double[dimension];
        PolynomialEvaluation.evaluatePolynomialValue(Math.max(degree, 0), dimension, parameter, coefficients,
            step -> coefficientsOffset - step * dimension, values, 0);

        for (int component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component];
        }
    }

    /**
     * Evaluation of value and first derivative using local arrays.
     * Fuses derivative and value loops to read each value only once per iteration.
     */
    private static void evaluateUpToFirstDerivatives(double[] result, int resultOffset, double[] coefficients,
        int coefficientsOffset, int degree, double parameter, int dimension)
    {
        double[] values = new double[dimension];
        double[] firstDerivatives = new double[dimension];

        for (int component = 0; component < dimension; ++component) {
            values[component] = coefficients[coefficientsOffset + component];
            firstDerivatives[component] = 0.0;
        }

        double[] stepCoefficients = coefficients;
        int stepCoefficientsOffset = coefficientsOffset;
        for (int step = 0; step < degree; ++step) {
            stepCoefficientsOffset -= dimension;
            for (int component = 0; component < dimension; ++component) {
                double value = values[component];
                firstDerivatives[component] = firstDerivatives[component] * parameter + value;
                values[component] = value * parameter + stepCoefficients[stepCoefficientsOffset + component];
            }
        }

        for (int component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component];
            result[resultOffset + dimension + component] = firstDerivatives[component];
        }
    }

    /**
     * Evaluation of value and first and second derivatives using local arrays.
     * Fuses all three loops for better cache utilization.
     */
    private static void evaluateUpToSecondDerivatives(double[] result, int resultOffset, double[] coefficients,
        int coefficientsOffset, int degree, double parameter, int dimension)
    {
        double[] values = new double[dimension];
        double[] firstDerivatives = new double[dimension];
        double[] secondDerivatives = new double[dimension];

        for (int component = 0; component < dimension; ++component) {
            values[component] = coefficients[coefficientsOffset + component];
            firstDerivatives[component] = 0.0;
            secondDerivatives[component] = 0.0;
        }

        double[] stepCoefficients = coefficients;
        int stepCoefficientsOffset = coefficientsOffset;
        for (int step = 0; step < degree; ++step) {
            stepCoefficientsOffset -= dimension;
            for (int component = 0; component < dimension; ++component) {
                double firstDerivative = firstDerivatives[component];
                double value = values[component];
                secondDerivatives[component] = secondDerivatives[component] * parameter + firstDerivative * 2.0;
                firstDerivatives[component] = firstDerivative * parameter + value;
                values[component] = value * parameter + stepCoefficients[stepCoefficientsOffset + component];
            }
        }

        for (int component = 0; component < dimension; ++component) {
            result[resultOffset + component] = values[component];
            result[resultOffset + dimension + component] = firstDerivatives[component];
            result[resultOffset + 2 * dimension + component] = secondDerivatives[component];
        }
    }
}
