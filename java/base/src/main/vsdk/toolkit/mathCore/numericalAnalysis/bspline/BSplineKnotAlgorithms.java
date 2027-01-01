package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;
import vsdk.toolkit.mathCore.numerics.PeriodicParameter;

/**
 * Algorithms over the knots of a B-spline and their multiplicities. No method needs the poles.
 *
 * They locate the span of a parameter, change between knots with multiplicities and flat knots (each knot repeated as
 * many times as its multiplicity), analyse, reparametrize, reverse and merge knots, and give the intervals of a
 * continuity. A curve and each direction of a surface use them in the same way.
 *
 * No multiplicities (BSplineKnotAlgorithms.noMultiplicities()) means that the knots are flat.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
public class BSplineKnotAlgorithms
{
    /** Flat knots for a Bezier curve of maximum 25 degree: 26 zeros and 26 ones. */
    private static final double[] BEZIER_KNOTS = createBezierKnots();

    private static double[] createBezierKnots()
    {
        double[] knots = new double[52];
        for (int index = 26; index < knots.length; index++) {
            knots[index] = 1.0;
        }
        return knots;
    }

    /**
     * This routine searches the position of the real value x
     * in the monotonically increasing set of real values array using bisection algorithm.
     *
     * If the given value is out of range or array values, algorithm returns either
     * array.getLower()-1 or array.getUpper()+1 depending on x position in the ordered set.
     *
     * This routine is used to locate a knot value in a set of knots.
     */
    public static int findPosition(RangedArrayOfDoubles array, double value, int position)
    {
        // replaced by simple dichotomy (RLE)
        if (array.getFirst() > value) {
            position = array.getLower() - 1;
            return position;
        } else if (array.getLast() < value) {
            position = array.getUpper() + 1;
            return position;
        }

        position = array.getLower();
        if (array.getLength() <= 1) {
            return position;
        }

        int upper = array.getUpper();
        while (upper - position != 1) {
            int middle = (upper + position) / 2;
            if (array.getValue(middle) < value) {
                position = middle;
            } else {
                upper = middle;
            }
        }
        return position;
    }

    /**
     * Computes the index of the knots value which gives
     * the start point of the curve.
     */
    public static int getFirstUKnotIndex(int degree, RangedArrayOfInts multiplicities)
    {
        int index = multiplicities.getLower();
        int multiplicitySum = multiplicities.getValue(index);

        while (multiplicitySum <= degree) {
            index++;
            multiplicitySum += multiplicities.getValue(index);
        }
        return index;
    }

    /**
     * Computes the index of the knots value which gives
     * the end point of the curve.
     */
    public static int getLastUKnotIndex(int degree, RangedArrayOfInts multiplicities)
    {
        int index = multiplicities.getUpper();
        int multiplicitySum = multiplicities.getValue(index);

        while (multiplicitySum <= degree) {
            index--;
            multiplicitySum += multiplicities.getValue(index);
        }
        return index;
    }

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "with repetitions"
     */
    public static void locateParameter(int degree, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        double parameter, boolean isPeriodic, int firstKnotIndex, int lastKnotIndex, int[] knotIndex,
        double[] newParameter)
    {
        double firstParameter = 0;
        double lastParameter = 1;
        if (isPeriodic) {
            firstParameter = knots.getValue(knots.getLower());
            lastParameter = knots.getValue(knots.getUpper());
        }
        locateParameter(knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex, newParameter,
            firstParameter, lastParameter);
        knotIndex[0] = locateFlatSpan(knots, Math.min(firstKnotIndex, lastKnotIndex), newParameter[0], knotIndex[0]);
    }

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "flat"
     */
    public static void locateParameter(int degree, RangedArrayOfDoubles knots, double parameter, boolean isPeriodic,
        int firstKnotIndex, int lastKnotIndex, int[] knotIndex, double[] newParameter)
    {
        if (isPeriodic) {
            locateParameter(knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex, newParameter,
                knots.getValue(knots.getLower() + degree), knots.getValue(knots.getUpper() - degree));
        } else {
            locateParameter(knots, parameter, isPeriodic, firstKnotIndex, lastKnotIndex, knotIndex, newParameter, 0.,
                1.);
        }

        knotIndex[0] = locateFlatSpan(knots, Math.min(firstKnotIndex, lastKnotIndex), newParameter[0], knotIndex[0]);
    }

    /**
     * Locates the knot span for U.
     * For nonperiodic flat knots, extrapolation uses the nearest nonempty end span.
     * @param degree B-spline degree
     * @param knots distinct knots, or the expanded knot sequence when multiplicities is null
     * @param multiplicities multiplicities of distinct knots, or null for flat knots
     * @param parameter to locate
     * @param periodic whether to normalize U into the periodic domain
     * @param knotIndex optional span hint on input and selected span on output
     * @param newParameter normalized parameter, or U for a retained hint or nonperiodic curve
     */
    public static void locateParameter(int degree, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        double parameter, boolean periodic, int[] knotIndex, double[] newParameter)
    {
        int firstIndex;
        int lastIndex;
        if (multiplicities != null) {
            if (periodic) {
                firstIndex = knots.getLower();
                lastIndex = knots.getUpper();
            } else {
                firstIndex = getFirstUKnotIndex(degree, multiplicities);
                lastIndex = getLastUKnotIndex(degree, multiplicities);
            }
        } else {
            firstIndex = knots.getLower() + degree;
            lastIndex = knots.getUpper() - degree;
        }
        // Nonperiodic flat knots continue the curve outside its domain on the first or last
        // nonempty domain span. A reversed domain (fewer poles than the order) keeps the plain
        // location.
        boolean isFlat = multiplicities == null;
        boolean isBounded = !periodic && firstIndex < lastIndex;
        boolean isEndSpans = isFlat && isBounded;
        // A hint can select the derivative side at a seam. The last nonperiodic knot ends a span.
        int lastHint = isBounded ? lastIndex - 1 : lastIndex;
        if (knotIndex[0] < firstIndex || knotIndex[0] > lastHint || (isFlat && knotIndex[0] < knots.getUpper() &&
            isEmptyFlatSpan(knots, knotIndex[0]))) {
            locateParameter(knots, parameter, periodic, firstIndex, lastIndex, knotIndex, newParameter,
                knots.getValue(firstIndex), knots.getValue(lastIndex));
            if (isEndSpans) {
                // The tolerance scan over equal knots may pass the last domain span.
                knotIndex[0] = Math.min(knotIndex[0], lastIndex - 1);
            }
        } else {
            newParameter[0] = parameter;
        }

        if (isFlat) {
            knotIndex[0] = locateFlatSpan(knots, firstIndex, newParameter[0], knotIndex[0]);
            if (isEndSpans) {
                knotIndex[0] = selectNonemptyEndSpan(knots, firstIndex, lastIndex, newParameter[0], knotIndex[0]);
            }
        }
    }

    /**
     * Finds the greatest multiplicity in a set of knots
     * between K1 and K2. multiplicities is the multiplicity
     * associated with each knot value.
     */
    public static int getMaximumKnotMultiplicity(RangedArrayOfInts multiplicities, int firstKnotIndex,
        int lastKnotIndex)
    {
        int maximumMultiplicity = multiplicities.getValue(firstKnotIndex);
        for (int index = firstKnotIndex + 1; index <= lastKnotIndex; ++index) {
            maximumMultiplicity = Math.max(maximumMultiplicity, multiplicities.getValue(index));
        }
        return maximumMultiplicity;
    }

    /**
     * Returns the number of poles of the curve. Returns 0 if
     * one of the multiplicities is incorrect.
     *
     * * Non positive.
     *
     * * Greater than degree, or degree+1 at the first and
     * last knot of a non periodic curve.
     *
     * * The last periodicity on a periodic curve is not
     * equal to the first.
     *
     * * The sum of all of them on a periodic curve is not
     * greater than degree.
     */
    public static int getNumberOfPoles(int degree, boolean periodic, RangedArrayOfInts multiplicities)
    {
        int lower = multiplicities.getLower();
        int upper = multiplicities.getUpper();
        int[] multiplicityArray = multiplicities.getData();
        int multiplicityArrayOffset = multiplicities.getPosition(lower);
        int firstMultiplicity = multiplicityArray[multiplicityArrayOffset];
        int lastMultiplicity = multiplicityArray[multiplicityArrayOffset + upper - lower];
        if (firstMultiplicity <= 0) {
            return 0;
        }
        if (lastMultiplicity <= 0) {
            return 0;
        }
        int multiplicitySum;
        if (periodic) {
            if (firstMultiplicity > degree) {
                return 0;
            }
            if (lastMultiplicity > degree) {
                return 0;
            }
            if (firstMultiplicity != lastMultiplicity) {
                return 0;
            }
            multiplicitySum = firstMultiplicity;
        } else {
            int order = degree + 1;
            if (firstMultiplicity > order) {
                return 0;
            }
            if (lastMultiplicity > order) {
                return 0;
            }
            multiplicitySum = firstMultiplicity + lastMultiplicity - order;
        }

        for (int offset = 1; offset < upper - lower; offset++) {
            if (multiplicityArray[multiplicityArrayOffset + offset] <= 0) {
                return 0;
            }
            if (multiplicityArray[multiplicityArrayOffset + offset] > degree) {
                return 0;
            }
            multiplicitySum += multiplicityArray[multiplicityArrayOffset + offset];
        }
        // the sequence of knots of a periodic curve takes the ones that it needs outside of the period from only one
        // more
        if (periodic && multiplicitySum + firstMultiplicity <= degree) {
            return 0;
        }
        return multiplicitySum;
    }

    /**
     * Returns the length of the sequence of knots with
     * repetition.
     *
     * periodic :
     *
     * Sum(multiplicities(i), i = multiplicities.getLower(); i <= multiplicities.getUpper());
     *
     * Non periodic :
     *
     * Sum(multiplicities(i); i = multiplicities.getLower(); i < multiplicities.getUpper())
     * + 2 * degree
     */
    public static int getKnotSequenceLength(RangedArrayOfInts multiplicities, int degree, boolean periodic)
    {
        int length = 0;
        int lower = multiplicities.getLower();
        int upper = multiplicities.getUpper();
        int[] multiplicityArray = multiplicities.getData();
        int multiplicityArrayOffset = multiplicities.getPosition(lower);
        multiplicityArrayOffset -= lower;

        for (int knotIndex = lower; knotIndex <= upper; knotIndex++) {
            length += multiplicityArray[multiplicityArrayOffset + knotIndex];
        }
        if (periodic) {
            length += 2 * (degree + 1 - multiplicityArray[multiplicityArrayOffset + lower]);
        }
        return length;
    }

    public static void computeKnotSequence(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles knotSequence, boolean periodic)
    {
        computeKnotSequence(knots, multiplicities, 0, periodic, knotSequence);
    }

    public static void computeKnotSequence(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles knotSequence)
    {
        computeKnotSequence(knots, multiplicities, knotSequence, false);
    }

    /**
     * Computes the sequence of knots knotSequence with
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of knotSequence must be getKnotSequenceLength(multiplicities,degree,periodic)
     */
    public static void computeKnotSequence(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree,
        boolean periodic, RangedArrayOfDoubles knotSequence)
    {
        int lowerMultiplicityIndex = multiplicities.getLower();
        int[] multiplicityArray = multiplicities.getData();
        int multiplicityArrayOffset = multiplicities.getPosition(lowerMultiplicityIndex);
        multiplicityArrayOffset -= lowerMultiplicityIndex;
        int lowerKnotIndex = knots.getLower();
        int upperKnotIndex = knots.getUpper();
        double[] knotArray = knots.getData();
        int knotArrayOffset = knots.getPosition(lowerKnotIndex);
        knotArrayOffset -= lowerKnotIndex;
        // for periodic
        int numberOfExtraKnots = degree + 1 - multiplicityArray[multiplicityArrayOffset + lowerMultiplicityIndex];
        int periodicKnotIndex;
        int sequenceEnd = periodic ? numberOfExtraKnots + 1 : 1;

        for (int knotIndex = lowerKnotIndex; knotIndex <= upperKnotIndex; knotIndex++) {
            int multiplicity = multiplicityArray[multiplicityArrayOffset + knotIndex];
            double knot = knotArray[knotArrayOffset + knotIndex];

            for (int repetition = 1; repetition <= multiplicity; repetition++) {
                knotSequence.setValue(sequenceEnd, knot);
                sequenceEnd++;
            }
        }
        if (periodic) {
            double period = knotArray[knotArrayOffset + upperKnotIndex] - knotArray[knotArrayOffset + lowerKnotIndex];
            int repetition = 1;
            periodicKnotIndex = upperKnotIndex - 1;

            for (int sequenceIndex = numberOfExtraKnots; sequenceIndex >= 1; sequenceIndex--) {
                knotSequence.setValue(sequenceIndex, knotArray[knotArrayOffset + periodicKnotIndex] - period);
                repetition++;
                if (repetition > multiplicityArray[multiplicityArrayOffset + periodicKnotIndex]) {
                    periodicKnotIndex--;
                    repetition = 1;
                }
            }
            repetition = 1;
            periodicKnotIndex = lowerKnotIndex + 1;

            for (int sequenceIndex = sequenceEnd; sequenceIndex <= knotSequence.getUpper(); sequenceIndex++) {
                knotSequence.setValue(sequenceIndex, knotArray[knotArrayOffset + periodicKnotIndex] + period);
                repetition++;
                if (repetition > multiplicityArray[multiplicityArrayOffset + periodicKnotIndex]) {
                    periodicKnotIndex++;
                    repetition = 1;
                }
            }
        }
    }

    /**
     * Computes the sequence of knots knots without
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of <knots> and <multiplicities> must be
     * the number of different knots of knotSequence
     */
    public static void computeKnots(RangedArrayOfDoubles knotSequence, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicity, boolean periodic)
    {
        double knot = knotSequence.getValue(1);
        int knotIndex = 1;
        knots.setValue(knotIndex, knot);
        multiplicity.setValue(knotIndex, 1);

        for (int sequenceIndex = 2; sequenceIndex <= knotSequence.getLength(); sequenceIndex++) {
            // test on strict equality on nodes
            if (knotSequence.getValue(sequenceIndex) != knot) {
                knot = knotSequence.getValue(sequenceIndex);
                knotIndex++;
                knots.setValue(knotIndex, knot);
                multiplicity.setValue(knotIndex, 1);
            } else {
                multiplicity.setValue(knotIndex, multiplicity.getValue(knotIndex) + 1);
            }
        }
    }

    public static void computeKnots(RangedArrayOfDoubles knotSequence, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicity)
    {
        computeKnots(knotSequence, knots, multiplicity, false);
    }

    /**
     * Analyses if the knots distribution is "Uniform"
     * or "NonUniform" between the knot firstKnotIndex and the
     * knot lastKnotIndex. There is no repetition of knot in the
     * knots'sequence <knots>.
     */
    public static BSplineKnotSpacing getKnotSpacing(RangedArrayOfDoubles knots, int firstKnotIndex, int lastKnotIndex)
    {
        if (firstKnotIndex + 1 > knots.getUpper()) {
            return BSplineKnotSpacing.KNOT_SPACING_UNIFORM;
        }

        double spanStart = Math.abs(knots.getValue(firstKnotIndex));
        double spanEnd = Math.abs(knots.getValue(firstKnotIndex + 1));
        double previousLength = Math.abs(spanEnd - spanStart);
        double epsilon = Math.ulp(spanStart) + Math.ulp(spanEnd) + Math.ulp(previousLength);

        for (int knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
            spanStart = Math.abs(knots.getValue(knotIndex));
            spanEnd = Math.abs(knots.getValue(knotIndex + 1));
            double length = Math.abs(spanEnd - spanStart);

            if (Math.abs(length - previousLength) > epsilon) {
                return BSplineKnotSpacing.KNOT_SPACING_NON_UNIFORM;
            }

            previousLength = length;
            epsilon = Math.ulp(spanStart) + Math.ulp(spanEnd) + Math.ulp(previousLength);
        }

        return BSplineKnotSpacing.KNOT_SPACING_UNIFORM;
    }

    /**
     * Analyses the distribution of multiplicities between
     * the knot firstKnotIndex and the Knot lastKnotIndex.
     */
    public static BSplineMultiplicityDistribution getMultiplicityDistribution(RangedArrayOfInts multiplicities,
        int firstKnotIndex, int lastKnotIndex)
    {
        int firstIndex = Math.min(firstKnotIndex, lastKnotIndex);
        int lastIndex = Math.max(firstKnotIndex, lastKnotIndex);

        if (firstIndex + 1 > multiplicities.getUpper()) {
            return BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_CONSTANT;
        }

        int firstMultiplicity = multiplicities.getValue(firstIndex);
        BSplineMultiplicityDistribution distribution =
            BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_CONSTANT;
        int multiplicity = multiplicities.getValue(firstIndex + 1);

        for (int knotIndex = firstIndex + 1; knotIndex <= lastIndex &&
            distribution != BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT; knotIndex++) {
            if (knotIndex == firstIndex + 1) {
                if (multiplicity != firstMultiplicity) {
                    distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT;
                }
            } else if (knotIndex == lastIndex) {
                if (distribution == BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT) {
                    if (firstMultiplicity != multiplicities.getValue(knotIndex)) {
                        distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                    }
                } else {
                    if (multiplicity != multiplicities.getValue(knotIndex)) {
                        distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                    }
                }
            } else {
                if (multiplicity != multiplicities.getValue(knotIndex)) {
                    distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                }
                multiplicity = multiplicities.getValue(knotIndex);
            }
        }

        return distribution;
    }

    /**
     * Analyzes the array of knots.
     * Returns the form and the maximum knot multiplicity.
     */
    public static void analyzeKnots(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, BSplineKnotDistribution[] knotDistribution, int[] maximumMultiplicity)
    {
        knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM;

        BSplineKnotSpacing knotSpacing = getKnotSpacing(knots, 1, knots.getLength());

        if (knotSpacing == BSplineKnotSpacing.KNOT_SPACING_UNIFORM) {
            BSplineMultiplicityDistribution multiplicityDistribution = getMultiplicityDistribution(multiplicities, 1,
                multiplicities.getLength());
            switch (multiplicityDistribution) {
                case MULTIPLICITY_DISTRIBUTION_NON_CONSTANT:
                    break;
                case MULTIPLICITY_DISTRIBUTION_CONSTANT:
                    if (knots.getLength() == 2) {
                        knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                    } else {
                        if (multiplicities.getValue(1) == 1) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM;
                        }
                    }
                    break;
                case MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT:
                    if (multiplicities.getValue(1) == degree + 1) {
                        double innerMultiplicity = multiplicities.getValue(2);
                        if (innerMultiplicity == degree) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                        } else if (innerMultiplicity == 1) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_QUASI_UNIFORM;
                        }
                    }
                    break;
            }
        }

        int firstKnotIndex = periodic ? knots.getLower() : getFirstUKnotIndex(degree, multiplicities);
        int lastKnotIndex = periodic ? knots.getUpper() : getLastUKnotIndex(degree, multiplicities);
        maximumMultiplicity[0] = 0;
        if (lastKnotIndex - firstKnotIndex != 1) {
            for (int knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
                int multiplicity = multiplicities.getValue(knotIndex);
                maximumMultiplicity[0] = Math.max(maximumMultiplicity[0], multiplicity);
            }
        }
    }

    /**
     * Reparametrizes a B-spline curve to [U1, U2].
     * The knot values are recomputed such that knots (lower) = U1
     * and knots (upper) = U2 but the knot form is not modified.
     * Warnings:
     * In the array knots the values must be in ascending order.
     * U1 must not be equal to U2 to avoid division by zero.
     */
    public static void reparametrize(double startParameter, double endParameter, RangedArrayOfDoubles knots)
    {
        int lower = knots.getLower();
        int upper = knots.getUpper();
        double firstParameter = Math.min(startParameter, endParameter);
        double lastParameter = Math.max(startParameter, endParameter);
        double newLength = lastParameter - firstParameter;
        BSplineKnotSpacing knotSpacing = getKnotSpacing(knots, lower, upper);
        if (knotSpacing == BSplineKnotSpacing.KNOT_SPACING_UNIFORM) {
            double knotStep = newLength / (upper - lower);
            knots.setValue(lower, firstParameter);

            for (int knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
                knots.setValue(knotIndex, knots.getValue(knotIndex - 1) + knotStep);
            }
        } else {
            double previousKnot = knots.getValue(lower);
            double oldLength = knots.getValue(upper) - knots.getValue(lower);
            knots.setValue(lower, firstParameter);

            for (int knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
                double knot = knots.getValue(knotIndex);
                double ratio = (knot - previousKnot) / oldLength;
                knots.setValue(knotIndex, knots.getValue(knotIndex - 1) + (newLength * ratio));

                // for CheckCurveData
                double epsilon = Math.ulp(Math.abs(knots.getValue(knotIndex - 1)));
                if (knots.getValue(knotIndex) - knots.getValue(knotIndex - 1) <= epsilon) {
                    knots.setValue(knotIndex, Math.nextAfter(knots.getValue(knotIndex - 1) + epsilon,
                        Double.MAX_VALUE));
                }

                previousKnot = knot;
            }
        }
    }

    /**
     * Reverses the array knots to become the knots
     * sequence of the reversed curve.
     */
    public static void reverse(RangedArrayOfDoubles knots)
    {
        int firstIndex = knots.getLower();
        int lastIndex = knots.getUpper();
        double previousFirstKnot = knots.getValue(firstIndex);
        double previousLastKnot = knots.getValue(lastIndex);
        double newFirstKnot = previousFirstKnot;
        double newLastKnot = previousLastKnot;
        firstIndex++;
        lastIndex--;

        while (firstIndex <= lastIndex) {
            newFirstKnot += previousLastKnot - knots.getValue(lastIndex);
            newLastKnot -= knots.getValue(firstIndex) - previousFirstKnot;
            previousFirstKnot = knots.getValue(firstIndex);
            previousLastKnot = knots.getValue(lastIndex);
            knots.setValue(firstIndex, newFirstKnot);
            knots.setValue(lastIndex, newLastKnot);
            firstIndex++;
            lastIndex--;
        }
    }

    /** Reverses the array of multiplicities. */
    public static void reverse(RangedArrayOfInts multiplicities)
    {
        int firstIndex = multiplicities.getLower();
        int lastIndex = multiplicities.getUpper();
        for (; firstIndex < lastIndex; firstIndex++, lastIndex--) {
            int multiplicity = multiplicities.getValue(firstIndex);
            multiplicities.setValue(firstIndex, multiplicities.getValue(lastIndex));
            multiplicities.setValue(lastIndex, multiplicity);
        }
    }

    /** Used as argument for a flatknots evaluation. */
    public static RangedArrayOfInts noMultiplicities()
    {
        return null;
    }

    /**
     * Stores in localKnots the useful knots for the scheme of de Boor
     * on the span knots(index) - knots(index+1)
     */
    public static void buildKnots(int degree, int index, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, double[] localKnots, int localKnotsOffset)
    {
        if (multiplicities == null) {
            if (degree > 0) {
                System.arraycopy(knots.getData(), knots.getPosition(index - degree + 1), localKnots, localKnotsOffset,
                    2 * degree);
            }
            return;
        }

        double[] localKnotArray = localKnots;
        int localKnotArrayOffset = localKnotsOffset;
        int lastLowerPosition = degree - 1;
        int lowerIndex = multiplicities.getLower();
        int upperIndex = multiplicities.getUpper();
        double period = 0;
        int lowerKnotIndex = index;
        int lowerRepetition = 0;
        int upperKnotIndex = index + 1;
        int upperRepetition = 0;
        double lowerOffset = 0.;
        double upperOffset = 0.;
        boolean hasLowerKnot = true;
        boolean hasUpperKnot = true;
        if (periodic) {
            period = knots.getLast() - knots.getFirst();
            if (upperKnotIndex > upperIndex) {
                upperKnotIndex = lowerIndex + 1;
                upperOffset = period;
            }
        }
        // Find the knots around index
        for (int step = 0; step < degree; step++) {
            if (hasLowerKnot) {
                lowerRepetition++;
                if (lowerRepetition > multiplicities.getValue(lowerKnotIndex)) {
                    lowerRepetition = 1;
                    lowerKnotIndex--;
                    hasLowerKnot = (lowerKnotIndex >= lowerIndex);
                    if (periodic && !hasLowerKnot) {
                        lowerKnotIndex = upperIndex - 1;
                        lowerOffset = period;
                        hasLowerKnot = true;
                    }
                }
                if (hasLowerKnot) {
                    localKnotArray[localKnotArrayOffset + lastLowerPosition - step] =
                        knots.getValue(lowerKnotIndex) - lowerOffset;
                }
            }
            if (hasUpperKnot) {
                upperRepetition++;
                if (upperRepetition > multiplicities.getValue(upperKnotIndex)) {
                    upperRepetition = 1;
                    upperKnotIndex++;
                    hasUpperKnot = (upperKnotIndex <= upperIndex);
                    if (periodic && !hasUpperKnot) {
                        upperKnotIndex = lowerIndex + 1;
                        upperOffset = period;
                        hasUpperKnot = true;
                    }
                }
                if (hasUpperKnot) {
                    localKnotArray[localKnotArrayOffset + degree + step] = knots.getValue(upperKnotIndex) + upperOffset;
                }
            }
        }
    }

    /**
     * Return the index of the first Pole to use on the
     * span multiplicities(index) - multiplicities(index+1). This index
     * must be added to Poles.getLower().
     */
    public static int getPoleIndex(int degree, int index, boolean periodic, RangedArrayOfInts multiplicities)
    {
        int poleIndex = 0;

        for (int knotIndex = multiplicities.getLower(); knotIndex <= index; knotIndex++) {
            poleIndex += multiplicities.getValue(knotIndex);
        }
        if (periodic) {
            poleIndex -= multiplicities.getValue(multiplicities.getLower());
        } else {
            poleIndex -= degree + 1;
        }

        return poleIndex;
    }

    /**
     * Merges two knot vector by setting the starting and
     * ending values to startValue and endValue
     */
    public static int mergeBSplineKnots(double tolerance, double startValue, double endValue, int firstDegree,
        RangedArrayOfDoubles firstKnots, RangedArrayOfInts firstMultiplicities, int secondDegree,
        RangedArrayOfDoubles secondKnots, RangedArrayOfInts secondMultiplicities, RangedArrayOfDoubles newKnots,
        RangedArrayOfInts newMultiplicities)
    {
        int numberOfPoles;
        int continuity;
        int degree;
        int numberOfKnots;
        if (startValue < endValue - tolerance) {
            RangedArrayOfDoubles scaledFirstKnots = new RangedArrayOfDoubles(1, firstKnots.getLength());
            RangedArrayOfDoubles scaledSecondKnots = new RangedArrayOfDoubles(1, secondKnots.getLength());
            degree = firstDegree + secondDegree;
            int index = 1;

            for (int knotIndex = firstKnots.getLower(); knotIndex <= firstKnots.getUpper(); knotIndex++) {
                scaledFirstKnots.setValue(index, firstKnots.getValue(knotIndex));
                index += 1;
            }
            index = 1;

            for (int knotIndex = secondKnots.getLower(); knotIndex <= secondKnots.getUpper(); knotIndex++) {
                scaledSecondKnots.setValue(index, secondKnots.getValue(knotIndex));
                index += 1;
            }
            reparametrize(startValue, endValue, scaledFirstKnots);

            reparametrize(startValue, endValue, scaledSecondKnots);
            numberOfKnots = 0;
            int secondIndex = 1;

            for (int firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {
                while (secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) - tolerance) {
                    secondIndex += 1;
                    numberOfKnots += 1;
                }

                while (secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) + tolerance) {
                    secondIndex += 1;
                }
                numberOfKnots += 1;
            }
            newKnots.move(new RangedArrayOfDoubles(1, numberOfKnots));
            newMultiplicities.move(new RangedArrayOfInts(1, numberOfKnots));
            numberOfKnots = 1;
            secondIndex = 1;

            for (int firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {
                while (secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) - tolerance) {
                    newKnots.setValue(numberOfKnots, scaledSecondKnots.getValue(secondIndex));
                    newMultiplicities.setValue(numberOfKnots, secondMultiplicities.getValue(secondIndex) + firstDegree);
                    secondIndex += 1;
                    numberOfKnots += 1;
                }
                int isMultiplicitySet = 0;

                while (secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) + tolerance) {
                    continuity = Math.min(firstDegree - firstMultiplicities.getValue(firstIndex),
                        secondDegree - secondMultiplicities.getValue(secondIndex));
                    isMultiplicitySet = 1;
                    newMultiplicities.setValue(numberOfKnots, degree - continuity);
                    secondIndex += 1;
                }

                newKnots.setValue(numberOfKnots, scaledFirstKnots.getValue(firstIndex));
                if (!(isMultiplicitySet != 0)) {
                    newMultiplicities.setValue(numberOfKnots, firstMultiplicities.getValue(firstIndex) + secondDegree);
                }
                numberOfKnots += 1;
            }
            numberOfKnots -= 1;
            newMultiplicities.setValue(1, degree + 1);
            newMultiplicities.setValue(numberOfKnots, degree + 1);
            index = 0;

            for (int knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
                index += newMultiplicities.getValue(knotIndex);
            }
            numberOfPoles = index - degree - 1;
        } else {
            degree = firstDegree + secondDegree;
            numberOfKnots = 2;
            newKnots.move(new RangedArrayOfDoubles(1, numberOfKnots));
            newKnots.setValue(1, startValue);
            newKnots.setValue(numberOfKnots, endValue);

            newMultiplicities.move(new RangedArrayOfInts(1, numberOfKnots));
            newMultiplicities.setValue(1, degree + 1);
            newMultiplicities.setValue(numberOfKnots, degree + 1);
            numberOfPoles = getNumberOfPoles(degree, false, newMultiplicities);
        }
        return numberOfPoles;
    }

    /**
     * Returns the shared array with the flat knots for a Bezier curve of any degree. The ones of the specified degree
     * start at getFlatBezierKnotsOffset(degree). Do not modify its elements.
     * Raises OutOfRange if degree > getMaximumDegree()
     */
    public static double[] getFlatBezierKnots(int degree)
    {
        if (degree < 1 || degree > PolynomialAlgorithms.MAXIMUM_DEGREE || PolynomialAlgorithms.MAXIMUM_DEGREE != 25) {
            throw new IndexOutOfBoundsException("Bezier curve degree greater than maximal supported");
        }

        return BEZIER_KNOTS;
    }

    /** Position in getFlatBezierKnots(degree) of the first knot of the degree. */
    public static int getFlatBezierKnotsOffset(int degree)
    {
        return BEZIER_KNOTS.length / 2 - 1 - degree;
    }

    /**
     * builds the Schoenberg points from the flat knot
     * used to interpolate a BSpline since the
     * BSpline matrix is invertible.
     */
    public static void buildSchoenbergPoints(int degree, RangedArrayOfDoubles flatKnots,
        RangedArrayOfDoubles parameters)
    {
        double inverse = 1.0e0 / (double)degree;

        for (int parameterIndex = parameters.getLower(); parameterIndex <= parameters.getUpper(); parameterIndex++) {
            parameters.setValue(parameterIndex, 0.0e0);

            for (int knotOffset = 1; knotOffset <= degree; knotOffset++) {
                parameters.setValue(parameterIndex, parameters.getValue(parameterIndex) + flatKnots.getValue(
                    knotOffset + parameterIndex));
            }
            parameters.setValue(parameterIndex, parameters.getValue(parameterIndex) * inverse);
        }
    }

    /**
     * Splits the given range to BSpline intervals of given continuity.
     * A periodic seam is always an interval boundary.
     * @param knots the knots of BSpline
     * @param multiplicities the knots' multiplicities
     * @param degree the degree of BSpline
     * @param isPeriodic the periodicity of BSpline
     * @param continuity the target interval's continuity
     * @param firstParameter the begin of the target range
     * @param lastParameter the end of the target range
     * @param tolerance the tolerance
     * @param intervals the array to store intervals if isn't null;
     *                an empty array is allocated with bounds [1, count+1]
     * @return the number of intervals
     */
    public static int getIntervals(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree,
        boolean isPeriodic, int continuity, double firstParameter, double lastParameter, double tolerance,
        RangedArrayOfDoubles intervals)
    {
        if (intervals != null && intervals.isEmpty()) {
            int count = getIntervals(knots, multiplicities, degree, isPeriodic, continuity, firstParameter,
                lastParameter, tolerance, null);
            intervals.resize(1, count + 1, false);
        }

        // Domain end knots are implicit. A periodic seam belongs to the next turn.
        int firstKnot = isPeriodic ? 0 : (getFirstUKnotIndex(degree, multiplicities) - multiplicities.getLower());
        int lastKnot = isPeriodic ? knots.size() - 1
            : (getLastUKnotIndex(degree, multiplicities) - multiplicities.getLower());
        int maximumMultiplicity = degree - continuity;
        double[] breaks = new double[lastKnot - firstKnot];
        int numberOfBreaks = 0;
        for (int knotIndex = isPeriodic ? 0 : firstKnot + 1; knotIndex < lastKnot; ++knotIndex) {
            if (knotIndex == 0 || multiplicities.at(knotIndex) > maximumMultiplicity) {
                breaks[numberOfBreaks++] = knots.at(knotIndex);
            }
        }

        double period = isPeriodic ? knots.getLast() - knots.getFirst() : 0.0;
        // Compare in the output parameter space at rounded seams.
        double firstTurn = getTurn(knots, isPeriodic, period, firstParameter);
        double lastTurn = getTurn(knots, isPeriodic, period, lastParameter);
        // Callers allocate one more boundary than the number of intervals using signed bounds.
        if ((lastTurn - firstTurn + 1) * (double)numberOfBreaks + 2 > (double)Integer.MAX_VALUE) {
            throw new IndexOutOfBoundsException("BSplineKnotAlgorithms::getIntervals: too many interval boundaries");
        }

        int count = 0;

        // Break images are increasing but may coincide after rounding; keep strictly increasing ones.
        // The tolerance removes the first break near first and, unless last is a break,
        // the last break near last.
        appendBoundary(intervals, count++, firstParameter);
        double previousParameter = firstParameter;
        boolean isFirstBreak = true;
        boolean startsOnBreak = false;
        boolean endsOnBreak = false;
        for (double turnIndex = firstTurn; turnIndex <= lastTurn && !endsOnBreak; turnIndex += 1.0) {
            double turnShift = turnIndex * period;
            for (int breakIndex = 0; breakIndex < numberOfBreaks; ++breakIndex) {
                double breakParameter = getShifted(knots, isPeriodic, period, breaks[breakIndex], turnShift);
                if (breakParameter <= previousParameter || (count == 1 && isSameParameter(isPeriodic, period,
                    breakParameter, firstParameter))) {
                    startsOnBreak = startsOnBreak || isSameParameter(isPeriodic, period, breakParameter,
                        firstParameter);
                    continue;
                }
                if (breakParameter >= lastParameter || isSameParameter(isPeriodic, period, breakParameter,
                    lastParameter)) {
                    endsOnBreak = isSameParameter(isPeriodic, period, breakParameter, lastParameter);
                    break;
                }
                if (isFirstBreak) {
                    isFirstBreak = false;
                    if (breakParameter - firstParameter < tolerance) {
                        continue;
                    }
                }
                appendBoundary(intervals, count++, breakParameter);
                previousParameter = breakParameter;
            }
        }
        if (firstParameter == lastParameter && (startsOnBreak || firstParameter == knots.at(firstKnot) ||
            firstParameter == knots.at(lastKnot))) {
            return 0;
        }
        if (!endsOnBreak && count > 1 && lastParameter - previousParameter < tolerance) {
            --count;
        }
        appendBoundary(intervals, count++, lastParameter);
        return count - 1;
    }

    /** Adding the period to the first knot can round away from the last knot. */
    private static double getShifted(RangedArrayOfDoubles knots, boolean isPeriodic, double period, double knot,
        double shift)
    {
        return isPeriodic && shift == period && knot == knots.getFirst() ? knots.getLast() : knot + shift;
    }

    private static double getTurn(RangedArrayOfDoubles knots, boolean isPeriodic, double period, double parameter)
    {
        if (!isPeriodic || (parameter >= knots.getFirst() && parameter < knots.getLast())) {
            return 0.0;
        }
        double turnNumber = Math.floor((parameter - knots.getFirst()) / period);
        if (!Double.isFinite(turnNumber) || turnNumber + 1 == turnNumber) {
            throw new IndexOutOfBoundsException("BSplineKnotAlgorithms::getIntervals: invalid period index");
        }
        // Compare in the output parameter space at rounded seams.
        if (getShifted(knots, isPeriodic, period, knots.getFirst(), turnNumber * period) > parameter) {
            return turnNumber - 1;
        }
        return getShifted(knots, isPeriodic, period, knots.getFirst(), (turnNumber + 1) * period) <= parameter
            ? turnNumber + 1 : turnNumber;
    }

    private static void appendBoundary(RangedArrayOfDoubles intervals, int count, double parameter)
    {
        if (intervals != null) {
            if (!(count < intervals.size())) {
                throw new IllegalArgumentException("BSplineKnotAlgorithms::getIntervals: insufficient output capacity");
            }
            intervals.setAt(count, parameter);
        }
    }

    /**
     * A periodic parameter cannot be told from another one that rounds to the same value
     * after a one-period shift; such a break coincides with the range end.
     */
    private static boolean isSameParameter(boolean isPeriodic, double period, double parameter, double endParameter)
    {
        if (parameter == endParameter) {
            return true;
        }
        double sign = endParameter < 0.0 ? -period : period;
        return isPeriodic && parameter + sign == endParameter + sign;
    }

    /**
     * Locates u between the knots firstKnotIndex and lastKnotIndex, in a domain that goes from uf to ue. The other
     * forms take that domain from the knots or from the multiplicities.
     */
    public static void locateParameter(RangedArrayOfDoubles knots, double parameter, boolean isPeriodic,
        int firstKnotIndex, int lastKnotIndex, int[] knotIndex, double[] newParameter, double firstParameter,
        double lastParameter)
    {
        /*
         Let knots are distributed as follows (the array is sorted in ascending order):

         K1, K1,..., K1, K1, K2, K2,..., K2, K2,..., Kn, Kn,..., Kn
         M1 times             M2 times             Mn times

         getNumberOfKnots = sum(M1+M2+...+Mn)
         If U <= K1 then knotIndex should be equal to M1.
         If U >= Kn then knotIndex should be equal to getNumberOfKnots-Mn-1.
         If Ki <= U < K(i+1) then knotIndex should be equal to sum (M1+M2+...+Mi).
         */
        int firstIndex;
        int lastIndex;
        if (firstKnotIndex < lastKnotIndex) {
            firstIndex = firstKnotIndex;
            lastIndex = lastKnotIndex;
        } else {
            firstIndex = lastKnotIndex;
            lastIndex = firstKnotIndex;
        }
        int lastSpan = lastIndex - 1;
        newParameter[0] = parameter;
        if (isPeriodic && (newParameter[0] < firstParameter || newParameter[0] > lastParameter)) {
            newParameter[0] = PeriodicParameter.getInPeriod(newParameter[0], firstParameter, lastParameter);
        }

        knotIndex[0] = findPosition(knots, newParameter[0], knotIndex[0]);

        double distance;
        int lowerIndex = knots.getLower();
        int upperIndex = knots.getUpper();

        double epsilon = Math.ulp(Math.min(Math.abs(knots.getValue(upperIndex)), Math.abs(parameter)));

        double[] knotArray = knots.getData();
        int knotArrayOffset = knots.getPosition(lowerIndex);
        knotArrayOffset -= lowerIndex;
        if (knotIndex[0] < knots.getUpper()) {
            distance = newParameter[0] - knotArray[knotArrayOffset + knotIndex[0] + 1];
            if (distance < 0) {
                distance = -distance;
            }
            // <= to be coherent with Segment where eps corresponds to a bit of error.
            if (distance <= epsilon) {
                knotIndex[0]++;
            }
        }
        if (knotIndex[0] < firstIndex) {
            knotIndex[0] = firstIndex;
        }
        if (knotIndex[0] > lastSpan) {
            knotIndex[0] = lastSpan;
        }

        if (knotIndex[0] != lastSpan) {
            double spanStart = knotArray[knotArrayOffset + knotIndex[0]];
            double spanEnd = knotArray[knotArrayOffset + knotIndex[0] + 1];
            distance = spanEnd - spanStart;
            if (distance < 0) {
                distance = -distance;
            }

            while (distance <= epsilon) {
                knotIndex[0]++;

                if (knotIndex[0] >= knots.getUpper()) {
                    break;
                }

                spanStart = spanEnd;
                spanEnd = knotArray[knotArrayOffset + knotIndex[0] + 1];
                distance = spanEnd - spanStart;
                if (distance < 0) {
                    distance = -distance;
                }
            }
        }
    }

    /**
     * True when the flat-knot span [K(index), K(index + 1)) has equal knots and therefore
     * no polynomial piece.
     */
    private static boolean isEmptyFlatSpan(RangedArrayOfDoubles knots, int index)
    {
        return !(knots.getValue(index) < knots.getValue(index + 1));
    }

    /** Select the nearest nonempty polynomial at a nonperiodic domain end. */
    private static int selectNonemptyEndSpan(RangedArrayOfDoubles knots, int first, int last, double parameter,
        int knotIndex)
    {
        if (knotIndex < first || knotIndex >= last || !(isEmptyFlatSpan(knots, knotIndex))) {
            return knotIndex;
        }
        int left = knotIndex - 1;
        while (left >= first && isEmptyFlatSpan(knots, left)) {
            --left;
        }
        int right = knotIndex + 1;
        while (right < last && isEmptyFlatSpan(knots, right)) {
            ++right;
        }
        boolean hasLeft = left >= first;
        boolean hasRight = right < last;
        if (hasLeft && (parameter >= knots.getValue(knotIndex) || !hasRight)) {
            knotIndex = left;
        } else if (hasRight) {
            knotIndex = right;
        }
        return knotIndex;
    }

    /** Corrects tolerance-based location to the actual flat-knot span. */
    private static int locateFlatSpan(RangedArrayOfDoubles knots, int first, double parameter,
        int knotIndex)
    {
        while (knotIndex > first && parameter < knots.getValue(knotIndex)) {
            --knotIndex;
        }
        return knotIndex;
    }
}
