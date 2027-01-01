package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;

/**
 * Evaluation of the B-spline curves: points, derivatives and basis functions, over arrays of poles, weights and knots.
 *
 * It is the part of the `BSplCLib` of OCCT that evaluates. The others are BSplineKnotAlgorithms (knots and
 * multiplicities),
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
 * poles are described by a local array of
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
 * . its control points : RangedArray<Vector3Dd> (or 2d) poles
 * . its weights        : RangedArrayOfDoubles           weights
 * . its knots          : RangedArrayOfDoubles           knots
 * . its multiplicities : RangedArrayOfInts              multiplicities
 * . its degree         : int                            degree
 * . its periodicity    : boolean                        periodic
 *
 * Warnings :
 * The bounds of Poles and Weights should be the same.
 * The bounds of Knots and multiplicities should be the same.
 *
 * Note: some functions accept null as array of weights or multiplicities.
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
public class BSplineCurveAlgorithms
{
    /** class : BSplineCurveLocalBasis */
    private static class BSplineCurveLocalBasis
    {
        private final RangedArray2DOfDoubles table;

        public BSplineCurveLocalBasis(int derivativeRequest, int order)
        {
            table = new RangedArray2DOfDoubles(1, derivativeRequest + 1, 1, order);
        }

        public RangedArray2DOfDoubles getTable()
        {
            return table;
        }

        public double getValue(int row, int column)
        {
            return table.getValue(row, column);
        }
    }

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
    public static <Point> void reverse(RangedArray<Point> poles, int last)
    {
        _BSplineCurveComputation.reverse(_BSplineCurveTraits.of(poles), poles, last);
    }

    /** Reverses the array of poles. */
    public static void reverse(RangedArrayOfDoubles weights, int last)
    {
        _BSplineCurveComputation.reverse(_BSplineCurveTraits.ONE_DIMENSION, weights, last);
    }

    /**
     * Returns False if all the weights of the array <weights>
     * between I1 an I2 are identic. epsilon is used for
     * comparing weights. If epsilon is 0. the epsilon of the
     * first weight is used.
     */
    public static boolean isRational(RangedArrayOfDoubles weights, int firstIndex, int lastIndex, double epsilon)
    {
        int lower = weights.getLower();
        int length = weights.getLength();
        int endOffset = lastIndex - lower;
        double[] weightArray = weights.getData();
        int weightArrayOffset = weights.getPosition(lower);
        weightArrayOffset -= lower;

        for (int offset = firstIndex - lower; offset < endOffset; offset++) {
            if (weightArray[weightArrayOffset + lower + (offset % length)] != weightArray[weightArrayOffset + lower + (
                (offset + 1) % length)]) {
                return true;
            }
        }
        return false;
    }

    public static boolean isRational(RangedArrayOfDoubles weights, int firstIndex, int lastIndex)
    {
        return isRational(weights, firstIndex, lastIndex, 0.0);
    }

    /** returns the degree maxima for a BSplineCurve. */
    public static int getMaximumDegree()
    {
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
    public static void evaluate(double parameter, int degree, double[] knots, int knotsOffset, int dimension,
        double[] poles, int polesOffset)
    {
        if (degree > 3) {
            evaluateDerivativesWithBohmAlgorithm(parameter, degree, 0, knots, knotsOffset, dimension, poles,
                polesOffset);
            return;
        }
        evaluateDeBoor(parameter, degree, knots, knotsOffset, dimension, poles, polesOffset);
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
    public static void computePolesOfDerivative(int degree, double[] knots, int knotsOffset, int dimension, int length,
        int order, double[] poles, int polesOffset)
    {
        int coordinate;
        int span = degree;
        double[] knotArray = knots;
        int knotArrayOffset = knotsOffset;

        for (int step = 1; step <= order; step++) {
            double[] pole = poles;
            int poleOffset = polesOffset;
            double minimumSpan = span / Double.MAX_VALUE;

            for (int poleIndex = step; poleIndex < length; poleIndex++) {
                double knotSpan = knotArray[knotArrayOffset + poleIndex + span] - knotArray[knotArrayOffset +
                    poleIndex];
                if (Math.abs(knotSpan) > minimumSpan) {
                    double coefficient = -span / knotSpan;
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        pole[poleOffset + coordinate] -= pole[poleOffset + coordinate + dimension];
                        pole[poleOffset + coordinate] *= coefficient;
                    }
                } else {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        pole[poleOffset + coordinate] = span * ((pole[poleOffset + coordinate + dimension] - pole[
                            poleOffset + coordinate]) / knotSpan);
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
    public static void evaluateDerivativesWithBohmAlgorithm(double parameter, int degree, int derivativeRequest,
        double[] knots, int knotsOffset, int dimension, double[] poles, int polesOffset)
    {
        if (degree == 0) {
            return;
        }
        double[] knotArray = knots;
        int knotArrayOffset = knotsOffset;
        if (knotArray[knotArrayOffset + degree] <= knotArray[knotArrayOffset + degree - 1]) {
            throw new InvalidBSplineException(
                "BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm: invalid local knot span");
        }
        // Derivative evaluations share the basis across the control polygons.
        boolean isInSpan = parameter >= knotArray[knotArrayOffset + degree - 1] &&
            parameter <= knotArray[knotArrayOffset + degree];
        boolean isFirstClamped = isInSpan && parameter == knotArray[knotArrayOffset];
        boolean isLastClamped = isInSpan && parameter == knotArray[knotArrayOffset + 2 * degree - 1];
        boolean usesBasis = (derivativeRequest > 0 || degree > 3) && isInSpan;
        if (derivativeRequest == 0 && (isFirstClamped || isLastClamped)) {
            if (isLastClamped) {
                System.arraycopy(poles, polesOffset + degree * dimension, poles, polesOffset, dimension);
            }
            return;
        }
        if (derivativeRequest == 0 && !usesBasis) {
            evaluateDeBoor(parameter, degree, knots, knotsOffset, dimension, poles, polesOffset);
            return;
        }
        if (derivativeRequest < 0) {
            return;
        }
        int derivativeOrder = Math.min(derivativeRequest, degree);
        // At a clamped endpoint, only adjacent poles contribute to the requested derivatives.
        int firstPole = isLastClamped ? degree - derivativeOrder : 0;
        int numberOfWorkingPoles = (isFirstClamped || isLastClamped ? derivativeOrder : degree) + 1;
        int poleSize = dimension;
        int numberOfCoordinates = (degree + 1) * poleSize;
        int numberOfKnots = (2 * (degree + 1));
        double[] knotData = new double[numberOfKnots];
        knotData[0] = knotArray[knotArrayOffset];
        System.arraycopy(knotArray, knotArrayOffset, knotData, 1, 2 * degree);
        knotData[2 * degree + 1] = knotArray[knotArrayOffset + 2 * degree - 1];
        int firstBasisRow = degree + 1 - derivativeOrder;
        int sizeOfBasis = usesBasis && !isFirstClamped && !isLastClamped ? (derivativeOrder + 1) * (degree + 1) : 0;
        boolean hasBasis = false;
        RangedArray2DOfDoubles basis = null;
        if (sizeOfBasis != 0) {
            basis = new RangedArray2DOfDoubles(firstBasisRow, degree + 1, 1, degree + 1);
            // Derivative control polygons share the basis for every lower degree.
            RangedArrayOfDoubles flatKnots = new RangedArrayOfDoubles(knotData, 0, 1, 2 * (degree + 1));
            int[] firstBasis = {0};
            hasBasis = BSplineBasisRecurrence.evaluateBSplineBasis(true, 0, degree + 1, flatKnots, parameter,
                firstBasis, basis, false) == 0;
        }
        double[] origin = new double[poleSize];
        double[] result = new double[poleSize];
        double[] workPoles = null;
        // Differentiation already leaves the constant control polygon at the highest order.
        for (int derivative = 0; derivative < degree && derivative <= derivativeOrder; ++derivative) {
            int currentDegree = degree - derivative;
            boolean hasValue = false;
            if (hasBasis) {
                int numberOfPoles = currentDegree + 1;
                // Reserve room for every weighted pole and the restored origin.
                double limit = Double.MAX_VALUE / (double)(numberOfPoles + 1);
                hasValue = true;
                for (int coordinateIndex = 0; hasValue && coordinateIndex < numberOfPoles *
                    poleSize; ++coordinateIndex) {
                    hasValue = Math.abs(poles[polesOffset + coordinateIndex]) <= limit;
                }
                if (hasValue) {
                    BSplineBasisRecurrence.controlPolygonOrigin(numberOfPoles, poleSize, poles, polesOffset, origin,
                        0);
                    evaluateControlPolygon(currentDegree, poleSize, poles, polesOffset, basis.getData(),
                        basis.getPosition(currentDegree + 1, 1), origin, 0, result, 0);
                }
            } else if (isFirstClamped || isLastClamped) {
                int poleIndex = isFirstClamped ? 0 : currentDegree;
                System.arraycopy(poles, polesOffset + poleIndex * poleSize, result, 0, poleSize);
                hasValue = true;
            }
            double[] resultData = result;
            int resultDataOffset = 0;
            if (!hasValue && derivativeOrder == 0) {
                evaluateDeBoor(parameter, degree, knots, knotsOffset, dimension, poles, polesOffset);
                return;
            }
            if (!hasValue) {
                if (workPoles == null) {
                    workPoles = new double[numberOfCoordinates];
                }
                System.arraycopy(poles, polesOffset, workPoles, 0, (currentDegree + 1) * poleSize);
                evaluateDeBoor(parameter, currentDegree, knotData, derivative + 1, dimension,
                    workPoles, 0);
                resultData = workPoles;
                resultDataOffset = 0;
            }
            if (derivativeOrder == 0) {
                System.arraycopy(resultData, resultDataOffset, poles, polesOffset, poleSize);
                return;
            }
            if (derivative < derivativeOrder) {
                computePolesOfDerivative(currentDegree, knotData, derivative + firstPole, dimension,
                    numberOfWorkingPoles - derivative, 1, poles, polesOffset + firstPole * poleSize);
            }
            // Differentiation frees the last pole for the current result.
            System.arraycopy(resultData, resultDataOffset, poles, polesOffset + currentDegree * poleSize, poleSize);
        }
        // Results were stored from the last pole to the first pole.
        int numberOfPairs = Math.min(derivativeOrder + 1, (degree + 1) / 2);
        for (int poleIndex = 0; poleIndex < numberOfPairs; ++poleIndex) {
            int firstPosition = polesOffset + poleIndex * poleSize;
            int lastPosition = polesOffset + (degree - poleIndex) * poleSize;
            for (int coordinate = 0; coordinate < poleSize; ++coordinate) {
                double firstCoordinate = poles[firstPosition + coordinate];
                poles[firstPosition + coordinate] = poles[lastPosition + coordinate];
                poles[lastPosition + coordinate] = firstCoordinate;
            }
        }
    }

    /** Used as argument for a non rational curve. */
    public static RangedArrayOfDoubles noWeights()
    {
        return null;
    }

    /** methods for 1 dimensional BSplines */
    public static void buildEvaluationPoles(int degree, int index, RangedArrayOfDoubles poles,
        RangedArrayOfDoubles weights, double[] localPoles, int localPolesOffset)
    {
        _BSplineCurveComputation.buildEvaluationPoles(_BSplineCurveTraits.ONE_DIMENSION, degree, index, poles,
            weights, localPoles, localPolesOffset, false);
    }

    public static double computePoint(double parameter, int index, int degree, boolean periodic,
        RangedArrayOfDoubles poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computePoint(_BSplineCurveTraits.ONE_DIMENSION, parameter, index, degree,
            periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point computePoint(double parameter, int index, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computePoint(_BSplineCurveTraits.of(poles), parameter, index, degree,
            periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point computePoint(double parameter, RangedArray<Point> poles, RangedArrayOfDoubles weights)
    {
        int degree = poles.getLength() - 1;
        _BSplineCurveKnotArrays bezierKnots = new _BSplineCurveKnotArrays(degree);
        return computePoint(parameter, 1, degree, false, poles, weights, bezierKnots.getKnot(),
            bezierKnots.getMultiplicity());
    }

    public static double[] computeUpToFirstDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArrayOfDoubles poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return getValues(_BSplineCurveComputation.computeUpToFirstDerivative(_BSplineCurveTraits.ONE_DIMENSION,
            parameter, index, degree, periodic, poles, weights, knots, multiplicities));
    }

    public static <Point> Point[] computeUpToFirstDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computeUpToFirstDerivative(_BSplineCurveTraits.of(poles), parameter, index,
            degree, periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point[] computeUpToFirstDerivative(double parameter, RangedArray<Point> poles,
        RangedArrayOfDoubles weights)
    {
        int degree = poles.getLength() - 1;
        _BSplineCurveKnotArrays bezierKnots = new _BSplineCurveKnotArrays(degree);
        return computeUpToFirstDerivative(parameter, 1, degree, false, poles, weights,
            bezierKnots.getKnot(), bezierKnots.getMultiplicity());
    }

    public static double[] computeUpToSecondDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArrayOfDoubles poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return getValues(_BSplineCurveComputation.computeUpToSecondDerivative(_BSplineCurveTraits.ONE_DIMENSION,
            parameter, index, degree, periodic, poles, weights, knots, multiplicities));
    }

    public static <Point> Point[] computeUpToSecondDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computeUpToSecondDerivative(_BSplineCurveTraits.of(poles), parameter, index,
            degree, periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point[] computeUpToSecondDerivative(double parameter, RangedArray<Point> poles,
        RangedArrayOfDoubles weights)
    {
        int degree = poles.getLength() - 1;
        _BSplineCurveKnotArrays bezierKnots = new _BSplineCurveKnotArrays(degree);
        return computeUpToSecondDerivative(parameter, 1, degree, false, poles, weights,
            bezierKnots.getKnot(), bezierKnots.getMultiplicity());
    }

    public static double[] computeUpToThirdDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArrayOfDoubles poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return getValues(_BSplineCurveComputation.computeUpToThirdDerivative(_BSplineCurveTraits.ONE_DIMENSION,
            parameter, index, degree, periodic, poles, weights, knots, multiplicities));
    }

    public static <Point> Point[] computeUpToThirdDerivative(double parameter, int index, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computeUpToThirdDerivative(_BSplineCurveTraits.of(poles), parameter, index,
            degree, periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point[] computeUpToThirdDerivative(double parameter, RangedArray<Point> poles,
        RangedArrayOfDoubles weights)
    {
        int degree = poles.getLength() - 1;
        _BSplineCurveKnotArrays bezierKnots = new _BSplineCurveKnotArrays(degree);
        return computeUpToThirdDerivative(parameter, 1, degree, false, poles, weights,
            bezierKnots.getKnot(), bezierKnots.getMultiplicity());
    }

    public static double computeDerivative(double parameter, int derivativeOrder, int index, int degree,
        boolean periodic, RangedArrayOfDoubles poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computeDerivative(_BSplineCurveTraits.ONE_DIMENSION, parameter,
            derivativeOrder, index, degree, periodic, poles, weights, knots, multiplicities);
    }

    public static <Point> Point computeDerivative(double parameter, int derivativeOrder, int index, int degree,
        boolean periodic, RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities)
    {
        return _BSplineCurveComputation.computeDerivative(_BSplineCurveTraits.of(poles), parameter, derivativeOrder,
            index, degree, periodic, poles, weights, knots, multiplicities);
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
    public static int evaluateBSplineBasis(int derivativeRequest, int order, RangedArrayOfDoubles flatKnots,
        double parameter, int[] firstIndex, RangedArray2DOfDoubles basis, boolean periodic)
    {
        return BSplineBasisRecurrence.evaluateBSplineBasis(false, derivativeRequest, order, flatKnots, parameter,
            firstIndex, basis, periodic);
    }

    public static int evaluateBSplineBasis(int derivativeRequest, int order, RangedArrayOfDoubles flatKnots,
        double parameter, int[] firstIndex, RangedArray2DOfDoubles basis)
    {
        return evaluateBSplineBasis(derivativeRequest, order, flatKnots, parameter, firstIndex, basis, false);
    }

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
    public static void evaluate(double parameter, boolean periodic, int derivativeRequest, int[] extrapolationMode,
        int extrapolationModeOffset, int degree, RangedArrayOfDoubles flatKnots, int dimension, double[] poles,
        int polesOffset, double[] results, int resultsOffset)
    {
        int derivativeRow;
        int functionIndex;
        int coordinate;
        int resultIndex;
        int poleIndex;
        int modulus;
        int[] isExtrapolating = new int[2];
        int order = degree + 1;
        int[] firstNonZeroBsplineIndex = new int[1];
        int localRequest = derivativeRequest;

        double[] polesArray = poles;
        int polesArrayOffset = polesOffset;
        int[] extrapolationModes = extrapolationMode;
        int extrapolationModesOffset = extrapolationModeOffset;
        double[] resultArray = results;
        int resultArrayOffset = resultsOffset;
        double localParameter = parameter;
        isExtrapolating[0] = isExtrapolating[1] = 0;
        //
        // check if we are extrapolating to a degree which is smaller than
        // the degree of the Bspline
        //
        if (periodic) {
            double period = flatKnots.getValue(flatKnots.getUpper() - 1) - flatKnots.getValue(2);

            while (localParameter > flatKnots.getValue(flatKnots.getUpper() - 1)) {
                localParameter -= period;
            }

            while (localParameter < flatKnots.getValue(2)) {
                localParameter += period;
            }
        }
        if (parameter < flatKnots.getValue(2) && localRequest < extrapolationModes[extrapolationModesOffset] &&
            extrapolationModes[extrapolationModesOffset] < degree) {
            localRequest = extrapolationModes[extrapolationModesOffset];
            localParameter = flatKnots.getValue(2);
            isExtrapolating[0] = 1;
        }
        if (parameter > flatKnots.getValue(flatKnots.getUpper() - 1) &&
            localRequest < extrapolationModes[extrapolationModesOffset + 1] &&
            extrapolationModes[extrapolationModesOffset + 1] < degree) {
            localRequest = extrapolationModes[extrapolationModesOffset + 1];
            localParameter = flatKnots.getValue(flatKnots.getUpper() - 1);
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

        BSplineCurveLocalBasis bsplineBasis = new BSplineCurveLocalBasis(localRequest, order);

        int errorCode = evaluateBSplineBasis(localRequest, order, flatKnots, localParameter, firstNonZeroBsplineIndex,
            bsplineBasis.getTable());
        if (errorCode != 0) {
            return;
        }
        if (isExtrapolating[0] == 0 && isExtrapolating[1] == 0) {
            resultIndex = 0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    resultArray[resultArrayOffset + resultIndex + coordinate] = 0.0e0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        resultArray[resultArrayOffset + resultIndex + coordinate] += polesArray[polesArrayOffset + (
                            poleIndex - 1) * dimension + coordinate] * bsplineBasis.getValue(derivativeRow,
                            functionIndex);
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
            double[] taylorCoefficients = new double[(localRequest + 1) * dimension];

            resultIndex = 0;
            double inverseFactorial = 1.0e0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] = 0.0e0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        taylorCoefficients[resultIndex + coordinate] += polesArray[
                            polesArrayOffset + (poleIndex - 1) * dimension + coordinate] * bsplineBasis.getValue(
                            derivativeRow, functionIndex);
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
            PolynomialAlgorithms.evaluatePolynomial(parameterOffset, newRequest, localRequest, dimension,
                taylorCoefficients, 0, results, resultsOffset);
        }
    }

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
    public static void evaluate(double parameter, boolean periodic, int derivativeRequest, int[] extrapolationMode,
        int extrapolationModeOffset, int degree, RangedArrayOfDoubles flatKnots, int dimension, double[] poles,
        int polesOffset, double[] weights, int weightsOffset, double[] polesResults, int polesResultsOffset,
        double[] weightsResults, int weightsResultsOffset)
    {
        int derivativeRow;
        int functionIndex;
        int coordinate = 0;
        int resultIndex;
        int poleIndex;
        int modulus;
        int[] isExtrapolating = new int[2];
        int order = degree + 1;
        int[] firstNonZeroBsplineIndex = new int[1];
        int localRequest = derivativeRequest;
        double[] polesArray = poles;
        int polesArrayOffset = polesOffset;
        double[] weightsArray = weights;
        int weightsArrayOffset = weightsOffset;
        int[] extrapolationModes = extrapolationMode;
        int extrapolationModesOffset = extrapolationModeOffset;
        double[] poleResultArray = polesResults;
        int poleResultArrayOffset = polesResultsOffset;
        double[] weightResultArray = weightsResults;
        int weightResultArrayOffset = weightsResultsOffset;
        double localParameter = parameter;
        isExtrapolating[0] = isExtrapolating[1] = 0;
        //
        // check if we are extrapolating to a degree which is smaller than
        // the degree of the Bspline
        //
        if (periodic) {
            double period = flatKnots.getValue(flatKnots.getUpper() - 1) - flatKnots.getValue(2);

            while (localParameter > flatKnots.getValue(flatKnots.getUpper() - 1)) {
                localParameter -= period;
            }

            while (localParameter < flatKnots.getValue(2)) {
                localParameter += period;
            }
        }
        if (parameter < flatKnots.getValue(2) && localRequest < extrapolationModes[extrapolationModesOffset] &&
            extrapolationModes[extrapolationModesOffset] < degree) {
            localRequest = extrapolationModes[extrapolationModesOffset];
            localParameter = flatKnots.getValue(2);
            isExtrapolating[0] = 1;
        }
        if (parameter > flatKnots.getValue(flatKnots.getUpper() - 1) &&
            localRequest < extrapolationModes[extrapolationModesOffset + 1] &&
            extrapolationModes[extrapolationModesOffset + 1] < degree) {
            localRequest = extrapolationModes[extrapolationModesOffset + 1];
            localParameter = flatKnots.getValue(flatKnots.getUpper() - 1);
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

        BSplineCurveLocalBasis bsplineBasis = new BSplineCurveLocalBasis(localRequest, order);
        int errorCode = evaluateBSplineBasis(localRequest, order, flatKnots, localParameter, firstNonZeroBsplineIndex,
            bsplineBasis.getTable());
        if (errorCode != 0) {
            return;
        }
        if (isExtrapolating[0] == 0 && isExtrapolating[1] == 0) {
            resultIndex = 0;
            int weightIndex = 0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    poleResultArray[poleResultArrayOffset + resultIndex + coordinate] = 0.0e0;
                }
                weightResultArray[weightResultArrayOffset + weightIndex] = 0.0e0;

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        poleResultArray[poleResultArrayOffset + resultIndex + coordinate] += polesArray[
                            polesArrayOffset + (poleIndex - 1) * dimension + coordinate] * weightsArray[
                            weightsArrayOffset + poleIndex - 1] * bsplineBasis.getValue(derivativeRow, functionIndex);
                    }
                    weightResultArray[weightResultArrayOffset + weightIndex] += weightsArray[weightsArrayOffset +
                        poleIndex - 1] * bsplineBasis.getValue(derivativeRow, functionIndex);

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
            double[] taylorCoefficients = new double[(localRequest + 1) * dimension];
            resultIndex = 0;
            double inverseFactorial = 1.0e0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    taylorCoefficients[resultIndex + coordinate] = 0.0e0;
                }

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        taylorCoefficients[resultIndex + coordinate] += polesArray[
                            polesArrayOffset + (poleIndex - 1) * dimension + coordinate] * weightsArray[
                            weightsArrayOffset + poleIndex - 1] * bsplineBasis.getValue(derivativeRow, functionIndex);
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
            PolynomialAlgorithms.evaluatePolynomial(parameterOffset, newRequest, localRequest, dimension,
                taylorCoefficients, 0, polesResults, polesResultsOffset);
            resultIndex = 0;
            inverseFactorial = 1.0e0;

            for (derivativeRow = 1; derivativeRow <= localRequest + 1; derivativeRow++) {
                poleIndex = firstNonZeroBsplineIndex[0];
                taylorCoefficients[resultIndex] = 0.0e0;

                for (functionIndex = 1; functionIndex <= order; functionIndex++) {
                    taylorCoefficients[resultIndex] += weightsArray[weightsArrayOffset +
                        poleIndex - 1] * bsplineBasis.getValue(derivativeRow, functionIndex);
                    poleIndex = poleIndex % modulus;
                    poleIndex += 1;
                }
                taylorCoefficients[resultIndex] *= inverseFactorial;
                resultIndex += 1;
                inverseFactorial /= (double)derivativeRow;
            }
            PolynomialAlgorithms.evaluatePolynomial(parameterOffset, newRequest, localRequest, 1, taylorCoefficients,
                0, weightsResults, weightsResultsOffset);
        }
    }

    private static double[] getValues(Double[] points)
    {
        double[] values = new double[points.length];
        for (int index = 0; index < points.length; index++) {
            values[index] = points[index];
        }
        return values;
    }

    private static void evaluateControlPolygon(int degree, int dimension, double[] poles, int polesOffset,
        double[] weights, int weightsOffset, double[] origin, int originOffset, double[] result, int resultOffset)
    {
        // Accumulate coordinates together for contiguous access to each pole.
        for (int coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate] = 0.0;
        }
        for (int poleIndex = 0; poleIndex <= degree; ++poleIndex) {
            double weight = weights[weightsOffset + poleIndex];
            if (weight == 0.0) {
                continue;
            }
            double[] poleData = poles;
            int poleDataOffset = polesOffset + poleIndex * dimension;
            for (int coordinate = 0; coordinate < dimension; ++coordinate) {
                result[resultOffset + coordinate] += weight * (poleData[poleDataOffset + coordinate] -
                    origin[originOffset + coordinate]);
            }
        }
        for (int coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate] += origin[originOffset + coordinate];
        }
    }

    private static void evaluateDeBoor(double parameter, int degree, double[] knots, int knotsOffset, int dimension,
        double[] poles, int polesOffset)
    {
        if (degree == 0) {
            return;
        }
        int poleSize = dimension;
        double[] origin = new double[poleSize];
        BSplineBasisRecurrence.translateControlPolygon(degree + 1, poleSize, poles, polesOffset, origin, 0);
        double[] knotArray = knots;
        int knotArrayOffset = knotsOffset;
        for (int level = 0; level < degree; ++level) {
            double[] currentPole = poles;
            int currentPoleOffset = polesOffset;
            for (int poleIndex = 0; poleIndex < degree - level; ++poleIndex) {
                double knotDistance = knotArray[knotArrayOffset + degree + poleIndex] - knotArray[knotArrayOffset +
                    level + poleIndex];
                double leftWeight = (knotArray[knotArrayOffset + degree + poleIndex] - parameter) / knotDistance;
                // Anchor interpolation at the nearer pole to retain constant coordinates
                // and exact endpoints, including when the other pole is much larger.
                boolean isRightNear = leftWeight <= 0.5;
                // Compute the small weight from its own knot distance. Subtracting a
                // weight rounded to one would discard a valid endpoint contribution.
                double weight = isRightNear ? leftWeight : (parameter - knotArray[knotArrayOffset + level +
                    poleIndex]) / knotDistance;
                double[] basePole = currentPole;
                int basePoleOffset = isRightNear ? currentPoleOffset + dimension : currentPoleOffset;
                double[] otherPole = currentPole;
                int otherPoleOffset = isRightNear ? currentPoleOffset : currentPoleOffset + dimension;
                if (weight == 0.0) {
                    System.arraycopy(basePole, basePoleOffset, currentPole, currentPoleOffset, poleSize);
                    currentPoleOffset += dimension;
                    continue;
                }
                for (int coordinate = 0; coordinate < dimension; ++coordinate) {
                    double baseValue = basePole[basePoleOffset + coordinate];
                    double otherValue = otherPole[otherPoleOffset + coordinate];
                    // Opposite signs can overflow the difference despite a finite interpolation.
                    boolean hasOppositeSigns = (baseValue < 0.0 && otherValue > 0.0) || (baseValue > 0.0 &&
                        otherValue < 0.0);
                    currentPole[currentPoleOffset + coordinate] = hasOppositeSigns
                        ? (1.0 - weight) * baseValue + weight * otherValue : Math.fma(weight, otherValue - baseValue,
                        baseValue);
                }
                currentPoleOffset += dimension;
            }
        }
        // The first coordinate block holds the evaluated point.
        for (int coordinate = 0; coordinate < poleSize; ++coordinate) {
            poles[polesOffset + coordinate] += origin[coordinate];
        }
    }
}
