package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.RationalDerivatives;

/**
 * Moves poles of a B-spline curve so that a point of it, or a point and its tangent, reaches a new value. The knots do
 * not change.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
public class BSplineCurveDeformation
{
    /**
     * Share of a displacement that each pole takes when a point moves, along one direction of a curve or a surface.
     *
     * The functions of the basis that are not zero at the parameter are numbered from 0. Each one multiplies a
     * different pole: on a periodic basis the poles continue after the last one with the first one, and when there are
     * fewer poles than functions, the functions of the same pole are added.
     */
    public static class PoleShares
    {
        private final RangedArrayOfDoubles values;
        private int firstFunction = 0;
        private int numberOfFunctions = 0;
        private final int numberOfPoles;
        private final int firstPole;
        private final int lastPole;
        private int firstMain = -1;
        private int lastMain = -1;

        /** Poles start at 1; only the ones from firstPole to lastPole can move. */
        public PoleShares(double parameter, int degree, RangedArrayOfDoubles flatKnots, int numberOfPoles,
            int firstPole, int lastPole)
        {
            values = new RangedArrayOfDoubles(0, degree);
            this.numberOfPoles = numberOfPoles;
            this.firstPole = firstPole;
            this.lastPole = lastPole;
            int order = degree + 1;
            RangedArray2DOfDoubles basis = new RangedArray2DOfDoubles(values.getData(), values.getPosition(0), 1, 1, 1,
                order);
            int[] firstIndex = {0};
            int errorCode = BSplineCurveAlgorithms.evaluateBSplineBasis(0, order, flatKnots, parameter, firstIndex,
                basis);
            firstFunction = firstIndex[0];
            if (errorCode != 0) {
                return;
            }
            numberOfFunctions = Math.min(order, numberOfPoles);
            for (int functionIndex = numberOfFunctions; functionIndex < order; functionIndex++) {
                values.setValue(functionIndex % numberOfPoles,
                    values.getValue(functionIndex % numberOfPoles) + values.getValue(functionIndex));
            }

            double maximumValue = 0.0;
            for (int functionIndex = 0; functionIndex < numberOfFunctions; functionIndex++) {
                if (isMovable(functionIndex) && values.getValue(functionIndex) > maximumValue) {
                    firstMain = functionIndex;
                    maximumValue = values.getValue(functionIndex);
                }
            }

            // two poles have the same influence if there is a symmetry
            lastMain = firstMain;
            int nextFunction = firstMain + 1;
            if (!isEmpty() && nextFunction < numberOfFunctions && isMovable(nextFunction) &&
                Math.abs(values.getValue(nextFunction) - maximumValue) < 1.e-10) {
                lastMain = nextFunction;
            }
        }

        /** Tells if the poles that can move have no influence on the point, or the basis can not be evaluated. */
        public boolean isEmpty()
        {
            return firstMain < 0;
        }

        public int getNumberOfFunctions()
        {
            return numberOfFunctions;
        }

        public double getValue(int function)
        {
            return values.getValue(function);
        }

        public int getPole(int function)
        {
            return (firstFunction + function - 1) % numberOfPoles + 1;
        }

        public boolean isMovable(int function)
        {
            int poleIndex = getPole(function);
            return poleIndex >= firstPole && poleIndex <= lastPole;
        }

        /** Number of poles from this one to the ones with the greatest influence. */
        public double getDistance(int function)
        {
            if (function < firstMain) {
                return firstMain - function;
            }
            return function > lastMain ? function - lastMain : 0.0;
        }

        /**
         * Pole of the first function that can move, or 0. It is greater than the last one if they pass by the end of a
         * period.
         */
        public int getFirstMovedPole()
        {
            for (int functionIndex = 0; functionIndex < numberOfFunctions && !isEmpty(); functionIndex++) {
                if (isMovable(functionIndex)) {
                    return getPole(functionIndex);
                }
            }
            return 0;
        }

        /** Pole of the last function that can move, or 0. */
        public int getLastMovedPole()
        {
            for (int functionIndex = numberOfFunctions - 1; functionIndex >= 0 && !isEmpty(); functionIndex--) {
                if (isMovable(functionIndex)) {
                    return getPole(functionIndex);
                }
            }
            return 0;
        }
    }

    /**
     * Find the new poles which allows an old point (with a
     * given <u> as parameter) to reach a new position
     * firstPole and lastPole indicate the range of poles we can move
     * (1, getNumberOfPoles-1) or (2, getNumberOfPoles) -> no constraint for one side
     * don't enter (1,getNumberOfPoles) -> error: rigid move
     * (2, getNumberOfPoles-1) -> the ends are enforced
     * (3, getNumberOfPoles-2) -> the ends and the tangency are enforced
     * if Problem in BSplineBasis calculation, or if the poles of the range
     * have no influence on the point, no change for the curve
     * and firstModifiedPole, lastModifiedPole = 0
     * On a periodic curve firstModifiedPole is greater than lastModifiedPole if the
     * poles that move pass from the last one to the first one
     */
    public static <Point> void movePoint(double parameter, Point displacement, int firstPole, int lastPole, int degree,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles flatKnots,
        int[] firstModifiedPole, int[] lastModifiedPole, RangedArray<Point> newPoles)
    {
        movePolesToReachPoint(parameter, displacement, firstPole, lastPole, degree, poles, weights, flatKnots,
            firstModifiedPole, lastModifiedPole, newPoles);
    }

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not null
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    public static int movePointAndTangent(double parameter, int poleDimension, double[] displacement,
        int displacementOffset, double[] derivativeChange, int derivativeChangeOffset, double tolerance, int degree,
        int startingCondition, int endingCondition, double[] poles, int polesOffset, RangedArrayOfDoubles weights,
        RangedArrayOfDoubles flatKnots, double[] newPoles, int newPolesOffset)
    {
        int errorStatus;
        int[] index = new int[1];
        int otherIndex;

        double[] newParameter = new double[1];
        double relativePosition;
        double endValue;
        double startValue;

        errorStatus = 0;
        double[] weightsArray = null;
        int weightsArrayOffset = 0;
        if (weights != null) {
            weightsArray = weights.getData();
            weightsArrayOffset = weights.getPosition(weights.getLower());
        }

        double[] polesArray = poles;
        int polesArrayOffset = polesOffset;
        double[] newPolesArray = newPoles;
        int newPolesArrayOffset = newPolesOffset;
        double[] displacementArray = displacement;
        int displacementArrayOffset = displacementOffset;
        double[] derivativeChangeArray = derivativeChange;
        int derivativeChangeArrayOffset = derivativeChangeOffset;
        int order = degree + 1;
        int numberOfKnots = flatKnots.getLength();
        int numberOfPoles = numberOfKnots - order;
        int conditions = startingCondition + endingCondition + 4;
        //
        // check validity of input data
        //
        if (startingCondition >= -1 && startingCondition <= degree && endingCondition >= -1 &&
            endingCondition <= degree && conditions <= numberOfPoles) {
            //
            // check the parameter is within bounds
            //
            int startIndex = flatKnots.getLower() + degree;
            int endIndex = flatKnots.getUpper() - degree;
            //
            //  check if there is enough room to move the poles
            //
            conditions = 1;
            if (startingCondition == -1) {
                conditions = (conditions != 0 && (flatKnots.getValue(startIndex) <= parameter) ? 1 : 0);
            } else {
                conditions = (conditions != 0 && (flatKnots.getValue(startIndex) + tolerance < parameter) ? 1 : 0);
            }
            if (endingCondition == -1) {
                conditions = (conditions != 0 && (flatKnots.getValue(endIndex) >= parameter) ? 1 : 0);
            } else {
                conditions = (conditions != 0 && (flatKnots.getValue(endIndex) - tolerance > parameter) ? 1 : 0);
            }

            if (conditions != 0) {
                //
                // build 2 auxiliary functions
                //
                RangedArrayOfDoubles schoenbergPoints = new RangedArrayOfDoubles(1, numberOfPoles);
                RangedArrayOfDoubles firstFunction = new RangedArrayOfDoubles(1, numberOfPoles);
                RangedArrayOfDoubles secondFunction = new RangedArrayOfDoubles(1, numberOfPoles);

                BSplineKnotAlgorithms.buildSchoenbergPoints(degree, flatKnots, schoenbergPoints);
                startIndex = startingCondition + 2;
                endIndex = numberOfPoles - endingCondition - 1;
                BSplineKnotAlgorithms.locateParameter(schoenbergPoints, parameter, false, startIndex, endIndex, index,
                    newParameter, 0, 1);

                if (index[0] == startIndex) {
                    otherIndex = index[0] + 1;
                } else if (index[0] == endIndex) {
                    otherIndex = index[0] - 1;
                } else if (parameter - flatKnots.getValue(index[0]) < flatKnots.getValue(index[0] + 1) - parameter) {
                    otherIndex = index[0] - 1;
                } else {
                    otherIndex = index[0] + 1;
                }
                int exponent = 3;

                int firstMovablePole = startingCondition + 2;
                int lastMovablePole = numberOfPoles - endingCondition - 1;
                if (firstMovablePole == 1) {
                    startValue = schoenbergPoints.getValue(numberOfPoles) - schoenbergPoints.getValue(1);
                    startValue = schoenbergPoints.getValue(1) - startValue;
                } else {
                    startValue = schoenbergPoints.getValue(firstMovablePole - 1);
                }
                if (lastMovablePole == numberOfPoles) {
                    endValue = schoenbergPoints.getValue(numberOfPoles) - schoenbergPoints.getValue(1);
                    endValue = schoenbergPoints.getValue(numberOfPoles) + endValue;
                } else {
                    endValue = schoenbergPoints.getValue(lastMovablePole + 1);
                }

                for (int poleIndex = 1; poleIndex < firstMovablePole; poleIndex++) {
                    firstFunction.setValue(poleIndex, 0.e0);
                    secondFunction.setValue(poleIndex, 0.0e0);
                }

                for (int poleIndex = lastMovablePole + 1; poleIndex <= numberOfPoles; poleIndex++) {
                    firstFunction.setValue(poleIndex, 0.e0);
                    secondFunction.setValue(poleIndex, 0.0e0);
                }
                double inverseDistance = 1.0e0 / (schoenbergPoints.getValue(index[0]) - startValue);

                for (int poleIndex = firstMovablePole; poleIndex <= index[0]; poleIndex++) {
                    relativePosition = schoenbergPoints.getValue(poleIndex) - startValue;
                    relativePosition *= inverseDistance;
                    firstFunction.setValue(poleIndex, 1.0e0);

                    for (int power = 0; power < exponent; power++) {
                        firstFunction.setValue(poleIndex, firstFunction.getValue(poleIndex) * relativePosition);
                    }
                }
                inverseDistance = 1.0e0 / (endValue - schoenbergPoints.getValue(index[0]));

                for (int poleIndex = index[0]; poleIndex <= lastMovablePole; poleIndex++) {
                    relativePosition = endValue - schoenbergPoints.getValue(poleIndex);
                    relativePosition *= inverseDistance;
                    firstFunction.setValue(poleIndex, 1.0e0);

                    for (int power = 0; power < exponent; power++) {
                        firstFunction.setValue(poleIndex, firstFunction.getValue(poleIndex) * relativePosition);
                    }
                }

                inverseDistance = 1.0e0 / (schoenbergPoints.getValue(otherIndex) - startValue);

                for (int poleIndex = firstMovablePole; poleIndex <= otherIndex; poleIndex++) {
                    relativePosition = schoenbergPoints.getValue(poleIndex) - startValue;
                    relativePosition *= inverseDistance;
                    secondFunction.setValue(poleIndex, 1.0e0);

                    for (int power = 0; power < exponent; power++) {
                        secondFunction.setValue(poleIndex, secondFunction.getValue(poleIndex) * relativePosition);
                    }
                }
                inverseDistance = 1.0e0 / (endValue - schoenbergPoints.getValue(otherIndex));

                for (int poleIndex = otherIndex; poleIndex <= lastMovablePole; poleIndex++) {
                    relativePosition = endValue - schoenbergPoints.getValue(poleIndex);
                    relativePosition *= inverseDistance;
                    secondFunction.setValue(poleIndex, 1.0e0);

                    for (int power = 0; power < exponent; power++) {
                        secondFunction.setValue(poleIndex, secondFunction.getValue(poleIndex) * relativePosition);
                    }
                }

                //
                //  compute the point and derivatives of both functions
                //
                double[][] results = new double[2][2];
                double[][] weightsResults = new double[2][2];
                int[] extrapolationModes = new int[2];
                int derivativeRequest = 1;
                int dimension = 1;
                boolean periodic = false;

                extrapolationModes[0] = degree;
                extrapolationModes[1] = degree;
                if (weights != null) {
                    //
                    // evaluate in homogenised form
                    //
                    BSplineCurveAlgorithms.evaluate(parameter, periodic, derivativeRequest, extrapolationModes, 0,
                        degree, flatKnots, dimension, firstFunction.getData(), firstFunction.getPosition(1),
                        weightsArray, weightsArrayOffset, results[0], 0, weightsResults[0], 0);

                    BSplineCurveAlgorithms.evaluate(parameter, periodic, derivativeRequest, extrapolationModes, 0,
                        degree, flatKnots, dimension, secondFunction.getData(), secondFunction.getPosition(1),
                        weightsArray, weightsArrayOffset, results[1], 0, weightsResults[1], 0);
                    //
                    //  compute the rational derivatives values
                    //
                    for (int functionIndex = 0; functionIndex < 2; functionIndex++) {
                        RationalDerivatives.computeRationalDerivatives(1, 1, results[functionIndex], 0,
                            weightsResults[functionIndex], 0, results[functionIndex], 0);
                    }
                } else {
                    BSplineCurveAlgorithms.evaluate(parameter, false, 1, extrapolationModes, 0, degree, flatKnots, 1,
                        firstFunction.getData(), firstFunction.getPosition(1), results[0], 0);

                    BSplineCurveAlgorithms.evaluate(parameter, false, 1, extrapolationModes, 0, degree, flatKnots, 1,
                        secondFunction.getData(), secondFunction.getPosition(1), results[1], 0);
                }
                // the inverse of the matrix of the results
                double determinant = results[1][1] * results[0][0] - results[0][1] * results[1][0];
                if (Math.abs(determinant) <= Double.MIN_NORMAL) {
                    throw new InvalidBSplineException(
                        "BSplineCurveDeformation::movePointAndTangent() - matrix has zero determinant");
                }
                double inverse = 1.0 / determinant;
                double inverse00 = results[1][1] * inverse;
                double inverse01 = -results[0][1] * inverse;
                double inverse10 = -results[1][0] * inverse;
                double inverse11 = results[0][0] * inverse;
                RangedArrayOfDoubles firstCoefficients = new RangedArrayOfDoubles(0, poleDimension - 1);
                RangedArrayOfDoubles secondCoefficients = new RangedArrayOfDoubles(0, poleDimension - 1);

                for (int coordinate = 0; coordinate < poleDimension; coordinate++) {
                    firstCoefficients.setValue(coordinate, inverse00 * displacementArray[displacementArrayOffset +
                        coordinate] + inverse10 * derivativeChangeArray[derivativeChangeArrayOffset + coordinate]);
                    secondCoefficients.setValue(coordinate, inverse01 * displacementArray[displacementArrayOffset +
                        coordinate] + inverse11 * derivativeChangeArray[derivativeChangeArrayOffset + coordinate]);
                }
                index[0] = 0;

                for (int poleIndex = 0; poleIndex < numberOfPoles; poleIndex++) {
                    for (int coordinate = 0; coordinate < poleDimension; coordinate++) {
                        newPolesArray[newPolesArrayOffset + index[0]] = polesArray[polesArrayOffset + index[0]];
                        newPolesArray[newPolesArrayOffset + index[0]] += firstFunction.getValue(poleIndex + 1) *
                            firstCoefficients.getValue(coordinate);
                        newPolesArray[newPolesArrayOffset + index[0]] += secondFunction.getValue(poleIndex + 1) *
                            secondCoefficients.getValue(coordinate);
                        index[0] += 1;
                    }
                }
            } else {
                errorStatus = 1;
            }
        } else {
            errorStatus = 2;
        }
        return errorStatus;
    }

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not null
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    public static <Point> int movePointAndTangent(double parameter, Point displacement, Point derivativeChange,
        double tolerance, int degree, int startingCondition, int endingCondition, RangedArray<Point> poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles flatKnots, RangedArray<Point> newPoles)
    {
        return movePolesToReachPointAndTangent(parameter, displacement, derivativeChange, tolerance, degree,
            startingCondition, endingCondition, poles, weights, flatKnots, newPoles);
    }

    /**
     * Moves a point on the B-spline curve by modifying poles
     * @param parameter parameter value where point is moved
     * @param displacement displacement vector
     * @param firstPole first pole index to modify
     * @param lastPole last pole index to modify
     * @param degree degree of the B-spline
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param flatKnots flat knot sequence
     * @param firstModifiedPole first modified pole index
     * @param lastModifiedPole last modified pole index
     * @param newPoles resulting poles
     */
    private static <Point> void movePolesToReachPoint(double parameter, Point displacement, int firstPole, int lastPole,
        int degree, RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles flatKnots,
        int[] firstModifiedPole, int[] lastModifiedPole, RangedArray<Point> newPoles)
    {
        for (int poleIndex = poles.getLower(); poleIndex <= poles.getUpper(); poleIndex++) {
            newPoles.setValue(poleIndex, poles.getValue(poleIndex));
        }

        PoleShares shares = new PoleShares(parameter, degree, flatKnots, poles.getLength(), firstPole, lastPole);
        firstModifiedPole[0] = shares.getFirstMovedPole();
        lastModifiedPole[0] = shares.getLastMovedPole();
        if (shares.isEmpty()) {
            return;
        }

        // compute the vector of displacement
        double distributedShare = 0.0;
        double totalWeight = 0.0;
        for (int functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            double functionValue = shares.getValue(functionIndex);
            if (weights != null) {
                functionValue = weights.getValue(shares.getPole(functionIndex)) * shares.getValue(functionIndex);
                totalWeight += functionValue;
            }
            if (shares.isMovable(functionIndex)) {
                distributedShare += 1. / (shares.getDistance(functionIndex) + 1.) * functionValue;
            }
        }
        double coefficient = weights != null ? totalWeight / distributedShare : 1. / distributedShare;

        // compute the new poles
        _BSplineCurveTraits<Point, RangedArray<Point>> traits = _BSplineCurveTraits.ofPoint(displacement);
        for (int functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            if (shares.isMovable(functionIndex)) {
                int poleIndex = shares.getPole(functionIndex);
                newPoles.setValue(poleIndex, traits.addMultiplied(poles.getValue(poleIndex), displacement,
                    coefficient / (shares.getDistance(functionIndex) + 1.)));
            }
        }
    }

    /**
     * Moves a point and tangent on the B-spline curve by modifying poles
     * @param parameter parameter value where point and tangent are moved
     * @param displacement displacement vector for point
     * @param derivativeChange displacement vector for tangent
     * @param tolerance tolerance for computation
     * @param degree degree of the B-spline
     * @param startingCondition starting boundary condition
     * @param endingCondition ending boundary condition
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param flatKnots flat knot sequence
     * @param newPoles resulting poles
     * @param errorStatus error status of the operation
     */
    private static <Point> int movePolesToReachPointAndTangent(double parameter, Point displacement,
        Point derivativeChange, double tolerance, int degree, int startingCondition, int endingCondition,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles flatKnots,
        RangedArray<Point> newPoles)
    {
        int numberOfPoles = poles.getLength();

        if (newPoles.getLength() != numberOfPoles) {
            throw new InvalidBSplineException("BSplineCurveDeformation: the arrays of poles have different lengths");
        }
        _BSplineCurveTraits<Point, RangedArray<Point>> traits = _BSplineCurveTraits.ofPoint(displacement);
        int dimension = traits.getDimension();
        double[] displacementArray = new double[dimension];
        traits.convertPointToCoordinates(displacementArray, 0, displacement);
        double[] derivativeChangeArray = new double[dimension];
        traits.convertPointToCoordinates(derivativeChangeArray, 0, derivativeChange);
        RangedArrayOfDoubles polesArray = new RangedArrayOfDoubles(1, dimension * numberOfPoles);
        PolynomialAlgorithms.copyPolesToCoordinates(poles, polesArray);
        RangedArrayOfDoubles newPolesArray = new RangedArrayOfDoubles(1, dimension * numberOfPoles);

        int errorStatus = movePointAndTangent(parameter, dimension, displacementArray, 0, derivativeChangeArray, 0,
            tolerance, degree, startingCondition, endingCondition, polesArray.getData(), polesArray.getPosition(1),
            weights, flatKnots, newPolesArray.getData(), newPolesArray.getPosition(1));
        if (errorStatus == 0) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPolesArray, newPoles);
        }
        return errorStatus;
    }
}
