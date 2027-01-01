package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.NoSuchElementException;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveDeformation;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveDegreeElevation;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveKnotModification;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

/**
 * Changes the data of a NURBS curve: other knots, other degree, another origin or a part of the curve, without changing
 * the shape of what remains; and moves poles so that the curve goes through a point.
 *
 * The functions that can leave the curve as it was return false in that case.
 */
public class _NurbsCurveModification
{
    /** Throws InvalidBSplineException if the degree is lower than the one of the curve, or too high. */
    public static boolean increaseDegree(_NurbsCurveData curve, int degree)
    {
        BSplineBasis basis = curve.getBasis();
        int oldDegree = basis.getDegree();
        if (degree == oldDegree) {
            return false;
        }
        if (degree < oldDegree || degree > BSplineCurveAlgorithms.getMaximumDegree()) {
            throw new InvalidBSplineException("BSpline curve: IncreaseDegree: bad degree value");
        }

        int numberOfPoles = curve.getNumberOfPoles() + (degree - oldDegree) * (basis.getLastKnotIndex() -
            basis.getFirstKnotIndex());
        int numberOfKnots = BSplineCurveDegreeElevation.increaseDegreeCountKnots(oldDegree, degree, basis.isPeriodic(),
            basis.getMultiplicities());
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        BSplineCurveDegreeElevation.increaseDegree(oldDegree, degree, basis.isPeriodic(), curve.getPoles(),
            curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), poles, weightsArgument(curve, weights),
            knots, multiplicities);

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, degree, basis.isPeriodic());
        return true;
    }

    /**
     * Inserts knots, or increases the multiplicity of the ones that the curve has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the
     *   final ones
     */
    public static boolean insertKnots(_NurbsCurveData curve, RangedArrayOfDoubles newKnots,
        RangedArrayOfInts newMultiplicities, double tolerance, boolean addMultiplicities)
    {
        BSplineBasis basis = curve.getBasis();
        int[] numberOfPoles = new int[1];
        int[] numberOfKnots = new int[1];
        if (!(BSplineCurveKnotModification.prepareInsertKnots(basis.getDegree(), basis.isPeriodic(), basis.getKnots(),
            basis.getMultiplicities(), newKnots, newMultiplicities, numberOfPoles, numberOfKnots, tolerance,
            addMultiplicities))) {
            throw new InvalidBSplineException("NurbsCurve::insertKnots");
        }
        if (numberOfPoles[0] == curve.getNumberOfPoles()) {
            return false;
        }

        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles[0], new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles[0]);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);
        BSplineCurveKnotModification.insertKnots(basis.getDegree(), basis.isPeriodic(), curve.getPoles(),
            curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), newKnots, newMultiplicities, poles,
            weightsArgument(curve, weights), knots, multiplicities, tolerance, addMultiplicities);

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        return true;
    }

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the curve moves less than the tolerance.
     * @param changed tells if the curve is another one
     * @return false if it was not possible
     */
    public static boolean removeKnot(_NurbsCurveData curve, int knotIndex, int multiplicity, double tolerance,
        boolean[] changed)
    {
        changed[0] = false;
        if (multiplicity < 0) {
            return true;
        }

        BSplineBasis basis = curve.getBasis();
        int firstKnot = basis.getFirstKnotIndex();
        int lastKnot = basis.getLastKnotIndex();
        if (basis.isPeriodic() ? (knotIndex < firstKnot || knotIndex > lastKnot) : (knotIndex <= firstKnot ||
            knotIndex >= lastKnot)) {
            throw new IndexOutOfBoundsException("BSpline curve: RemoveKnot: index out of range");
        }

        int numberOfRemovals = basis.getMultiplicities().getValue(knotIndex) - multiplicity;
        if (numberOfRemovals <= 0) {
            return true;
        }

        int numberOfPoles = curve.getNumberOfPoles() - numberOfRemovals;
        int numberOfKnots = basis.getKnots().getLength() - (multiplicity == 0 ? 1 : 0);
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        if (!(BSplineCurveKnotModification.removeKnot(knotIndex, multiplicity, basis.getDegree(), basis.isPeriodic(),
            curve.getPoles(), curve.getWeights(), basis.getKnots(), basis.getMultiplicities(), poles,
            weightsArgument(curve, weights), knots, multiplicities, tolerance))) {
            return false;
        }

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        changed[0] = true;
        return true;
    }

    public static void reverse(_NurbsCurveData curve)
    {
        BSplineBasis basis = curve.getBasis();
        int lastPole = basis.isPeriodic() ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1
            : curve.getPoles().getUpper();
        RangedArray<Vector3Dd> poles = new RangedArray<>(curve.getPoles());
        BSplineCurveAlgorithms.reverse(poles, lastPole);
        RangedArrayOfDoubles weights = new RangedArrayOfDoubles();
        if (curve.isRational()) {
            weights.assign(curve.getWeightsArray());
            BSplineCurveAlgorithms.reverse(weights, lastPole);
        }
        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().reverse();
    }

    /** Leaves only the part of the curve between two parameters, not periodic. */
    public static void segment(_NurbsCurveData curve, double firstParameter, double lastParameter, double tolerance)
    {
        if (lastParameter < firstParameter) {
            throw new InvalidNurbsSegmentException("NurbsCurve::segment");
        }

        BSplineBasis basis = curve.getBasis();
        int degree = basis.getDegree();
        boolean wasPeriodic = basis.isPeriodic();

        // define param distance to keep (eap, Apr 18 2002, occ311)
        double length = 0;
        if (wasPeriodic) {
            double period = basis.getLastParameter() - basis.getFirstParameter();
            length = lastParameter - firstParameter;
            if (length - period > NurbsTolerances.PARAMETRIC_CONFUSION) {
                throw new InvalidNurbsSegmentException("NurbsCurve::segment");
            }
            length = Math.min(length, period);
        }

        double newFirstParameter = normalize(basis, firstParameter);
        double originalNewLastParameter = normalize(basis, lastParameter);
        double newLastParameter = originalNewLastParameter;

        RangedArrayOfDoubles endParameters = new RangedArrayOfDoubles(1, 2);
        endParameters.setValue(1, Math.min(newFirstParameter, newLastParameter));
        endParameters.setValue(2, Math.max(newFirstParameter, newLastParameter));
        double maximumParameter = Math.max(Math.max(Math.abs(newFirstParameter), Math.abs(newLastParameter)),
            Math.max(Math.abs(basis.getFirstParameter()), Math.abs(basis.getLastParameter())));
        double knotTolerance = Math.max(Math.ulp(maximumParameter), tolerance);
        if (!wasPeriodic && Math.abs(basis.getKnots().getLast() - newFirstParameter) <= knotTolerance) {
            throw new InvalidNurbsSegmentException("NurbsCurve::segment: it starts at the end of the curve");
        }
        insertKnots(curve, endParameters, RangedArrayOfInts.filled(1, 2, degree), knotTolerance, false);

        if (wasPeriodic) {
            // set the origin at newFirstParameter
            setOrigin(curve, findKnot(basis, firstParameter, knotTolerance));
            if (Math.abs(basis.getLastParameter() - newFirstParameter) <= knotTolerance) {
                // the same point at the end of the period
                newFirstParameter = basis.getFirstParameter();
            }
            setNotPeriodic(curve);
            newLastParameter = newFirstParameter + length;
        }

        int firstKnot = findKnot(basis, newFirstParameter, knotTolerance);
        int lastKnot = findKnot(basis, newLastParameter, knotTolerance, firstKnot);
        completeMultiplicity(curve, firstKnot);
        completeMultiplicity(curve, lastKnot);

        // The knots of a periodic curve return to the period of firstParameter
        double shift = length > 0 ? newFirstParameter - firstParameter : length;
        int numberOfKnots = lastKnot - firstKnot + 1;
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        for (int knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
            knots.setValue(knotIndex, basis.getKnots().getValue(firstKnot + knotIndex - 1) - shift);
            multiplicities.setValue(knotIndex, basis.getMultiplicities().getValue(firstKnot + knotIndex - 1));
        }
        multiplicities.setValue(1, degree + 1);
        multiplicities.setValue(numberOfKnots, degree + 1);
        if (wasPeriodic) {
            knots.setValue(1, firstParameter);
            if (originalNewLastParameter < lastParameter) {
                knots.setValue(numberOfKnots, firstParameter + length);
            }
        }

        int firstPole = BSplineKnotAlgorithms.getPoleIndex(degree, firstKnot, basis.isPeriodic(),
            basis.getMultiplicities()) + 1;
        int lastPole = Math.min(BSplineKnotAlgorithms.getPoleIndex(degree, lastKnot, basis.isPeriodic(),
            basis.getMultiplicities()) + 1, curve.getNumberOfPoles());
        int numberOfPoles = lastPole - firstPole + 1;
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles);
        for (int poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            poles.setValue(poleIndex, curve.getPoles().getValue(firstPole + poleIndex - 1));
            if (curve.isRational()) {
                weights.setValue(poleIndex, curve.getWeightsArray().getValue(firstPole + poleIndex - 1));
            }
        }

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, degree, basis.isPeriodic());
    }

    public static void setPeriodic(_NurbsCurveData curve)
    {
        curve.getBasis().makePeriodic();
        int numberOfPoles = curve.getBasis().getNumberOfFunctions();
        RangedArray<Vector3Dd> poles = new RangedArray<>(curve.getPoles());
        poles.resize(1, numberOfPoles, true);
        RangedArrayOfDoubles weights = new RangedArrayOfDoubles();
        if (curve.isRational()) {
            weights.assign(curve.getWeightsArray());
            weights.resize(1, numberOfPoles, true);
        }
        curve.setPolesAndWeights(poles, weights);
    }

    public static boolean setNotPeriodic(_NurbsCurveData curve)
    {
        BSplineBasis basis = curve.getBasis();
        if (!basis.isPeriodic()) {
            return false;
        }

        int[] numberOfKnots = new int[1];
        int[] numberOfPoles = new int[1];
        BSplineCurveKnotModification.prepareUnperiodize(basis.getDegree(), basis.getMultiplicities(), numberOfKnots,
            numberOfPoles);
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles[0], new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles[0]);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);
        BSplineCurveKnotModification.unperiodize(basis.getDegree(), basis.getMultiplicities(), basis.getKnots(),
            curve.getPoles(), curve.getWeights(), multiplicities, knots, poles, weightsArgument(curve, weights));

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), false);
        return true;
    }

    /** Makes a periodic curve start at another one of its knots. */
    public static void setOrigin(_NurbsCurveData curve, int knotIndex)
    {
        int firstPole = curve.getBasis().moveOrigin(knotIndex);
        int numberOfPoles = curve.getNumberOfPoles();
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        RangedArrayOfDoubles weights = weightsFor(curve, numberOfPoles);
        for (int newPoleIndex = 1; newPoleIndex <= numberOfPoles; newPoleIndex++) {
            int poleIndex = (firstPole + newPoleIndex - 2) % numberOfPoles + 1;
            poles.setValue(newPoleIndex, curve.getPoles().getValue(poleIndex));
            if (curve.isRational()) {
                weights.setValue(newPoleIndex, curve.getWeightsArray().getValue(poleIndex));
            }
        }
        curve.setPolesAndWeights(poles, weights);
    }

    /** Makes a periodic curve start at a parameter, where it inserts a knot if there is none within the tolerance. */
    public static boolean setOrigin(_NurbsCurveData curve, double parameter, double tolerance)
    {
        BSplineBasis basis = curve.getBasis();
        if (!basis.isPeriodic()) {
            throw new NoSuchElementException("NurbsCurve::setOrigin");
        }

        double firstParameter = basis.getFirstParameter();
        double lastParameter = basis.getLastParameter();
        double period = lastParameter - firstParameter;
        double parameterInPeriod = parameter;
        while (tolerance < (firstParameter - parameterInPeriod)) {
            parameterInPeriod += period;
        }
        while (tolerance > (lastParameter - parameterInPeriod)) {
            parameterInPeriod -= period;
        }

        boolean changed = false;
        if (Math.abs(parameter - parameterInPeriod) > tolerance) {
            // Reparametrize the curve
            double delta = parameter - parameterInPeriod;
            firstParameter += delta;
            lastParameter += delta;
            curve.getBasis().translate(delta);
            changed = true;
        }
        // For periodic curve, first and last represent the same point
        if (Math.abs(parameter - firstParameter) < tolerance || Math.abs(parameter - lastParameter) < tolerance) {
            return changed;
        }

        int nearestKnot = 0;
        double nearestDistance = Double.MAX_VALUE;
        for (int knotIndex = 1; knotIndex <= basis.getKnots().getLength(); knotIndex++) {
            double knotDistance = basis.getKnots().getValue(knotIndex) - parameter;
            if (Math.abs(knotDistance) < Math.abs(nearestDistance)) {
                nearestKnot = knotIndex;
                nearestDistance = knotDistance;
            }
        }
        if (Math.abs(nearestDistance) > tolerance) {
            insertKnots(curve, RangedArrayOfDoubles.filled(1, 1, parameter), RangedArrayOfInts.filled(1, 1, 1), 0.0,
                true);
            if (nearestDistance < 0.) {
                nearestKnot++;
            }
        }
        setOrigin(curve, nearestKnot);
        return true;
    }

    /**
     * Moves the point at u by a displacement, changing only the poles between two of them. The indices of the first and
     * the last poles that change are 0 if it was not possible.
     */
    public static boolean movePoint(_NurbsCurveData curve, double parameter, Vector3Dd displacement, int firstPole,
        int lastPole, int[] firstModifiedPole, int[] lastModifiedPole)
    {
        int numberOfPoles = curve.getNumberOfPoles();
        if (firstPole < 1 || firstPole > numberOfPoles || lastPole < 1 || lastPole > numberOfPoles ||
            firstPole > lastPole) {
            throw new IndexOutOfBoundsException("BSpline curve: MovePoint: Index and #pole mismatch");
        }
        BSplineBasis basis = curve.getBasis();
        double normalizedParameter = parameter;
        normalizedParameter = basis.normalizeParameter(normalizedParameter);
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        BSplineCurveDeformation.movePoint(normalizedParameter, displacement, firstPole, lastPole, basis.getDegree(),
            curve.getPoles(), curve.getWeights(), basis.getFlatKnots(), firstModifiedPole, lastModifiedPole, poles);
        if (firstModifiedPole[0] == 0) {
            return false;
        }
        curve.setPoles(poles);
        return true;
    }

    /**
     * Moves the point at u by a displacement, and changes the derivative there. The conditions are the number of
     * derivatives that do not change at each end, from -1.
     */
    public static boolean movePointAndTangent(_NurbsCurveData curve, double parameter, Vector3Dd displacement,
        Vector3Dd derivativeChange, double tolerance, int startingCondition, int endingCondition, int[] errorStatus)
    {
        BSplineBasis basis = curve.getBasis();
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, curve.getNumberOfPoles(), new Vector3Dd());
        errorStatus[0] = BSplineCurveDeformation.movePointAndTangent(parameter, displacement, derivativeChange,
            tolerance, basis.getDegree(), startingCondition, endingCondition, curve.getPoles(), curve.getWeights(),
            basis.getFlatKnots(), poles);
        if (errorStatus[0] != 0) {
            return false;
        }
        curve.setPoles(poles);
        return true;
    }

    /** Array for the weights of the poles that an algorithm computes; empty if the curve is not rational. */
    private static RangedArrayOfDoubles weightsFor(_NurbsCurveData curve, int numberOfPoles)
    {
        return curve.isRational() ? new RangedArrayOfDoubles(1, numberOfPoles) : new RangedArrayOfDoubles();
    }

    /** The argument of the algorithms for an array made by weightsFor. */
    private static RangedArrayOfDoubles weightsArgument(_NurbsCurveData curve, RangedArrayOfDoubles weights)
    {
        return curve.isRational() ? weights : BSplineCurveAlgorithms.noWeights();
    }

    /**
     * Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is
     * always after the taken one.
     */
    private static int findKnot(BSplineBasis basis, double parameter, double tolerance, int takenKnot)
    {
        RangedArrayOfDoubles knots = basis.getKnots();
        int[] knotIndex = {0};
        double[] newParameter = new double[1];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
            basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
        return Math.max(Math.abs(knots.getValue(knotIndex[0] + 1) - newParameter[0]) <= tolerance ? knotIndex[0] + 1
            : knotIndex[0], takenKnot + 1);
    }

    private static int findKnot(BSplineBasis basis, double parameter, double tolerance)
    {
        return findKnot(basis, parameter, tolerance, -1);
    }

    /** The parameter inside of the domain, or at the knot that it touches. */
    private static double normalize(BSplineBasis basis, double parameter)
    {
        RangedArrayOfDoubles knots = basis.getKnots();
        int[] knotIndex = {0};
        double[] newParameter = new double[1];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
            basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
        return newParameter[0];
    }

    /** Makes the multiplicity of a knot equal to the degree, if it is lower. */
    private static void completeMultiplicity(_NurbsCurveData curve, int knotIndex)
    {
        BSplineBasis basis = curve.getBasis();
        int missing = basis.getDegree() - basis.getMultiplicities().getValue(knotIndex);
        if (missing > 0) {
            insertKnots(curve, RangedArrayOfDoubles.filled(1, 1, basis.getKnots().getValue(knotIndex)),
                RangedArrayOfInts.filled(1, 1, missing), Math.ulp(1.), true);
        }
    }
}
