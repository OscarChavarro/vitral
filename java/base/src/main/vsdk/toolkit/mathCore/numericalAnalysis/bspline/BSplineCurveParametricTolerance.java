package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;

/**
 * Converts a tolerance in the space of a B-spline curve to a tolerance in its parameter, with an upper bound of the
 * derivative.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
public class BSplineCurveParametricTolerance
{
    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    public static double computeParametricTolerance(double[] poles, int polesOffset, int dimension, int numberOfPoles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles flatKnots, int degree, double tolerance3D)
    {
        double uTolerance;
        int poleIndex;
        int neighborCoordinateIndex;
        int coordinateIndex;
        int lower;
        int upper;
        int previousPoleIndex;
        int previousCoordinateIndex;
        int order = degree + 1;
        int neighborSpan = (degree << 1) + 1;
        double derivativeBound;
        double difference;
        double weight;
        double minimumWeight;
        double inverseKnotDistance;
        double poleX;
        double poleY;
        double poleZ;
        double previousPoleX;
        double previousPoleY;
        double previousPoleZ;
        double poleWeight;
        double previousPoleWeight;
        double[] knotArray = flatKnots.getData();
        int knotArrayOffset = flatKnots.getPosition(flatKnots.getLower());
        double[] poleArray = poles;
        int poleArrayOffset = polesOffset;
        double maximumDerivative = 0.0e0;
        int numberOfFunctions = flatKnots.getLength() - order;
        switch (dimension) {
            case 2:
                {
                    if (weights != null) {
                        double[] weightArray = (weights).getData();
                        int weightArrayOffset = (weights).getPosition(weights.getLower());
                        minimumWeight = weightArray[weightArrayOffset];

                        for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                            weight = weightArray[weightArrayOffset + weightIndex];
                            if (weight < minimumWeight) {
                                minimumWeight = weight;
                            }
                        }

                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            coordinateIndex = poleIndex << 1;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousCoordinateIndex = previousPoleIndex << 1;
                            poleX = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            poleY = poleArray[poleArrayOffset + coordinateIndex];
                            previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex];
                            poleWeight = weightArray[weightArrayOffset + poleIndex];
                            previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex];
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            lower = functionIndex - order;
                            if (lower < 0) {
                                lower = 0;
                            }
                            upper = neighborSpan + functionIndex;
                            if (upper > numberOfFunctions) {
                                upper = numberOfFunctions;
                            }

                            for (int neighbor = lower; neighbor < upper; neighbor++) {
                                neighborCoordinateIndex = neighbor % numberOfPoles;
                                neighborCoordinateIndex = neighborCoordinateIndex << 1;
                                derivativeBound = 0.0e0;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleX) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleX) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleY) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleY) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                derivativeBound *= inverseKnotDistance;
                                if (maximumDerivative < derivativeBound) {
                                    maximumDerivative = derivativeBound;
                                }
                            }
                        }
                        maximumDerivative /= minimumWeight;
                    } else {
                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            poleIndex = poleIndex << 1;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousPoleIndex = previousPoleIndex << 1;
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            derivativeBound = 0.0e0;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    break;
                }
            case 3:
                {
                    if (weights != null) {
                        double[] weightArray = (weights).getData();
                        int weightArrayOffset = (weights).getPosition(weights.getLower());
                        minimumWeight = weightArray[weightArrayOffset];

                        for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                            weight = weightArray[weightArrayOffset + weightIndex];
                            if (weight < minimumWeight) {
                                minimumWeight = weight;
                            }
                        }

                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            coordinateIndex = (poleIndex << 1) + poleIndex;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousCoordinateIndex = (previousPoleIndex << 1) + previousPoleIndex;
                            poleX = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            poleY = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            poleZ = poleArray[poleArrayOffset + coordinateIndex];
                            previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            previousPoleZ = poleArray[poleArrayOffset + previousCoordinateIndex];
                            poleWeight = weightArray[weightArrayOffset + poleIndex];
                            previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex];
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            lower = functionIndex - order;
                            if (lower < 0) {
                                lower = 0;
                            }
                            upper = neighborSpan + functionIndex;
                            if (upper > numberOfFunctions) {
                                upper = numberOfFunctions;
                            }

                            for (int neighbor = lower; neighbor < upper; neighbor++) {
                                neighborCoordinateIndex = neighbor % numberOfPoles;
                                neighborCoordinateIndex = (neighborCoordinateIndex << 1) + neighborCoordinateIndex;
                                derivativeBound = 0.0e0;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleX) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleX) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleY) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleY) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleZ) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleZ) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                derivativeBound *= inverseKnotDistance;
                                if (maximumDerivative < derivativeBound) {
                                    maximumDerivative = derivativeBound;
                                }
                            }
                        }
                        maximumDerivative /= minimumWeight;
                    } else {
                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            poleIndex = (poleIndex << 1) + poleIndex;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousPoleIndex = (previousPoleIndex << 1) + previousPoleIndex;
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            derivativeBound = 0.0e0;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    break;
                }
            case 4:
                {
                    if (weights != null) {
                        double[] weightArray = (weights).getData();
                        int weightArrayOffset = (weights).getPosition(weights.getLower());
                        minimumWeight = weightArray[weightArrayOffset];

                        for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                            weight = weightArray[weightArrayOffset + weightIndex];
                            if (weight < minimumWeight) {
                                minimumWeight = weight;
                            }
                        }

                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            coordinateIndex = poleIndex << 2;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousCoordinateIndex = previousPoleIndex << 2;
                            poleX = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            poleY = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            poleZ = poleArray[poleArrayOffset + coordinateIndex];
                            coordinateIndex++;
                            double poleW = poleArray[poleArrayOffset + coordinateIndex];
                            previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            previousPoleZ = poleArray[poleArrayOffset + previousCoordinateIndex];
                            previousCoordinateIndex++;
                            double previousPoleW = poleArray[poleArrayOffset + previousCoordinateIndex];
                            poleWeight = weightArray[weightArrayOffset + poleIndex];
                            previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex];
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            lower = functionIndex - order;
                            if (lower < 0) {
                                lower = 0;
                            }
                            upper = neighborSpan + functionIndex;
                            if (upper > numberOfFunctions) {
                                upper = numberOfFunctions;
                            }

                            for (int neighbor = lower; neighbor < upper; neighbor++) {
                                neighborCoordinateIndex = neighbor % numberOfPoles;
                                neighborCoordinateIndex = neighborCoordinateIndex << 2;
                                derivativeBound = 0.0e0;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleX) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleX) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleY) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleY) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleZ) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleZ) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                neighborCoordinateIndex++;
                                difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex] - poleW) *
                                    poleWeight) - ((poleArray[poleArrayOffset + neighborCoordinateIndex] -
                                    previousPoleW) * previousPoleWeight));
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                                derivativeBound *= inverseKnotDistance;
                                if (maximumDerivative < derivativeBound) {
                                    maximumDerivative = derivativeBound;
                                }
                            }
                        }
                        maximumDerivative /= minimumWeight;
                    } else {
                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            poleIndex = poleIndex << 2;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousPoleIndex = previousPoleIndex << 2;
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            derivativeBound = 0.0e0;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            poleIndex++;
                            previousPoleIndex++;
                            difference = poleArray[poleArrayOffset + poleIndex] - poleArray[poleArrayOffset +
                                previousPoleIndex];
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    break;
                }
            default:
                {
                    if (weights != null) {
                        double[] weightArray = (weights).getData();
                        int weightArrayOffset = (weights).getPosition(weights.getLower());
                        minimumWeight = weightArray[weightArrayOffset];

                        for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                            weight = weightArray[weightArrayOffset + weightIndex];
                            if (weight < minimumWeight) {
                                minimumWeight = weight;
                            }
                        }

                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            coordinateIndex = poleIndex * dimension;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousCoordinateIndex = previousPoleIndex * dimension;
                            poleWeight = weightArray[weightArrayOffset + poleIndex];
                            previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex];
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            lower = functionIndex - order;
                            if (lower < 0) {
                                lower = 0;
                            }
                            upper = neighborSpan + functionIndex;
                            if (upper > numberOfFunctions) {
                                upper = numberOfFunctions;
                            }

                            for (int neighbor = lower; neighbor < upper; neighbor++) {
                                neighborCoordinateIndex = neighbor % numberOfPoles;
                                neighborCoordinateIndex *= dimension;
                                derivativeBound = 0.0e0;

                                for (int coordinate = 0; coordinate < dimension; coordinate++) {
                                    difference = (((poleArray[poleArrayOffset + neighborCoordinateIndex + coordinate] -
                                        poleArray[poleArrayOffset + coordinateIndex + coordinate]) * poleWeight) - (
                                        (poleArray[poleArrayOffset + neighborCoordinateIndex + coordinate] - poleArray[
                                        poleArrayOffset + previousCoordinateIndex + coordinate]) * previousPoleWeight));
                                    if (difference < 0) {
                                        difference = -difference;
                                    }
                                    derivativeBound += difference;
                                }
                                derivativeBound *= inverseKnotDistance;
                                if (maximumDerivative < derivativeBound) {
                                    maximumDerivative = derivativeBound;
                                }
                            }
                        }
                        maximumDerivative /= minimumWeight;
                    } else {
                        for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                            poleIndex = functionIndex % numberOfPoles;
                            poleIndex *= dimension;
                            previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                            previousPoleIndex *= dimension;
                            inverseKnotDistance = knotArray[knotArrayOffset + functionIndex + degree] - knotArray[
                                knotArrayOffset + functionIndex];
                            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                            derivativeBound = 0.0e0;

                            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                                difference = poleArray[poleArrayOffset + poleIndex + coordinate] - poleArray[
                                    poleArrayOffset + previousPoleIndex + coordinate];
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                            }
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                }
        }
        maximumDerivative *= degree;
        if (maximumDerivative > Double.MIN_NORMAL) {
            uTolerance = tolerance3D / maximumDerivative;
        } else {
            uTolerance = tolerance3D / Double.MIN_NORMAL;
        }
        return uTolerance;
    }

    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    public static <Point> double computeParametricTolerance(RangedArray<Point> poles, RangedArrayOfDoubles weights,
        int numberOfPoles, RangedArrayOfDoubles flatKnots, int degree, double tolerance3D)
    {
        return computeParametricToleranceOfPoints(poles, weights, numberOfPoles, flatKnots, degree, tolerance3D);
    }

    /**
     * Computes the parametric tolerance corresponding to a 3D tolerance
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param numberOfPoles number of poles
     * @param flatKnots flat knot sequence
     * @param degree degree of the B-spline
     * @param tolerance3D 3D tolerance
     * @return computed parametric tolerance
     */
    private static <Point> double computeParametricToleranceOfPoints(RangedArray<Point> poles,
        RangedArrayOfDoubles weights, int numberOfPoles, RangedArrayOfDoubles flatKnots, int degree, double tolerance3D)
    {
        int dimension = _BSplineCurveTraits.of(poles).getDimension();
        RangedArrayOfDoubles polesArray = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        PolynomialAlgorithms.copyPolesToCoordinates(poles, polesArray);
        return computeParametricTolerance(polesArray.getData(), polesArray.getPosition(1), dimension, numberOfPoles,
            weights, flatKnots, degree, tolerance3D);
    }
}
