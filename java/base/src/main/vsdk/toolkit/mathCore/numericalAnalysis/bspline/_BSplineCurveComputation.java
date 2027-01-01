package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.RationalDerivatives;

/** Evaluation of B-spline curves whose points have 1, 2 or 3 dimensions: the traits tell which ones. */
public class _BSplineCurveComputation
{
    /**
     * Common binary exponent for the active cyclic weight range; see the scalar overload.
     * The range must be nonempty and contain finite weights.
     */
    public static int weightScaleExponent(RangedArrayOfDoubles weights, int first, int count)
    {
        double minimumWeight = Double.POSITIVE_INFINITY;
        double maximumWeight = 0.0;
        int index = first;
        for (int step = 0; step < count; ++step) {
            double weight = Math.abs(weights.at(index));
            if (++index == weights.size()) {
                index = 0;
            }
            if (weight > 0.0) {
                if (weight < minimumWeight) {
                    minimumWeight = weight;
                }
                if (weight > maximumWeight) {
                    maximumWeight = weight;
                }
            }
        }
        return BSplineBasisRecurrence.weightScaleExponent(minimumWeight, maximumWeight);
    }

    /** Reverses the order of the elements between two indices, both included. */
    private static <Point, PointArray> void reverseRange(_BSplineCurveTraits<Point, PointArray> traits,
        PointArray array, int first, int last)
    {
        for (; first < last; first++, last--) {
            Point element = traits.getValue(array, first);
            traits.setValue(array, first, traits.getValue(array, last));
            traits.setValue(array, last, element);
        }
    }

    /**
     * Reverses the order of elements in the array.
     * @param array array to be reversed
     * @param last length parameter for reversal
     */
    public static <Point, PointArray> void reverse(_BSplineCurveTraits<Point, PointArray> traits, PointArray array,
        int last)
    {
        int lowerIndex = traits.getLower(array);
        int upperIndex = traits.getUpper(array);
        int reversedLast = lowerIndex + (last - lowerIndex) % (upperIndex - lowerIndex + 1);

        reverseRange(traits, array, lowerIndex, reversedLast);
        if (reversedLast < upperIndex) {
            reverseRange(traits, array, reversedLast + 1, upperIndex);
        }
    }

    /**
     * Builds the local array for B-spline evaluation
     * @param degree degree of the B-spline
     * @param index starting index in poles array
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param localPoles local poles array for evaluation
     * @param normalize scale internal rational coefficients by a common binary factor
     */
    public static <Point, PointArray> void buildEvaluationPoles(_BSplineCurveTraits<Point, PointArray> traits,
        int degree, int index, PointArray poles, RangedArrayOfDoubles weights, double[] localPoles,
        int localPolesOffset, boolean normalize)
    {
        int dimension = traits.getDimension();
        int numberOfPoles = traits.getSize(poles);
        int localPoleOffset = localPolesOffset;
        int poleIndex = index;
        if (weights == null) {
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (isOutOfRange(poleIndex, numberOfPoles)) {
                    poleIndex = 0;
                }
                Point point = traits.at(poles, poleIndex++);
                traits.convertPointToCoordinates(localPoles, localPoleOffset, point);
                localPoleOffset += dimension;
            }
        } else {
            int firstPole = isOutOfRange(poleIndex, numberOfPoles) ? 0 : poleIndex;
            int scaleExponent = normalize ? weightScaleExponent(weights, firstPole, degree + 1) : 0;
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (isOutOfRange(poleIndex, numberOfPoles)) {
                    poleIndex = 0;
                }
                Point point = traits.at(poles, poleIndex);
                double weight = Math.scalb(weights.at(poleIndex++), -scaleExponent);
                localPoles[localPoleOffset + dimension] = weight;
                traits.convertPointToCoordinatesScaled(localPoles, localPoleOffset, point, weight);
                localPoleOffset += dimension + 1;
            }
        }
    }

    private static boolean isOutOfRange(int index, int size)
    {
        return index < 0 || index >= size;
    }

    /**
     * Prepares data for B-spline evaluation by storing poles and knots in local arrays
     * @param parameter parameter value; at the end, the one inside of the period
     * @param index knot span index; at the end, the one of the first pole
     * @param dimension number of coordinates of each local pole, with its weight
     * @param rational whether the curve is rational
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @param evaluationData data container for evaluation
     * @param origin optional Cartesian origin for rational differentiation
     */
    public static <Point, PointArray> void prepareEvaluation(_BSplineCurveTraits<Point, PointArray> traits,
        double[] parameter, int[] index, int[] dimension, boolean[] rational, int degree, boolean periodic,
        PointArray poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        _BSplineCurveDataContainer evaluationData, double[] origin)
    {
        int pointDimension = traits.getDimension();
        double[] localPoles = evaluationData.getPoles();

        // Set the Index
        BSplineKnotAlgorithms.locateParameter(degree, knots, multiplicities, parameter[0], periodic, index, parameter);

        // make the knots
        BSplineKnotAlgorithms.buildKnots(degree, index[0], periodic, knots, multiplicities, evaluationData.getKnots(),
            0);
        if (multiplicities == null) {
            index[0] -= knots.getLower() + degree;
        } else {
            index[0] = BSplineKnotAlgorithms.getPoleIndex(degree, index[0], periodic, multiplicities);
        }

        // check truly rational
        rational[0] = (weights != null);
        if (rational[0]) {
            int firstWeight = weights.getLower() + index[0];
            rational[0] = BSplineCurveAlgorithms.isRational(weights, firstWeight, firstWeight + degree);
        }

        // make the poles
        if (rational[0]) {
            dimension[0] = pointDimension + 1;
            if (origin == null) {
                buildEvaluationPoles(traits, degree, index[0], poles, weights, localPoles, 0, true);
            } else {
                // Differentiate Cartesian differences before applying rational weights.
                // Constant coordinates then have exactly zero derivatives.
                buildEvaluationPoles(traits, degree, index[0], poles, BSplineCurveAlgorithms.noWeights(), localPoles, 0,
                    false);
                BSplineBasisRecurrence.translateControlPolygon(degree + 1, pointDimension, localPoles, 0, origin, 0);
                int numberOfPoles = traits.getSize(poles);
                int firstPole = isOutOfRange(index[0], numberOfPoles) ? 0 : index[0];
                int scaleExponent = weightScaleExponent(weights, firstPole, degree + 1);
                // Expand in reverse order to preserve the unread Cartesian coordinates.
                for (int poleIndex = degree; poleIndex >= 0; --poleIndex) {
                    double weight = Math.scalb(weights.at((firstPole + poleIndex) % numberOfPoles), -scaleExponent);
                    for (int coordinate = pointDimension - 1; coordinate >= 0; --coordinate) {
                        localPoles[poleIndex * (pointDimension + 1) + coordinate] =
                            localPoles[poleIndex * pointDimension + coordinate] * weight;
                    }
                    localPoles[poleIndex * (pointDimension + 1) + pointDimension] = weight;
                }
            }
        } else {
            dimension[0] = pointDimension;
            buildEvaluationPoles(traits, degree, index[0], poles, BSplineCurveAlgorithms.noWeights(), localPoles, 0,
                false);
        }
    }

    /**
     * Evaluates the point on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return resulting point
     */
    public static <Point, PointArray> Point computePoint(_BSplineCurveTraits<Point, PointArray> traits,
        double parameter, int knotIndex, int degree, boolean periodic, PointArray poles, RangedArrayOfDoubles weights,
        RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        int[] dimension = new int[1];
        int[] poleIndex = {knotIndex};
        double[] newParameter = {parameter};
        boolean[] rational = new boolean[1];
        _BSplineCurveDataContainer evaluationData = new _BSplineCurveDataContainer(traits.getDimension());
        prepareEvaluation(traits, newParameter, poleIndex, dimension, rational, degree, periodic, poles, weights, knots,
            multiplicities, evaluationData, null);
        BSplineCurveAlgorithms.evaluate(newParameter[0], degree, evaluationData.getKnots(), 0, dimension[0],
            evaluationData.getPoles(), 0);

        if (rational[0]) {
            double weight = evaluationData.getPoles()[traits.getDimension()];
            return traits.convertCoordinatesToPointScaled(evaluationData.getPoles(), 0, weight);
        }
        return traits.convertCoordinatesToPoint(evaluationData.getPoles(), 0);
    }

    /**
     * Evaluates the point and the first derivatives on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param derivativeRequest number of derivatives, from 1 to 3
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return the point and its derivatives
     */
    private static <Point, PointArray> Point[] computeUpToDerivative(_BSplineCurveTraits<Point, PointArray> traits,
        double parameter, int derivativeRequest, int knotIndex, int degree, boolean periodic, PointArray poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        int pointDimension = traits.getDimension();
        int[] dimension = new int[1];
        int[] poleIndex = {knotIndex};
        double[] newParameter = {parameter};
        boolean[] rational = new boolean[1];
        _BSplineCurveDataContainer evaluationData = new _BSplineCurveDataContainer(pointDimension);
        double[] origin = new double[pointDimension];
        prepareEvaluation(traits, newParameter, poleIndex, dimension, rational, degree, periodic, poles, weights, knots,
            multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(newParameter[0], degree, derivativeRequest,
            evaluationData.getKnots(), 0, dimension[0], evaluationData.getPoles(), 0);
        double[] result = evaluationData.getPoles();
        if (rational[0]) {
            RationalDerivatives.computeRationalDerivative(degree, derivativeRequest, pointDimension,
                evaluationData.getPoles(), 0, evaluationData.getDerivatives(), 0);
            result = evaluationData.getDerivatives();
            for (int coordinate = 0; coordinate < pointDimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        Point[] values = traits.createPoints(derivativeRequest + 1);
        values[0] = traits.convertCoordinatesToPoint(result, 0);
        values[1] = traits.convertCoordinatesToVector(result, pointDimension);
        for (int derivativeOrder = 2; derivativeOrder <= derivativeRequest; derivativeOrder++) {
            if (!rational[0] && (degree < derivativeOrder)) {
                values[derivativeOrder] = traits.getNullVector();
            } else {
                values[derivativeOrder] = traits.convertCoordinatesToVector(result, derivativeOrder * pointDimension);
            }
        }
        return values;
    }

    /** @return {point, firstDerivative} */
    public static <Point, PointArray> Point[] computeUpToFirstDerivative(
        _BSplineCurveTraits<Point, PointArray> traits, double parameter, int knotIndex, int degree, boolean periodic,
        PointArray poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        return computeUpToDerivative(traits, parameter, 1, knotIndex, degree, periodic, poles, weights, knots,
            multiplicities);
    }

    /** @return {point, firstDerivative, secondDerivative} */
    public static <Point, PointArray> Point[] computeUpToSecondDerivative(
        _BSplineCurveTraits<Point, PointArray> traits, double parameter, int knotIndex, int degree, boolean periodic,
        PointArray poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        return computeUpToDerivative(traits, parameter, 2, knotIndex, degree, periodic, poles, weights, knots,
            multiplicities);
    }

    /** @return {point, firstDerivative, secondDerivative, thirdDerivative} */
    public static <Point, PointArray> Point[] computeUpToThirdDerivative(
        _BSplineCurveTraits<Point, PointArray> traits, double parameter, int knotIndex, int degree, boolean periodic,
        PointArray poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        return computeUpToDerivative(traits, parameter, 3, knotIndex, degree, periodic, poles, weights, knots,
            multiplicities);
    }

    /**
     * Evaluates the Nth derivative on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param derivativeOrder order of derivative
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return Nth derivative vector
     */
    public static <Point, PointArray> Point computeDerivative(_BSplineCurveTraits<Point, PointArray> traits,
        double parameter, int derivativeOrder, int knotIndex, int degree, boolean periodic, PointArray poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        int pointDimension = traits.getDimension();
        int[] dimension = new int[1];
        int[] poleIndex = {knotIndex};
        double[] newParameter = {parameter};
        boolean[] rational = new boolean[1];
        _BSplineCurveDataContainer evaluationData = new _BSplineCurveDataContainer(pointDimension);
        double[] origin = new double[pointDimension];
        prepareEvaluation(traits, newParameter, poleIndex, dimension, rational, degree, periodic, poles, weights, knots,
            multiplicities, evaluationData, derivativeOrder > 0 ? origin : null);
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(newParameter[0], degree, derivativeOrder,
            evaluationData.getKnots(), 0, dimension[0], evaluationData.getPoles(), 0);

        if (rational[0]) {
            double[] derivativeCoordinates = new double[pointDimension];
            RationalDerivatives.computeRationalDerivative(degree, derivativeOrder, pointDimension,
                evaluationData.getPoles(), 0, derivativeCoordinates, 0, false);
            return traits.convertCoordinatesToVector(derivativeCoordinates, 0);
        }
        if (derivativeOrder > degree) {
            return traits.getNullVector();
        }
        return traits.convertCoordinatesToVector(evaluationData.getPoles(), derivativeOrder * pointDimension);
    }
}
