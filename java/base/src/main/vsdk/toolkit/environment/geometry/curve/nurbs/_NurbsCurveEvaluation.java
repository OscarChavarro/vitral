package vsdk.toolkit.environment.geometry.curve.nurbs;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveKnotModification;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveParametricTolerance;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numerics.PeriodicParameter;

/**
 * Answers questions about a NURBS curve from its data: points, derivatives and continuity. It does not change the data.
 *
 * The functions named `local` use the polynomial of the interval between two given knots, also at its ends and outside
 * of it: at a knot, the derivatives of each side can be different.
 */
public class _NurbsCurveEvaluation
{
    public static Vector3Dd evaluatePoint(_NurbsCurveData curve, double parameter)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateSpan(basis, locatedParameter);
        return BSplineCurveAlgorithms.computePoint(locatedParameter[0], span, basis.getDegree(), basis.isPeriodic(),
            curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms.noMultiplicities());
    }

    public static DifferentiableCurve.ValuesUpToFirstDerivative evaluateUpToFirstDerivative(_NurbsCurveData curve,
        double parameter)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateSpan(basis, locatedParameter);
        DifferentiableCurve.ValuesUpToFirstDerivative result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToFirstDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        return result;
    }

    public static DifferentiableCurve.ValuesUpToSecondDerivative evaluateUpToSecondDerivative(_NurbsCurveData curve,
        double parameter)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateSpan(basis, locatedParameter);
        DifferentiableCurve.ValuesUpToSecondDerivative result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToSecondDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        result.setSecondDerivative(values[2]);
        return result;
    }

    public static DifferentiableCurve.ValuesUpToThirdDerivative evaluateUpToThirdDerivative(_NurbsCurveData curve,
        double parameter)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateSpan(basis, locatedParameter);
        DifferentiableCurve.ValuesUpToThirdDerivative result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToThirdDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        result.setSecondDerivative(values[2]);
        result.setThirdDerivative(values[3]);
        return result;
    }

    /** Derivative of order n, that is 1 or more. */
    public static Vector3Dd evaluateDerivative(_NurbsCurveData curve, double parameter, int derivativeOrder)
    {
        BSplineBasis basis = curve.getBasis();
        return BSplineCurveAlgorithms.computeDerivative(parameter, derivativeOrder, 0, basis.getDegree(),
            basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities());
    }

    public static Vector3Dd evaluateLocalPoint(_NurbsCurveData curve, double parameter, int firstKnot, int lastKnot)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        return BSplineCurveAlgorithms.computePoint(locatedParameter[0], span, basis.getDegree(), basis.isPeriodic(),
            curve.getPoles(), curve.getWeights(), basis.getKnots(), basis.getMultiplicities());
    }

    public static DifferentiableCurve.ValuesUpToFirstDerivative evaluateLocalUpToFirstDerivative(_NurbsCurveData curve,
        double parameter, int firstKnot, int lastKnot)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        DifferentiableCurve.ValuesUpToFirstDerivative result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToFirstDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getKnots(),
            basis.getMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        return result;
    }

    public static DifferentiableCurve.ValuesUpToSecondDerivative evaluateLocalUpToSecondDerivative(
        _NurbsCurveData curve, double parameter, int firstKnot, int lastKnot)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        DifferentiableCurve.ValuesUpToSecondDerivative result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToSecondDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getKnots(),
            basis.getMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        result.setSecondDerivative(values[2]);
        return result;
    }

    public static DifferentiableCurve.ValuesUpToThirdDerivative evaluateLocalUpToThirdDerivative(_NurbsCurveData curve,
        double parameter, int firstKnot, int lastKnot)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        DifferentiableCurve.ValuesUpToThirdDerivative result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        Vector3Dd[] values = BSplineCurveAlgorithms.computeUpToThirdDerivative(locatedParameter[0], span,
            basis.getDegree(), basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getKnots(),
            basis.getMultiplicities());
        result.setPoint(values[0]);
        result.setFirstDerivative(values[1]);
        result.setSecondDerivative(values[2]);
        result.setThirdDerivative(values[3]);
        return result;
    }

    public static Vector3Dd evaluateLocalDerivative(_NurbsCurveData curve, double parameter, int firstKnot,
        int lastKnot, int derivativeOrder)
    {
        double[] locatedParameter = {parameter};
        BSplineBasis basis = curve.getBasis();
        int span = locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        return BSplineCurveAlgorithms.computeDerivative(locatedParameter[0], derivativeOrder, span, basis.getDegree(),
            basis.isPeriodic(), curve.getPoles(), curve.getWeights(), basis.getKnots(), basis.getMultiplicities());
    }

    /**
     * Tells if the direction of the tangent changes less than an angle at the knots between two parameters. The
     * interval of a periodic curve can cross its origin.
     */
    public static boolean isTangentContinuous(_NurbsCurveData curve, double firstParameter, double lastParameter,
        double angularTolerance)
    {
        BSplineBasis basis = curve.getBasis();
        if (basis.hasContinuityOrder(1)) {
            return true;
        }

        double domainFirst = basis.getFirstParameter();
        double domainLast = basis.getLastParameter();
        boolean periodic = basis.isPeriodic();
        boolean wholePeriod = periodic && isDifferenceNotLess(lastParameter, firstParameter, domainLast,
            domainFirst);
        double normalizedFirstParameter = periodic ? PeriodicParameter.getInPeriod(firstParameter, domainFirst,
            domainLast) : firstParameter;
        double normalizedLastParameter = periodic ? PeriodicParameter.getInPeriod(lastParameter, domainFirst,
            domainLast) : lastParameter;
        boolean wrapped = periodic && normalizedFirstParameter > normalizedLastParameter;
        int firstKnot = basis.getFirstKnotIndex();
        int lastKnot = basis.getLastKnotIndex();

        for (int knotIndex = firstKnot + 1; knotIndex <= lastKnot - 1; knotIndex++) {
            double knot = basis.getKnots().getValue(knotIndex);

            // A translated periodic interval covers one arc or both sides of the seam.
            if (!wholePeriod && (wrapped ? (knot < normalizedFirstParameter && knot > normalizedLastParameter)
                : (knot < normalizedFirstParameter || knot > normalizedLastParameter))) {
                continue;
            }
            if (basis.getMultiplicities().getValue(knotIndex) >= basis.getDegree() &&
                isTangentBreak(evaluateLocalUpToFirstDerivative(curve, knot, knotIndex - 1,
                knotIndex).getFirstDerivative(), evaluateLocalUpToFirstDerivative(curve, knot, knotIndex,
                knotIndex + 1).getFirstDerivative(), angularTolerance)) {
                return false;
            }
        }

        if (!periodic || (!wholePeriod && !wrapped && normalizedFirstParameter != domainFirst &&
            normalizedLastParameter != domainFirst && normalizedFirstParameter != domainLast &&
            normalizedLastParameter != domainLast)) {
            return true;
        }

        // Compare the actual one-sided derivatives at the periodic seam.
        return !(isTangentBreak(evaluateLocalUpToFirstDerivative(curve, domainFirst, firstKnot,
            firstKnot + 1).getFirstDerivative(), evaluateLocalUpToFirstDerivative(curve, domainLast, lastKnot - 1,
            lastKnot).getFirstDerivative(), angularTolerance));
    }

    /**
     * Inverse of the maximum length of the derivative: a tolerance in the space, multiplied by it, is one in the
     * parameter.
     */
    public static double computeResolution(_NurbsCurveData curve)
    {
        BSplineBasis basis = curve.getBasis();
        RangedArray<Vector3Dd> poles = curve.getPoles();
        if (!basis.isPeriodic()) {
            return BSplineCurveParametricTolerance.computeParametricTolerance(poles, curve.getWeights(),
                poles.getLength(), basis.getFlatKnots(), basis.getDegree(), 1.);
        }

        int[] numberOfKnots = new int[1];
        int[] numberOfPoles = new int[1];
        BSplineCurveKnotModification.prepareUnperiodize(basis.getDegree(), basis.getMultiplicities(), numberOfKnots,
            numberOfPoles);
        RangedArray<Vector3Dd> newPoles = RangedArray.filled(1, numberOfPoles[0], new Vector3Dd());
        RangedArrayOfDoubles newWeights = new RangedArrayOfDoubles(1, numberOfPoles[0]);
        for (int poleIndex = 1; poleIndex <= numberOfPoles[0]; poleIndex++) {
            int sourcePoleIndex = (poleIndex - 1) % poles.getLength() + 1;
            newPoles.setValue(poleIndex, poles.getValue(sourcePoleIndex));
            newWeights.setValue(poleIndex, curve.getWeightsArray().getValue(sourcePoleIndex));
        }
        return BSplineCurveParametricTolerance.computeParametricTolerance(newPoles, curve.isRational()
            ? newWeights : BSplineCurveAlgorithms.noWeights(), newPoles.getLength(), basis.getFlatKnots(),
            basis.getDegree(), 1.);
    }

    /** Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. */
    private static int locateSpan(BSplineBasis basis, double[] parameter)
    {
        int[] span = {0};
        double original = parameter[0];
        parameter[0] = basis.normalizeParameter(parameter[0]);
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(), original, basis.isPeriodic(), span, parameter);
        return span[0];
    }

    /** Index of the knot, between the two given ones, where the interval of the parameter starts. */
    private static int locateLocalSpan(BSplineBasis basis, double[] parameter, int firstKnot, int lastKnot)
    {
        if (firstKnot == lastKnot) {
            throw new InvalidBSplineException("_NurbsCurveEvaluation: the interval of knots is empty");
        }
        int[] span = {0};
        double original = parameter[0];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), basis.getKnots(), basis.getMultiplicities(), original,
            basis.isPeriodic(), firstKnot, lastKnot, span, parameter);
        return span[0];
    }

    /**
     * Tells if a vector has no direction, or both have different ones. It is false when they have coordinates that are
     * not numbers.
     */
    private static boolean isTangentBreak(Vector3Dd firstTangent, Vector3Dd secondTangent, double angularTolerance)
    {
        return firstTangent.lengthSquared() <= NurbsTolerances.RESOLUTION ||
            secondTangent.lengthSquared() <= NurbsTolerances.RESOLUTION ||
            Math.abs(firstTangent.angle(secondTangent)) > angularTolerance;
    }

    /** Tells if the exact value of (last - first) is not less than the one of (otherLast - otherFirst). */
    private static boolean isDifferenceNotLess(double last, double first, double otherLast, double otherFirst)
    {
        double difference = last - first;
        double otherDifference = otherLast - otherFirst;
        if (difference == otherDifference) {
            return getSubtractionError(last, first, difference) >=
                getSubtractionError(otherLast, otherFirst, otherDifference);
        }
        return difference > otherDifference;
    }

    /** What has to be added to the rounded difference to have the exact one. */
    private static double getSubtractionError(double minuend, double subtrahend, double difference)
    {
        double roundedSubtrahend = minuend - difference;
        double roundedMinuend = difference + roundedSubtrahend;
        return (minuend - roundedMinuend) + (roundedSubtrahend - subtrahend);
    }
}
