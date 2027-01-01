package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import java.io.Serial;
import java.io.Serializable;
import java.util.NoSuchElementException;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

/**
 * The B-spline functions Ni of one parameter, without any geometry: the degree and the knots define them.
 *
 * Each Ni is a polynomial by pieces, that changes of piece at the knots, and is not zero only in degree + 1 intervals
 * between knots. At each parameter all of them add 1. A curve is the sum of its poles, each one multiplied by its
 * function; a surface has one basis for each parameter.
 *
 * The data are the degree, the different knots with their multiplicities, and if the functions are periodic. The other
 * attributes are computed from them: the flat knots (each knot repeated as many times as its multiplicity), their
 * distribution, and the continuity at the knots. All the arrays start at 1, except the flat knots when they are the
 * knots.
 */
public class BSplineBasis implements Serializable
{
    @Serial private static final long serialVersionUID = 20270101L;

    private RangedArrayOfDoubles knots = new RangedArrayOfDoubles();
    private RangedArrayOfInts multiplicities = new RangedArrayOfInts();
    private RangedArrayOfDoubles flatKnots = new RangedArrayOfDoubles();
    private int degree = 0;
    private boolean periodic = false;
    private BSplineKnotDistribution knotDistribution = BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM;
    private ContinuityOrder continuity = ContinuityOrder.CONTINUITY_C0;

    private void update()
    {
        int[] maximumMultiplicity = {0};
        BSplineKnotDistribution[] distribution = new BSplineKnotDistribution[1];
        BSplineKnotAlgorithms.analyzeKnots(degree, periodic, knots, multiplicities, distribution, maximumMultiplicity);
        knotDistribution = distribution[0];

        if (knotDistribution == BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM && !periodic) {
            flatKnots.resize(knots.getLower(), knots.getUpper(), false);
            flatKnots.assign(knots);
        } else {
            flatKnots.resize(1, BSplineKnotAlgorithms.getKnotSequenceLength(multiplicities, degree, periodic), false);
            BSplineKnotAlgorithms.computeKnotSequence(knots, multiplicities, degree, periodic, flatKnots);
        }

        if (maximumMultiplicity[0] == 0) {
            continuity = ContinuityOrder.CONTINUITY_CN;
            return;
        }
        switch (degree - maximumMultiplicity[0]) {
            case 0:
                continuity = ContinuityOrder.CONTINUITY_C0;
                break;
            case 1:
                continuity = ContinuityOrder.CONTINUITY_C1;
                break;
            case 2:
                continuity = ContinuityOrder.CONTINUITY_C2;
                break;
            default:
                continuity = ContinuityOrder.CONTINUITY_C3;
                break;
        }
    }

    public BSplineBasis()
    {
    }

    /** Copies the arrays. Throws InvalidBSplineException if they do not define a basis. */
    public BSplineBasis(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree, boolean periodic)
    {
        this.degree = degree;
        this.periodic = periodic;
        validate(knots, multiplicities, degree);
        if (BSplineKnotAlgorithms.getNumberOfPoles(degree, periodic, multiplicities) == 0) {
            throw new InvalidBSplineException("BSplineBasis: the multiplicities do not define functions");
        }

        this.knots.resize(1, knots.getLength(), false);
        this.knots.copyValues(knots);

        this.multiplicities.resize(1, multiplicities.getLength(), false);
        this.multiplicities.copyValues(multiplicities);

        update();
    }

    public BSplineBasis(BSplineBasis other)
    {
        knots = new RangedArrayOfDoubles(other.knots);
        multiplicities = new RangedArrayOfInts(other.multiplicities);
        flatKnots = new RangedArrayOfDoubles(other.flatKnots);
        degree = other.degree;
        periodic = other.periodic;
        knotDistribution = other.knotDistribution;
        continuity = other.continuity;
    }

    /** Throws InvalidBSplineException if the arrays do not define a basis. */
    public static void validate(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree)
    {
        if (degree < 1 || degree > PolynomialAlgorithms.MAXIMUM_DEGREE) {
            throw new InvalidBSplineException("BSplineBasis: invalid degree");
        }
        if (knots.getLength() != multiplicities.getLength()) {
            throw new InvalidBSplineException("BSplineBasis: Knot and Mult array size mismatch");
        }
        for (int knotIndex = knots.getLower(); knotIndex < knots.getUpper(); knotIndex++) {
            if (knots.getValue(knotIndex + 1) - knots.getValue(knotIndex) <= Math.ulp(Math.abs(
                knots.getValue(knotIndex)))) {
                throw new InvalidBSplineException("BSplineBasis: Knots interval values too close");
            }
        }
    }

    /** Takes the arrays, that start at 1, without validation. */
    public void assign(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree, boolean periodic)
    {
        this.knots.move(knots);
        this.multiplicities.move(multiplicities);
        this.degree = degree;
        this.periodic = periodic;
        update();
    }

    public int getDegree()
    {
        return degree;
    }

    public boolean isPeriodic()
    {
        return periodic;
    }

    public RangedArrayOfDoubles getKnots()
    {
        return knots;
    }

    public RangedArrayOfInts getMultiplicities()
    {
        return multiplicities;
    }

    public RangedArrayOfDoubles getFlatKnots()
    {
        return flatKnots;
    }

    public BSplineKnotDistribution getKnotDistribution()
    {
        return knotDistribution;
    }

    public ContinuityOrder getContinuity()
    {
        return continuity;
    }

    public double getFirstParameter()
    {
        return flatKnots.getValue(degree + 1);
    }

    public double getLastParameter()
    {
        return flatKnots.getValue(flatKnots.getUpper() - degree);
    }

    /** Number of functions, that is the number of poles that a curve with this basis has. */
    public int getNumberOfFunctions()
    {
        return BSplineKnotAlgorithms.getNumberOfPoles(degree, periodic, multiplicities);
    }

    /** Index of the knot where the domain starts. */
    public int getFirstKnotIndex()
    {
        return periodic ? 1 : BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
    }

    /** Index of the knot where the domain ends. */
    public int getLastKnotIndex()
    {
        return periodic ? knots.getLength() : BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
    }

    /** Tells if all the functions have a continuous derivative of order n. */
    public boolean hasContinuityOrder(int order)
    {
        if (order < 0) {
            throw new IllegalArgumentException("BSplineBasis::hasContinuityOrder");
        }

        switch (continuity) {
            case CONTINUITY_CN:
                return true;
            case CONTINUITY_C0:
            case CONTINUITY_G1:
                return order <= 0;
            case CONTINUITY_C1:
            case CONTINUITY_G2:
                return order <= 1;
            case CONTINUITY_C2:
                return order <= 2;
            case CONTINUITY_C3:
                return order <= 3 || order <= degree - BSplineKnotAlgorithms.getMaximumKnotMultiplicity(multiplicities,
                    multiplicities.getLower() + 1, multiplicities.getUpper() - 1);
            default:
                return false;
        }
    }

    /**
     * Adds to the parameter the periods that take it inside of the domain; nothing if the functions are not periodic.
     */
    public double normalizeParameter(double parameter)
    {
        if (!periodic) {
            return parameter;
        }

        double firstParameter = getFirstParameter();
        double lastParameter = getLastParameter();

        // If the parameter is already within the valid range, no adjustment is needed.
        // Note: Strictly speaking, the parameter should be within [first, last), since for
        // periodic curves first and last parameters represent the same point.
        // However, we allow the case parameter == last to be valid as well just because
        // there is already a lot of code that relies on this particular behavior.
        if (parameter >= firstParameter && parameter <= lastParameter) {
            return parameter;
        }

        double period = lastParameter - firstParameter;

        // Shift by the exact number of full periods in one step - O(1) regardless of distance.
        double numberOfPeriods = Math.floor((parameter - firstParameter) / period);
        if (numberOfPeriods != 0.0) {
            parameter -= numberOfPeriods * period;
        }

        // One-step correction for floating-point residual overshoot after the bulk shift.
        if (parameter > lastParameter) {
            double shiftedParameter = parameter - period;
            parameter = shiftedParameter == parameter ? Math.nextAfter(shiftedParameter, firstParameter)
                : shiftedParameter;
        } else if (parameter < firstParameter) {
            double shiftedParameter = parameter + period;
            parameter = shiftedParameter == parameter ? Math.nextAfter(shiftedParameter, lastParameter)
                : shiftedParameter;
        }
        return parameter;
    }

    /**
     * Finds the knots around a parameter, that is already inside of the domain: knots(first) <= u <= knots(last). They
     * are the same one when u is that knot, within the tolerance. Outside of the knots, first is 0 or last is their
     * number plus 1.
     * @param withRepetition the indices are the ones of the flat knots
     */
    public void locate(double parameter, double tolerance, int[] firstIndex, int[] lastIndex, boolean withRepetition)
    {
        RangedArrayOfDoubles locatedKnots = withRepetition ? flatKnots : knots;
        double firstValue = locatedKnots.getValue(1);
        double lastValue = locatedKnots.getValue(locatedKnots.getLength());
        double positiveTolerance = Math.abs(tolerance);

        if (Math.abs(parameter - firstValue) <= positiveTolerance) {
            firstIndex[0] = lastIndex[0] = 1;
        } else if (Math.abs(parameter - lastValue) <= positiveTolerance) {
            firstIndex[0] = lastIndex[0] = locatedKnots.getLength();
        } else if (parameter < firstValue) {
            lastIndex[0] = 1;
            firstIndex[0] = 0;
        } else if (parameter > lastValue) {
            firstIndex[0] = locatedKnots.getLength();
            lastIndex[0] = firstIndex[0] + 1;
        } else {
            firstIndex[0] = 1;
            firstIndex[0] = BSplineKnotAlgorithms.findPosition(locatedKnots, parameter, firstIndex[0]);
            firstIndex[0] = Math.max(Math.min(firstIndex[0], locatedKnots.getUpper()), locatedKnots.getLower());
            while (firstIndex[0] + 1 <= locatedKnots.getUpper() &&
                Math.abs(locatedKnots.getValue(firstIndex[0] + 1) - parameter) <= positiveTolerance) {
                firstIndex[0]++;
            }
            lastIndex[0] = Math.abs(locatedKnots.getValue(firstIndex[0]) - parameter) <= positiveTolerance
                ? firstIndex[0] : firstIndex[0] + 1;
        }
    }

    /**
     * Changes the value of a knot, that has to stay between its neighbours; otherwise throws InvalidBSplineException.
     * @return false if it had that value already
     */
    public boolean setKnot(int index, double value)
    {
        int numberOfKnots = knots.getLength();
        if (index < 1 || index > numberOfKnots) {
            throw new IndexOutOfBoundsException("BSplineBasis::setKnot: Index and #knots mismatch");
        }
        double epsilon = Math.abs(Math.ulp(value));
        if ((index > 1 && value <= knots.getValue(index - 1) + epsilon) || (index < numberOfKnots &&
            value >= knots.getValue(index + 1) - epsilon)) {
            throw new InvalidBSplineException("BSplineBasis::setKnot: K out of range");
        }
        if (value == knots.getValue(index)) {
            return false;
        }
        knots.setValue(index, value);
        update();
        return true;
    }

    /** Changes the values of all the knots. Throws InvalidBSplineException if they are too close. */
    public void setKnots(RangedArrayOfDoubles value)
    {
        validate(value, multiplicities, degree);
        knots.copyValues(value);
        update();
    }

    /**
     * Changes the values of the knots that are in the range of the array. Throws InvalidBSplineException if they do not
     * increase.
     */
    public void setKnotRange(RangedArrayOfDoubles value)
    {
        int lower = value.getLower();
        int upper = value.getUpper();
        if (lower < 1 || lower > knots.getLength() || upper < 1 || upper > knots.getLength()) {
            throw new IndexOutOfBoundsException("BSplineBasis::setKnotRange: invalid array dimension");
        }
        if (lower > 1 && value.getValue(lower) - knots.getValue(lower - 1) <= Double.MIN_NORMAL) {
            throw new InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
        }
        if (upper < knots.getLength() && knots.getValue(upper + 1) - value.getValue(upper) <= Double.MIN_NORMAL) {
            throw new InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
        }
        for (int knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
            if (value.getValue(knotIndex) - value.getValue(knotIndex - 1) <= Double.MIN_NORMAL) {
                throw new InvalidBSplineException("BSplineBasis::setKnotRange: invalid knot value");
            }
        }
        for (int knotIndex = lower; knotIndex <= upper; knotIndex++) {
            knots.setValue(knotIndex, value.getValue(knotIndex));
        }
        update();
    }

    /** Throws IndexOutOfBoundsException if one of the indices is not between getFirstKnotIndex and getLastKnotIndex. */
    public void checkKnotIndices(int firstIndex, int lastIndex)
    {
        int lower = getFirstKnotIndex();
        int upper = getLastKnotIndex();
        if (firstIndex < lower || firstIndex > upper || lastIndex < lower || lastIndex > upper) {
            throw new IndexOutOfBoundsException("BSplineBasis: index of knot out of the domain");
        }
    }

    /** Adds a value to all the knots. */
    public void translate(double delta)
    {
        for (int knotIndex = knots.getLower(); knotIndex <= knots.getUpper(); knotIndex++) {
            knots.setValue(knotIndex, knots.getValue(knotIndex) + delta);
        }
        update();
    }

    /** The function Ni takes the values of the last one minus i, from the end to the start of the domain. */
    public void reverse()
    {
        BSplineKnotAlgorithms.reverse(knots);
        BSplineKnotAlgorithms.reverse(multiplicities);
        update();
    }

    /** Makes the functions periodic; the period is the domain. The number of functions can change. */
    public void makePeriodic()
    {
        int firstKnotIndex = getFirstKnotIndex();
        int lastKnotIndex = getLastKnotIndex();
        int numberOfKnots = lastKnotIndex - firstKnotIndex + 1;

        RangedArrayOfDoubles newKnots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts newMultiplicities = new RangedArrayOfInts(1, numberOfKnots);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            newKnots.setValue(knotIndex - firstKnotIndex + 1, knots.getValue(knotIndex));
            newMultiplicities.setValue(knotIndex - firstKnotIndex + 1, multiplicities.getValue(knotIndex));
        }
        int endMultiplicity = Math.min(degree,
            Math.max(newMultiplicities.getValue(1), newMultiplicities.getValue(numberOfKnots)));
        newMultiplicities.setValue(1, endMultiplicity);
        newMultiplicities.setValue(numberOfKnots, endMultiplicity);
        if (BSplineKnotAlgorithms.getNumberOfPoles(degree, true, newMultiplicities) == 0) {
            throw new InvalidBSplineException("BSplineBasis::makePeriodic: too few knots for the degree");
        }
        assign(newKnots, newMultiplicities, degree, true);
    }

    /**
     * Makes a periodic basis start at another one of its knots.
     * @return index of the function that is now the first one
     */
    public int moveOrigin(int knotIndex)
    {
        if (!periodic) {
            throw new NoSuchElementException("BSplineBasis::moveOrigin: it is not periodic");
        }

        int firstKnotIndex = getFirstKnotIndex();
        int lastKnotIndex = getLastKnotIndex();
        if (knotIndex < firstKnotIndex || knotIndex > lastKnotIndex) {
            throw new IndexOutOfBoundsException("BSplineBasis::moveOrigin: Index out of range");
        }

        RangedArrayOfDoubles newKnots = new RangedArrayOfDoubles(1, knots.getLength());
        RangedArrayOfInts newMultiplicities = new RangedArrayOfInts(1, knots.getLength());
        double period = knots.getValue(lastKnotIndex) - knots.getValue(firstKnotIndex);
        int newKnotIndex = 1;
        for (int oldKnotIndex = knotIndex; oldKnotIndex <= lastKnotIndex; oldKnotIndex++) {
            newKnots.setValue(newKnotIndex, knots.getValue(oldKnotIndex));
            newMultiplicities.setValue(newKnotIndex, multiplicities.getValue(oldKnotIndex));
            newKnotIndex++;
        }
        int functionIndex = 1;
        for (int oldKnotIndex = firstKnotIndex + 1; oldKnotIndex <= knotIndex; oldKnotIndex++) {
            newKnots.setValue(newKnotIndex, knots.getValue(oldKnotIndex) + period);
            newMultiplicities.setValue(newKnotIndex, multiplicities.getValue(oldKnotIndex));
            functionIndex += multiplicities.getValue(oldKnotIndex);
            newKnotIndex++;
        }
        assign(newKnots, newMultiplicities, degree, periodic);
        return functionIndex;
    }
}
