package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;

/**
 * Changes the knots of a B-spline curve, and computes the poles that correspond to the new knots.
 *
 * Inserting knots and making a periodic curve not periodic do not change the shape. Removing a knot changes it by no
 * more than a tolerance, and trimming keeps a part of it. The scheme of de Boor, in both directions, is the common
 * tool.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
public class BSplineCurveKnotModification
{
    /** Result sizes and the deferred periodic insertion from one traversal. */
    private static class KnotInsertionCounts
    {
        private int numberOfPoles; // Number of result poles.
        private int numberOfKnots; // Number of distinct result knots.
        private int firstMultiplicity; // Deferred multiplicity increase at the periodic seam.

        public KnotInsertionCounts(int numberOfPoles, int numberOfKnots, int firstMultiplicity)
        {
            this.numberOfPoles = numberOfPoles;
            this.numberOfKnots = numberOfKnots;
            this.firstMultiplicity = firstMultiplicity;
        }

        public int getNumberOfPoles()
        {
            return numberOfPoles;
        }

        public void setNumberOfPoles(int value)
        {
            numberOfPoles = value;
        }

        public int getNumberOfKnots()
        {
            return numberOfKnots;
        }

        public void setNumberOfKnots(int value)
        {
            numberOfKnots = value;
        }

        public int getFirstMultiplicity()
        {
            return firstMultiplicity;
        }

        public void setFirstMultiplicity(int value)
        {
            firstMultiplicity = value;
        }
    }

    /** What the traversal does with each group of inserted knots. */
    private interface KnotInsertion
    {
        void insert(int oldKnotIndex, double knot, boolean isSameKnot, int length, int depth);
    }

    /** Current state of the curve while the knots are inserted in it. */
    private static class KnotInserter implements KnotInsertion
    {
        private final int degree;
        private final boolean periodic;
        private final int dimension;
        private final RangedArrayOfDoubles poles;
        private final RangedArrayOfDoubles knots;
        private final RangedArrayOfInts multiplicities;
        private final RangedArrayOfDoubles newPoles;
        private final RangedArrayOfDoubles newKnots;
        private final RangedArrayOfInts newMultiplicities;
        private final double[] localKnots;
        private final double[] localPoles;
        private int firstPoleIndex;
        private int currentKnotIndex; // current position in knots
        private int currentNewKnotIndex; // current position in newKnots
        private int currentPoleIndex; // current position in poles
        private int currentNewPoleIndex; // current position in newPoles

        public KnotInserter(int degree, boolean periodic, int dimension, RangedArrayOfDoubles poles,
            RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, RangedArrayOfDoubles newPoles,
            RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities)
        {
            this.degree = degree;
            this.periodic = periodic;
            this.dimension = dimension;
            this.poles = poles;
            this.knots = knots;
            this.multiplicities = multiplicities;
            this.newPoles = newPoles;
            this.newKnots = newKnots;
            this.newMultiplicities = newMultiplicities;
            localKnots = new double[2 * degree];
            localPoles = new double[(2 * degree + 1) * dimension];

            currentKnotIndex = knots.getLower() - 1;
            currentNewKnotIndex = newKnots.getLower() - 1;
            currentPoleIndex = poles.getLower();
            currentNewPoleIndex = newPoles.getLower();

            // newKnots, newMultiplicities, newPoles contains the current state of the curve
            // firstPoleIndex is the first pole of the current curve for insertion schema
            if (periodic) {
                firstPoleIndex = -multiplicities.getValue(multiplicities.getLower());
            } else {
                firstPoleIndex = -degree - 1;
            }
        }

        @Override
        public void insert(int oldKnotIndex, double knot, boolean isSameKnot, int length, int depth)
        {
            // find the position in the old knots
            // and copy to the new knots
            while (currentKnotIndex < oldKnotIndex) {
                currentKnotIndex++;
                currentNewKnotIndex++;
                newKnots.setValue(currentNewKnotIndex, knots.getValue(currentKnotIndex));
                int multiplicity = multiplicities.getValue(currentKnotIndex);
                newMultiplicities.setValue(currentNewKnotIndex, multiplicity);
                firstPoleIndex += multiplicity;
            }

            // Slice the knots and the multiplicities
            // to the current size of the new curve
            int newKnotIndex = currentNewKnotIndex + knots.getUpper() - currentKnotIndex;
            RangedArrayOfDoubles currentKnots = new RangedArrayOfDoubles(newKnots.getData(),
                newKnots.getPosition(newKnots.getLower()), newKnots.getLower(), newKnotIndex);
            RangedArrayOfInts currentMultiplicities = new RangedArrayOfInts(newMultiplicities.getData(),
                newMultiplicities.getPosition(newMultiplicities.getLower()), newMultiplicities.getLower(),
                newKnotIndex);

            // copy enough knots
            // to compute the insertion schema
            int knotIndex = currentKnotIndex;
            newKnotIndex = currentNewKnotIndex;
            int multiplicitySum = 0;

            while (multiplicitySum < degree && knotIndex < knots.getUpper()) {
                knotIndex++;
                newKnotIndex++;
                currentKnots.setValue(newKnotIndex, knots.getValue(knotIndex));
                currentMultiplicities.setValue(newKnotIndex, multiplicities.getValue(knotIndex));
                multiplicitySum += multiplicities.getValue(knotIndex);
            }

            // copy knots at the end for periodic curve
            if (periodic) {
                multiplicitySum = 0;
                knotIndex = knots.getUpper();
                newKnotIndex = currentKnots.getUpper();

                while (multiplicitySum < degree && newKnotIndex > currentNewKnotIndex) {
                    currentKnots.setValue(newKnotIndex, knots.getValue(knotIndex));
                    currentMultiplicities.setValue(newKnotIndex, multiplicities.getValue(knotIndex));
                    multiplicitySum += multiplicities.getValue(knotIndex);
                    knotIndex--;
                    newKnotIndex--;
                }
                currentMultiplicities.setValue(currentMultiplicities.getUpper(),
                    currentMultiplicities.getValue(currentMultiplicities.getLower()));
            }

            // do the boor scheme on the new curve
            // to insert the new knot
            if (depth <= 0) {
                return;
            }

            BSplineKnotAlgorithms.buildKnots(degree, currentNewKnotIndex, periodic, currentKnots, currentMultiplicities,
                localKnots, 0);

            // copy the poles
            int numberOfCopiedCoordinates =
                newPoles.getLower() + (firstPoleIndex + length + 1) * dimension - currentNewPoleIndex;
            numberOfCopiedCoordinates = Math.min(numberOfCopiedCoordinates, poles.getUpper() - currentPoleIndex + 1);

            copy(numberOfCopiedCoordinates, new int[] {currentPoleIndex}, poles, new int[] {currentNewPoleIndex},
                newPoles);
            currentPoleIndex += numberOfCopiedCoordinates;
            currentNewPoleIndex += numberOfCopiedCoordinates;

            // slice the poles to the current number of poles in case of periodic
            RangedArrayOfDoubles currentPoles = new RangedArrayOfDoubles(newPoles.getData(),
                newPoles.getPosition(newPoles.getLower()), newPoles.getLower(), currentNewPoleIndex - 1);

            buildDeBoorPoles(firstPoleIndex, length, dimension, currentPoles, localPoles, 0);
            applyDeBoorScheme(knot, degree, localKnots, 0, dimension, localPoles, 0, depth, length);

            // copy the new poles
            currentNewPoleIndex += depth * dimension; // number of poles is increased by depth
            RangedArrayOfDoubles enlargedPoles = new RangedArrayOfDoubles(newPoles.getData(),
                newPoles.getPosition(newPoles.getLower()), newPoles.getLower(), currentNewPoleIndex - 1);
            int targetPoleIndex = newPoles.getLower() + (firstPoleIndex + 1) * dimension;

            for (int schemeIndex = 1; schemeIndex <= length + depth; schemeIndex++) {
                targetPoleIndex = copyPole(schemeIndex, length, depth, dimension, localPoles, 0, targetPoleIndex,
                    enlargedPoles);
            }

            // insert the knot
            firstPoleIndex += depth;
            if (isSameKnot) {
                newMultiplicities.setValue(currentNewKnotIndex,
                    newMultiplicities.getValue(currentNewKnotIndex) + depth);
            } else {
                currentNewKnotIndex++;
                newKnots.setValue(currentNewKnotIndex, knot);
                newMultiplicities.setValue(currentNewKnotIndex, depth);
            }
        }

        /** Copies the poles and the knots that are after the last inserted knot. */
        public void copyLastPolesAndKnots()
        {
            copy(poles.getUpper() - currentPoleIndex + 1, new int[] {currentPoleIndex}, poles,
                new int[] {currentNewPoleIndex}, newPoles);

            while (currentKnotIndex < knots.getUpper()) {
                currentKnotIndex++;
                currentNewKnotIndex++;
                newKnots.setValue(currentNewKnotIndex, knots.getValue(currentKnotIndex));
                newMultiplicities.setValue(currentNewKnotIndex, multiplicities.getValue(currentKnotIndex));
            }
        }

        public double[] getLocalKnots()
        {
            return localKnots;
        }

        public double[] getLocalPoles()
        {
            return localPoles;
        }
    }

    /**
     * Computes the pole and knot counts after inserting insertedKnots with the given multiplicities.
     * Requests are grouped relative to the first knot in each group using epsilon,
     * with machine precision as the minimum tolerance.
     * add selects the sum of matching multiplicities when true and their maximum otherwise.
     * Returns false if insertedKnots is out of order or outside the knot range beyond epsilon.
     */
    public static boolean prepareInsertKnots(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities,
        int[] numberOfPoles, int[] numberOfKnots, double tolerance, boolean addMultiplicities)
    {
        int firstKnotIndex;
        int lastKnotIndex;
        if (periodic) {
            firstKnotIndex = knots.getLower();
            lastKnotIndex = knots.getUpper();
        } else {
            firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
            lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
        }
        double startExcess = knots.getValue(firstKnotIndex) - insertedKnots.getValue(insertedKnots.getLower());
        double endExcess = insertedKnots.getValue(insertedKnots.getUpper()) - knots.getValue(lastKnotIndex);
        if (startExcess > tolerance) {
            return false;
        }
        if (endExcess > tolerance) {
            return false;
        }

        // Check every request, including requests inside one tolerance group.
        for (int offset = 1; offset < insertedKnots.size(); ++offset) {
            if (insertedKnots.at(offset) < insertedKnots.at(offset - 1)) {
                return false;
            }
        }

        KnotInsertionCounts counts = traverseKnotInsertions(degree, periodic, knots, multiplicities, insertedKnots,
            insertedMultiplicities, tolerance, addMultiplicities, (oldKnotIndex, knot, isSameKnot, length, depth) -> {
            });
        numberOfKnots[0] = counts.getNumberOfKnots();
        numberOfPoles[0] = counts.getNumberOfPoles();

        return true;
    }

    public static boolean prepareInsertKnots(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities,
        int[] numberOfPoles, int[] numberOfKnots, double tolerance)
    {
        return prepareInsertKnots(degree, periodic, knots, multiplicities, insertedKnots, insertedMultiplicities,
            numberOfPoles, numberOfKnots, tolerance, true);
    }

    public static void insertKnots(int degree, boolean periodic, int dimension, RangedArrayOfDoubles poles,
        RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, RangedArrayOfDoubles insertedKnots,
        RangedArrayOfInts insertedMultiplicities, RangedArrayOfDoubles newPoles, RangedArrayOfDoubles newKnots,
        RangedArrayOfInts newMultiplicities, double tolerance, boolean addMultiplicities)
    {
        KnotInserter inserter = new KnotInserter(degree, periodic, dimension, poles, knots, multiplicities, newPoles,
            newKnots, newMultiplicities);
        KnotInsertionCounts counts = traverseKnotInsertions(degree, periodic, knots, multiplicities, insertedKnots,
            insertedMultiplicities, tolerance, addMultiplicities, inserter);
        int seamMultiplicity = counts.getFirstMultiplicity();

        // copy the last poles and knots
        inserter.copyLastPolesAndKnots();

        // process the first-last knot
        // on periodic curves
        if (seamMultiplicity > 0) {
            int currentNewKnotIndex = newKnots.getLower();
            if (newMultiplicities.getValue(currentNewKnotIndex) + seamMultiplicity > degree) {
                seamMultiplicity = degree - newMultiplicities.getValue(currentNewKnotIndex);
            }
            if (seamMultiplicity > 0) {
                int length = degree - newMultiplicities.getValue(currentNewKnotIndex);
                int depth = seamMultiplicity;
                double[] localKnots = inserter.getLocalKnots();
                double[] localPoles = inserter.getLocalPoles();

                BSplineKnotAlgorithms.buildKnots(degree, currentNewKnotIndex, periodic, newKnots, newMultiplicities,
                    localKnots, 0);
                RangedArrayOfDoubles currentPoles = new RangedArrayOfDoubles(newPoles.getData(),
                    newPoles.getPosition(newPoles.getLower()), newPoles.getLower(),
                    newPoles.getUpper() - depth * dimension);
                buildDeBoorPoles(0, length, dimension, currentPoles, localPoles, 0);
                applyDeBoorScheme(newKnots.getValue(currentNewKnotIndex), degree, localKnots, 0,
                    dimension, localPoles, 0, depth, length);

                // copy the new poles
                // but rotate them with depth
                int targetPoleIndex = newPoles.getLower();

                for (int schemeIndex = depth; schemeIndex < length + depth; schemeIndex++) {
                    targetPoleIndex = copyPole(schemeIndex, length, depth, dimension, localPoles, 0,
                        targetPoleIndex, newPoles);
                }

                targetPoleIndex = newPoles.getUpper() - depth * dimension + 1;

                for (int schemeIndex = 0; schemeIndex < depth; schemeIndex++) {
                    targetPoleIndex = copyPole(schemeIndex, length, depth, dimension, localPoles, 0,
                        targetPoleIndex, newPoles);
                }

                newMultiplicities.setValue(newMultiplicities.getLower(),
                    newMultiplicities.getValue(newMultiplicities.getLower()) + depth);
                newMultiplicities.setValue(newMultiplicities.getUpper(),
                    newMultiplicities.getValue(newMultiplicities.getUpper()) + depth);
            }
        }
    }

    public static void insertKnots(int degree, boolean periodic, int dimension, RangedArrayOfDoubles poles,
        RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, RangedArrayOfDoubles insertedKnots,
        RangedArrayOfInts insertedMultiplicities, RangedArrayOfDoubles newPoles, RangedArrayOfDoubles newKnots,
        RangedArrayOfInts newMultiplicities, double tolerance)
    {
        insertKnots(degree, periodic, dimension, poles, knots, multiplicities, insertedKnots, insertedMultiplicities,
            newPoles, newKnots, newMultiplicities, tolerance, true);
    }

    public static <Point> void insertKnots(int degree, boolean periodic, RangedArray<Point> poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities, RangedArray<Point> newPoles,
        RangedArrayOfDoubles newWeights, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance, boolean addMultiplicities)
    {
        insertKnotsOfPoints(degree, periodic, poles, weights, knots, multiplicities, insertedKnots,
            insertedMultiplicities, newPoles, newWeights, newKnots, newMultiplicities, tolerance, addMultiplicities);
    }

    public static <Point> void insertKnots(int degree, boolean periodic, RangedArray<Point> poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities, RangedArray<Point> newPoles,
        RangedArrayOfDoubles newWeights, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance)
    {
        insertKnots(degree, periodic, poles, weights, knots, multiplicities, insertedKnots, insertedMultiplicities,
            newPoles, newWeights, newKnots, newMultiplicities, tolerance, true);
    }

    public static boolean removeKnot(int index, int multiplicity, int degree, boolean periodic, int dimension,
        RangedArrayOfDoubles poles, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles newPoles, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance)
    {
        int numberOfCopiedCoordinates;

        int removedKnotIndex = index;

        // protection
        int firstKnotIndex;
        int lastKnotIndex;
        if (periodic) {
            firstKnotIndex = knots.getLower();
            lastKnotIndex = knots.getUpper();
        } else {
            firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities) + 1;
            lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities) - 1;
        }
        if (index < firstKnotIndex) {
            return false;
        }
        if (index > lastKnotIndex) {
            return false;
        }

        if (periodic && (index == firstKnotIndex)) {
            removedKnotIndex = lastKnotIndex;
        }

        int depth = multiplicities.getValue(removedKnotIndex) - multiplicity;
        int length = degree - multiplicity;

        if (periodic) {
            // the knots that stay must be enough for the degree
            boolean isLastKnot = removedKnotIndex == lastKnotIndex;
            int sumOfMultiplicities = -depth;
            for (int knotIndex = firstKnotIndex; knotIndex < lastKnotIndex; knotIndex++) {
                sumOfMultiplicities += multiplicities.getValue(knotIndex);
            }
            int endMultiplicity = !isLastKnot ? multiplicities.getValue(firstKnotIndex) : multiplicity > 0
                ? multiplicity : multiplicities.getValue(firstKnotIndex + 1);
            if (sumOfMultiplicities <= 0 || sumOfMultiplicities + endMultiplicity <= degree || (multiplicity == 0 &&
                lastKnotIndex - firstKnotIndex < 2)) {
                return false;
            }
        }

        int numberOfKnots = (4 * degree);
        double[] localKnots = new double[numberOfKnots];
        int numberOfCoordinates = (2 * degree + 1) * dimension;
        double[] localPoles = new double[numberOfCoordinates];

        // build the knots for inverse De Boor scheme
        // the new sequence of knots
        // is obtained from the knots at index-1 and index
        BSplineKnotAlgorithms.buildKnots(degree, removedKnotIndex - 1, periodic, knots, multiplicities, localKnots,
            0);
        int firstPoleIndex = BSplineKnotAlgorithms.getPoleIndex(degree, removedKnotIndex - 1, periodic, multiplicities);
        BSplineKnotAlgorithms.buildKnots(degree, removedKnotIndex, periodic, knots, multiplicities, localKnots,
            2 * degree);

        firstPoleIndex += multiplicity;

        for (int localKnotIndex = 0; localKnotIndex < degree - multiplicity; localKnotIndex++) {
            localKnots[localKnotIndex] =
                localKnots[localKnotIndex + multiplicity];
        }

        for (int localKnotIndex = degree - multiplicity; localKnotIndex < 2 * degree; localKnotIndex++) {
            localKnots[localKnotIndex] = localKnots[2 * degree + localKnotIndex];
        }

        // build the poles for inverse De Boor scheme
        int[] sourcePoleIndex = {poles.getLower() + firstPoleIndex * dimension};

        for (int schemeIndex = 0; schemeIndex <= length + depth; schemeIndex++) {
            int localPoleIndex = dimension * getDeBoorIndex(schemeIndex, length, depth);

            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                localPoles[localPoleIndex + coordinate] =
                    poles.getValue(sourcePoleIndex[0] + coordinate);
            }
            sourcePoleIndex[0] += dimension;
            if (sourcePoleIndex[0] > poles.getUpper()) {
                sourcePoleIndex[0] = poles.getLower();
            }
        }

        // Inverse De Boor scheme
        boolean isRemoved = applyInverseDeBoorScheme(knots.getValue(removedKnotIndex), degree, localKnots,
            0, dimension, localPoles, 0, depth, length, tolerance);

        // copy the results
        if (isRemoved) {
            // poles
            sourcePoleIndex[0] = poles.getLower();
            int[] targetPoleIndex = {newPoles.getLower()};

            // unmodified poles before
            copy((firstPoleIndex + 1) * dimension, sourcePoleIndex, poles, targetPoleIndex, newPoles);

            // modified
            for (int schemeIndex = 1; schemeIndex <= length; schemeIndex++) {
                targetPoleIndex[0] = copyPole(schemeIndex, length, 0, dimension, localPoles, 0,
                    targetPoleIndex[0], newPoles);
            }
            sourcePoleIndex[0] += (length + depth) * dimension;

            // unmodified poles after
            if (sourcePoleIndex[0] != poles.getLower()) {
                numberOfCopiedCoordinates = poles.getUpper() - sourcePoleIndex[0] + 1;
                copy(numberOfCopiedCoordinates, sourcePoleIndex, poles, targetPoleIndex, newPoles);
            }

            // knots and multiplicities
            if (multiplicity > 0) {
                newKnots.assign(knots);
                newMultiplicities.assign(multiplicities);
                newMultiplicities.setValue(removedKnotIndex, multiplicity);
                if (periodic) {
                    if (removedKnotIndex == firstKnotIndex) {
                        newMultiplicities.setValue(lastKnotIndex, multiplicity);
                    }
                    if (removedKnotIndex == lastKnotIndex) {
                        newMultiplicities.setValue(firstKnotIndex, multiplicity);
                    }
                }
            } else {
                if (!periodic || (removedKnotIndex != firstKnotIndex && removedKnotIndex != lastKnotIndex)) {
                    for (int knotIndex = knots.getLower(); knotIndex < removedKnotIndex; knotIndex++) {
                        newKnots.setValue(knotIndex, knots.getValue(knotIndex));
                        newMultiplicities.setValue(knotIndex, multiplicities.getValue(knotIndex));
                    }

                    for (int knotIndex = removedKnotIndex + 1; knotIndex <= knots.getUpper(); knotIndex++) {
                        newKnots.setValue(knotIndex - 1, knots.getValue(knotIndex));
                        newMultiplicities.setValue(knotIndex - 1, multiplicities.getValue(knotIndex));
                    }
                } else {
                    // The interesting case of a periodic curve
                    // where the first and last knot is removed.
                    for (int knotIndex = firstKnotIndex; knotIndex < lastKnotIndex - 1; knotIndex++) {
                        newKnots.setValue(knotIndex, knots.getValue(knotIndex + 1));
                        newMultiplicities.setValue(knotIndex, multiplicities.getValue(knotIndex + 1));
                    }
                    newKnots.setValue(lastKnotIndex - 1, newKnots.getValue(firstKnotIndex) + knots.getValue(
                        lastKnotIndex) - knots.getValue(firstKnotIndex));
                    newMultiplicities.setValue(lastKnotIndex - 1, newMultiplicities.getValue(firstKnotIndex));
                }
            }
        }

        return isRemoved;
    }

    public static <Point> boolean removeKnot(int index, int multiplicity, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray<Point> newPoles, RangedArrayOfDoubles newWeights,
        RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities, double tolerance)
    {
        return removeKnotOfPoints(index, multiplicity, degree, periodic, poles, weights, knots, multiplicities,
            newPoles, newWeights, newKnots, newMultiplicities, tolerance);
    }

    /**
     * Set in <numberOfKnots> and <numberOfPoles> the number of Knots and
     * Poles of the NotPeriodic Curve identical at the
     * periodic curve with a degree <degree>, a
     * knots-distribution with Multiplicities <multiplicities>.
     */
    public static void prepareUnperiodize(int degree, RangedArrayOfInts multiplicities, int[] numberOfKnots,
        int[] numberOfPoles)
    {
        // initialize numberOfKnots and numberOfPoles
        numberOfKnots[0] = multiplicities.getLength();
        numberOfPoles[0] = -degree - 1;

        for (int knotIndex = multiplicities.getLower(); knotIndex <= multiplicities.getUpper(); knotIndex++) {
            numberOfPoles[0] += multiplicities.getValue(knotIndex);
        }

        // Add knots at the beginning of the curve to raise Multiplicities
        // to Degre + 1;
        int multiplicitySum = multiplicities.getValue(multiplicities.getLower());
        int wrappedKnotIndex = multiplicities.getUpper() - 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            numberOfPoles[0] += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex--;
            numberOfKnots[0]++;
        }
        // We must add exactly until degree + 1 ->
        //    Suppress the excedent.
        if (multiplicitySum > degree + 1) {
            numberOfPoles[0] -= multiplicitySum - degree - 1;
        }

        // Add knots at the end of the curve to raise Multiplicities
        // to Degre + 1;
        multiplicitySum = multiplicities.getValue(multiplicities.getUpper());
        wrappedKnotIndex = multiplicities.getLower() + 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            numberOfPoles[0] += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex++;
            numberOfKnots[0]++;
        }
        // We must add exactly until degree + 1 ->
        //    Suppress the excedent.
        if (multiplicitySum > degree + 1) {
            numberOfPoles[0] -= multiplicitySum - degree - 1;
        }
    }

    public static void unperiodize(int degree, int dimension, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles knots, RangedArrayOfDoubles poles, RangedArrayOfInts newMultiplicities,
        RangedArrayOfDoubles newKnots, RangedArrayOfDoubles newPoles)
    {
        int numberOfStartKnots = 0;
        // evaluation of index : number of knots to insert before knot(1) to
        // raise sum of multiplicities to <degree + 1>
        int multiplicitySum = multiplicities.getValue(multiplicities.getLower());
        int wrappedKnotIndex = multiplicities.getUpper() - 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex--;
            numberOfStartKnots++;
        }

        double period = knots.getValue(knots.getUpper()) - knots.getValue(knots.getLower());

        // set the 'interior' knots;
        for (int knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
            newKnots.setValue(knotIndex + numberOfStartKnots, knots.getValue(knotIndex));
            newMultiplicities.setValue(knotIndex + numberOfStartKnots, multiplicities.getValue(knotIndex));
        }

        // set the 'starting' knots;
        for (int knotIndex = 1; knotIndex <= numberOfStartKnots; knotIndex++) {
            newKnots.setValue(knotIndex, newKnots.getValue(knotIndex + knots.getLength() - 1) - period);
            newMultiplicities.setValue(knotIndex, newMultiplicities.getValue(knotIndex + knots.getLength() - 1));
        }
        newMultiplicities.setValue(1, newMultiplicities.getValue(1) - (multiplicitySum - degree - 1));

        // set the 'ending' knots;
        multiplicitySum = newMultiplicities.getValue(numberOfStartKnots + knots.getLength());

        for (int knotIndex = knots.getLength() + numberOfStartKnots + 1;
            knotIndex <= newKnots.getLength(); knotIndex++) {
            newKnots.setValue(knotIndex, newKnots.getValue(knotIndex - knots.getLength() + 1) + period);
            newMultiplicities.setValue(knotIndex, newMultiplicities.getValue(knotIndex - knots.getLength() + 1));
            multiplicitySum += newMultiplicities.getValue(knotIndex - knots.getLength() + 1);
        }
        newMultiplicities.setValue(newMultiplicities.getLength(),
            newMultiplicities.getValue(newMultiplicities.getLength()) - (multiplicitySum - degree - 1));

        for (int coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
            newPoles.setValue(coordinateIndex, poles.getValue((coordinateIndex - 1) % poles.getLength() + 1));
        }
    }

    public static <Point> void unperiodize(int degree, RangedArrayOfInts multiplicities, RangedArrayOfDoubles knots,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfInts newMultiplicities,
        RangedArrayOfDoubles newKnots, RangedArray<Point> newPoles, RangedArrayOfDoubles newWeights)
    {
        unperiodizePoints(degree, multiplicities, knots, poles, weights, newMultiplicities, newKnots, newPoles,
            newWeights);
    }

    public static void trim(int degree, boolean periodic, int dimension, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArrayOfDoubles poles, double firstParameter, double lastParameter,
        RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities, RangedArrayOfDoubles newPoles)
    {
        int[] numberOfPoles = {0};
        int[] numberOfKnots = {0};
        double[] trimKnotArray = {firstParameter, lastParameter};
        int[] trimMultiplicityArray = {degree, degree};
        RangedArrayOfDoubles trimKnots = new RangedArrayOfDoubles(trimKnotArray, 0, 1, 2);
        RangedArrayOfInts trimMultiplicities = new RangedArrayOfInts(trimMultiplicityArray, 0, 1, 2);
        if (!(prepareInsertKnots(degree, periodic, knots, multiplicities, trimKnots, trimMultiplicities, numberOfPoles,
            numberOfKnots, Math.ulp(firstParameter), false))) {
            throw new IndexOutOfBoundsException();
        }

        RangedArrayOfDoubles refinedPoles = new RangedArrayOfDoubles(1, numberOfPoles[0] * dimension);
        RangedArrayOfDoubles refinedKnots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts refinedMultiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);

        //
        // do not allow the multiplicities to Add : they must be less than degree
        //
        insertKnots(degree, periodic, dimension, poles, knots, multiplicities, trimKnots, trimMultiplicities,
            refinedPoles, refinedKnots, refinedMultiplicities, Math.ulp(firstParameter), false);

        // find in refinedPoles the index of the pole corresponding to U1
        int[] firstKnotIndex = {0};
        double[] newFirstParameter = new double[1];
        BSplineKnotAlgorithms.locateParameter(degree, refinedKnots, refinedMultiplicities, firstParameter, periodic,
            refinedKnots.getLower(), refinedKnots.getUpper(), firstKnotIndex, newFirstParameter);
        int firstCoordinateIndex = BSplineKnotAlgorithms.getPoleIndex(degree, firstKnotIndex[0], periodic,
            refinedMultiplicities);
        firstCoordinateIndex *= dimension;

        for (int coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
            newPoles.setValue(coordinateIndex, refinedPoles.getValue(firstCoordinateIndex + coordinateIndex));
        }

        for (int knotIndex = 1; knotIndex <= newKnots.getLength(); knotIndex++) {
            newKnots.setValue(knotIndex, refinedKnots.getValue(firstKnotIndex[0] + knotIndex - 1));
            newMultiplicities.setValue(knotIndex, refinedMultiplicities.getValue(firstKnotIndex[0] + knotIndex - 1));
        }
        newMultiplicities.setValue(1, Math.min(degree, newMultiplicities.getValue(1)) + 1);
        newMultiplicities.setValue(newMultiplicities.getLength(), Math.min(degree,
            newMultiplicities.getValue(newMultiplicities.getLength())) + 1);
    }

    public static <Point> void trim(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray<Point> poles, RangedArrayOfDoubles weights, double firstParameter,
        double lastParameter, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        RangedArray<Point> newPoles, RangedArrayOfDoubles newWeights)
    {
        trimPoints(degree, periodic, knots, multiplicities, poles, weights, firstParameter, lastParameter, newKnots,
            newMultiplicities, newPoles, newWeights);
    }

    /**
     * Performs the De Boor algorithm at parameter <U> with
     * the given <degree> and the array of <knots> on the
     * poles <poles> of dimension <dimension>. The schema
     * is computed until level <depth> on a basis of
     * <length+1> poles.
     *
     * * knots is an array of reals of length:
     *
     * <length> + <degree>
     *
     * * poles is an array of reals of length:
     *
     * (2 * <length> + 1) * <dimension>
     *
     * The poles values must be set in the array at the
     * positions.
     *
     * 0..dimension,
     *
     * 2 * dimension ..
     * 3 * dimension
     *
     * 4 * dimension ..
     * 5 * dimension
     *
     * ...
     *
     * The results are found in the array poles depending
     * on the depth. (See the method copyPole).
     */
    private static void applyDeBoorScheme(double parameter, int degree, double[] knots, int knotsOffset, int dimension,
        double[] poles, int polesOffset, int depth, int length)
    {
        //
        // Compute the values
        //
        //  P(i,j) (U).
        //
        // for i = 0 to depth,
        // j = 0 to length - i
        //
        //  The De Boor scheme is :
        //
        //  P(0,j) = pole(j)
        //  P(i,j) = x * P(i-1,j) + (1-x) * P(i-1,j+1)
        //
        //    where x = (knot(i+j+degree) - U) / (knot(i+j+degree) - knot(i+j))
        //
        //
        //  The values are stored in the array poles
        //  They are alternatively written if the odd and even positions.
        //
        //  The successives contents of the array are
        //   ***** means uninitialised, l = degree + length
        //
        //  P(0,0) ****** P(0,1) ...... P(0,l-1) ******** P(0,l)
        //  P(0,0) P(1,0) P(0,1) ...... P(0,l-1) P(1,l-1) P(0,l)
        //  P(0,0) P(1,0) P(2,0) ...... P(2,l-1) P(1,l-1) P(0,l)
        //
        double[] knotArray = knots;
        int knotArrayOffset = knotsOffset;
        double[] rowStart = poles;
        int rowStartOffset = polesOffset - 2 * dimension;
        // the steps of recursion
        for (int step = 0; step < depth; step++) {
            rowStartOffset += dimension;
            double[] pole = rowStart;
            int poleOffset = rowStartOffset;
            // compute the new row of poles
            for (int column = step; column < length; column++) {
                poleOffset += 2 * dimension;
                // coefficient
                double leftWeight = (knotArray[knotArrayOffset + column + degree - step] - parameter) / (
                    knotArray[knotArrayOffset + column + degree - step] - knotArray[knotArrayOffset + column]);
                double rightWeight = 1. - leftWeight;
                // Value
                // P(i,j) = X * P(i-1,j) + (1-X) * P(i-1,j+1)
                for (int coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[poleOffset + coordinate] = leftWeight * pole[poleOffset + coordinate - dimension] +
                        rightWeight * pole[poleOffset + coordinate + dimension];
                }
            }
        }
    }

    /**
     * Compute the content of Pole before the applyDeBoorScheme.
     * This method is used to remove poles.
     *
     * U is the poles to remove, knots should contains the
     * knots of the curve after knot removal.
     *
     * The first and last poles do not change, the other
     * poles are computed by averaging two possible values.
     * The distance between the two possible poles is
     * computed, if it is higher than <tolerance> False is
     * returned.
     */
    private static boolean applyInverseDeBoorScheme(double parameter, int degree, double[] knots, int knotsOffset,
        int dimension, double[] poles, int polesOffset, int depth, int length, double tolerance)
    {
        // do the De Boor scheme reverted.
        double[] knotArray = knots;
        int knotArrayOffset = knotsOffset;
        double rebuiltCoordinate;
        double leftWeight;
        double rightWeight;
        double[] rowStart = poles;
        int rowStartOffset = polesOffset + (depth - 1) * dimension;

        // Test the special case length = 1
        // only verification of the central point
        if (length == 1) {
            leftWeight = (knotArray[knotArrayOffset + degree] - parameter) / (knotArray[knotArrayOffset + degree] -
                knotArray[knotArrayOffset]);
            rightWeight = 1. - leftWeight;

            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                rebuiltCoordinate = leftWeight * rowStart[rowStartOffset + coordinate] + rightWeight * rowStart[
                    rowStartOffset + coordinate + 2 * dimension];
                if (Math.abs(rebuiltCoordinate - rowStart[rowStartOffset + coordinate + dimension]) > tolerance) {
                    return false;
                }
            }
            return true;
        }

        // General case
        // the steps of recursion
        for (int step = depth - 1; step >= 0; step--) {
            rowStartOffset -= dimension;
            double[] pole = rowStart;
            int poleOffset = rowStartOffset;

            // first step from left to right
            for (int column = step; column < length - 1; column++) {
                poleOffset += 2 * dimension;

                leftWeight = (knotArray[knotArrayOffset + column + degree - step] - parameter) / (
                    knotArray[knotArrayOffset + column + degree - step] - knotArray[knotArrayOffset + column]);
                rightWeight = 1. - leftWeight;

                for (int coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[poleOffset + coordinate + dimension] =
                        (pole[poleOffset + coordinate] - leftWeight * pole[poleOffset + coordinate - dimension]) /
                        rightWeight;
                }
            }

            // second step from right to left
            poleOffset += 4 * dimension;
            int halfLength = (length - 1 + step) / 2;
            //
            // only do half of the way from right to left
            // otherwise it start degenerating because of
            // overflows
            //
            for (int column = length - 1; column > halfLength; column--) {
                poleOffset -= 2 * dimension;

                // coefficient
                leftWeight = (knotArray[knotArrayOffset + column + degree - step] - parameter) / (
                    knotArray[knotArrayOffset + column + degree - step] - knotArray[knotArrayOffset + column]);
                rightWeight = 1. - leftWeight;

                for (int coordinate = 0; coordinate < dimension; coordinate++) {
                    rebuiltCoordinate = (pole[poleOffset + coordinate] - rightWeight * pole[poleOffset + coordinate +
                        dimension]) / leftWeight;
                    if (Math.abs(rebuiltCoordinate - pole[poleOffset + coordinate - dimension]) > tolerance) {
                        return false;
                    }
                    pole[poleOffset + coordinate - dimension] += rebuiltCoordinate;
                    pole[poleOffset + coordinate - dimension] /= 2.;
                }
            }
        }
        return true;
    }

    /**
     * Copy in <localPoles> poles for the De Boor scheme of <dimension>.
     * Starting from <index> * <dimension>, copy
     * <length+1> poles.
     */
    private static void buildDeBoorPoles(int index, int length, int dimension, RangedArrayOfDoubles poles,
        double[] localPoles, int localPolesOffset)
    {
        double[] localPole = localPoles;
        int localPoleOffset = localPolesOffset;
        int sourceIndex = poles.getLower() + index * dimension;

        for (int poleIndex = 0; poleIndex < length + 1; poleIndex++) {
            for (int coordinate = 0; coordinate < dimension; coordinate++) {
                localPole[localPoleOffset + coordinate] = poles.getValue(sourceIndex);
                sourceIndex++;
                if (sourceIndex > poles.getUpper()) {
                    sourceIndex = poles.getLower();
                }
            }
            localPoleOffset += 2 * dimension;
        }
    }

    /**
     * Returns the index in the De Boor result array of the
     * poles <index>. If the De Boor algorithm was perform
     * with <length> and <depth>.
     */
    private static int getDeBoorIndex(int index, int length, int depth)
    {
        if (index <= depth) {
            return index;
        }
        if (index <= length) {
            return 2 * index - depth;
        }
        return length + index - depth;
    }

    /**
     * Copy the pole at position <index> in the De Boor
     * scheme of dimension <dimension> to <position> in
     * the array <poles>. <position> is updated.
     */
    private static int copyPole(int index, int length, int depth, int dimension, double[] localPoles,
        int localPolesOffset, int targetIndex, RangedArrayOfDoubles poles)
    {
        double[] pole = localPoles;
        int poleOffset = localPolesOffset + getDeBoorIndex(index, length, depth) * dimension;

        for (int coordinate = 0; coordinate < dimension; coordinate++) {
            poles.setValue(targetIndex, pole[poleOffset + coordinate]);
            targetIndex++;
        }
        if (targetIndex > poles.getUpper()) {
            targetIndex = poles.getLower();
        }
        return targetIndex;
    }

    /**
     * Sizing and insertion must group the same knots. Compare each request with the first
     * knot in its group because equality within a tolerance is not transitive.
     */
    private static KnotInsertionCounts traverseKnotInsertions(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities,
        double tolerance, boolean addMultiplicities, KnotInsertion insertion)
    {
        KnotInsertionCounts counts = new KnotInsertionCounts(BSplineKnotAlgorithms.getNumberOfPoles(degree, periodic,
            multiplicities), knots.getLength(), 0);
        int oldKnotIndex = knots.getLower() - 1;
        double lastKnot = 0.0;
        int lastMultiplicity = 0;
        boolean hasLastKnot = false;
        boolean isOldKnot = false;
        for (int insertedIndex = insertedKnots.getLower(); insertedIndex <= insertedKnots.getUpper(); ++insertedIndex) {
            double knot = insertedKnots.getValue(insertedIndex);
            double knotTolerance = Math.max(tolerance, Math.ulp(knot));
            int multiplicity = getRequestedMultiplicity(insertedMultiplicities, insertedIndex, degree);
            while (insertedIndex < insertedKnots.getUpper() &&
                Math.abs(knot - insertedKnots.getValue(insertedIndex + 1)) <= knotTolerance) {
                ++insertedIndex;
                int nextMultiplicity = getRequestedMultiplicity(insertedMultiplicities, insertedIndex, degree);
                multiplicity = addMultiplicities ? multiplicity + Math.min(degree - multiplicity, nextMultiplicity)
                    : Math.max(multiplicity, nextMultiplicity);
            }

            while (oldKnotIndex < knots.getUpper() && knots.getValue(oldKnotIndex + 1) - knot <= knotTolerance) {
                ++oldKnotIndex;
                lastKnot = knots.getValue(oldKnotIndex);
                lastMultiplicity = multiplicities.getValue(oldKnotIndex);
                hasLastKnot = true;
                isOldKnot = true;
            }
            boolean isSameKnot = hasLastKnot && Math.abs(knot - lastKnot) <= knotTolerance;
            int length = degree;
            int depth = multiplicity;
            if (isSameKnot) {
                length = Math.max(0, degree - lastMultiplicity);
                depth = addMultiplicities ? Math.min(multiplicity, length) : Math.max(0,
                    multiplicity - lastMultiplicity);
            }
            if (isSameKnot && isOldKnot && periodic && (oldKnotIndex == knots.getLower() ||
                oldKnotIndex == knots.getUpper())) {
                // Both ends represent the same periodic knot. Insert it once after the traversal.
                if (counts.getFirstMultiplicity() == 0) {
                    counts.setFirstMultiplicity(depth);
                }
                depth = 0;
            }

            insertion.insert(oldKnotIndex, knot, isSameKnot, length, depth);
            if (depth == 0) {
                continue;
            }
            counts.setNumberOfPoles(counts.getNumberOfPoles() + depth);
            if (isSameKnot) {
                lastMultiplicity += depth;
            } else {
                counts.setNumberOfKnots(counts.getNumberOfKnots() + 1);
                lastKnot = knot;
                lastMultiplicity = depth;
                hasLastKnot = true;
                isOldKnot = false;
            }
        }
        counts.setNumberOfPoles(counts.getNumberOfPoles() + counts.getFirstMultiplicity());
        return counts;
    }

    private static int getRequestedMultiplicity(RangedArrayOfInts insertedMultiplicities, int index, int degree)
    {
        return Math.max(0, Math.min(insertedMultiplicities != null ? insertedMultiplicities.getValue(index) : 1,
            degree));
    }

    private static void copy(int numberOfElements, int[] oldIndex, RangedArrayOfDoubles oldPoles, int[] newIndex,
        RangedArrayOfDoubles newPoles)
    {
        // reset the index in the range for periodicity
        oldIndex[0] = oldPoles.getLower() + (oldIndex[0] - oldPoles.getLower()) % (oldPoles.getUpper() -
            oldPoles.getLower() + 1);

        newIndex[0] = newPoles.getLower() + (newIndex[0] - newPoles.getLower()) % (newPoles.getUpper() -
            newPoles.getLower() + 1);

        // copy
        for (int step = 1; step <= numberOfElements; step++) {
            newPoles.setValue(newIndex[0], oldPoles.getValue(oldIndex[0]));
            oldIndex[0]++;
            if (oldIndex[0] > oldPoles.getUpper()) {
                oldIndex[0] = oldPoles.getLower();
            }
            newIndex[0]++;
            if (newIndex[0] > newPoles.getUpper()) {
                newIndex[0] = newPoles.getLower();
            }
        }
    }

    /**
     * Removes a knot from the B-spline curve
     * @param index index of the knot to remove
     * @param multiplicity multiplicity of the knot
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @param newPoles resulting poles after knot removal
     * @param newWeights resulting weights
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param tolerance tolerance for knot removal
     * @returns true if knot removal was successful
     */
    private static <Point> boolean removeKnotOfPoints(int index, int multiplicity, int degree, boolean periodic,
        RangedArray<Point> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray<Point> newPoles, RangedArrayOfDoubles newWeights,
        RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities, double tolerance)
    {
        boolean rational = weights != null;
        int dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        if (!(removeKnot(index, multiplicity, degree, periodic, dimension, poleCoordinates, knots, multiplicities,
            newPoleCoordinates, newKnots, newMultiplicities, tolerance))) {
            return false;
        }

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
        return true;
    }

    /**
     * Inserts an array of knots and multiplicities into the B-spline curve
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param knots original knot sequence
     * @param multiplicities original multiplicities
     * @param insertedKnots knots to be inserted
     * @param insertedMultiplicities multiplicities of knots to be inserted
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param tolerance tolerance for knot comparison
     * @param addMultiplicities whether to add or replace knots
     */
    private static <Point> void insertKnotsOfPoints(int degree, boolean periodic, RangedArray<Point> poles,
        RangedArrayOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities, RangedArray<Point> newPoles,
        RangedArrayOfDoubles newWeights, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance, boolean addMultiplicities)
    {
        boolean rational = weights != null;
        int dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        insertKnots(degree, periodic, dimension, poleCoordinates, knots, multiplicities, insertedKnots,
            insertedMultiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance, addMultiplicities);

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    /**
     * Converts a periodic B-spline curve to non-periodic
     * @param degree degree of the B-spline
     * @param multiplicities original multiplicities
     * @param knots original knot sequence
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param newMultiplicities resulting multiplicities
     * @param newKnots resulting knot sequence
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     */
    private static <Point> void unperiodizePoints(int degree, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles knots, RangedArray<Point> poles, RangedArrayOfDoubles weights,
        RangedArrayOfInts newMultiplicities, RangedArrayOfDoubles newKnots, RangedArray<Point> newPoles,
        RangedArrayOfDoubles newWeights)
    {
        boolean rational = weights != null;
        int dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        unperiodize(degree, dimension, multiplicities, knots, poleCoordinates, newMultiplicities, newKnots,
            newPoleCoordinates);

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    /**
     * Trims the B-spline curve to a parameter range
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param knots original knot sequence
     * @param multiplicities original multiplicities
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param firstParameter start parameter for trimming
     * @param lastParameter end parameter for trimming
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     */
    private static <Point> void trimPoints(int degree, boolean periodic, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray<Point> poles, RangedArrayOfDoubles weights, double firstParameter,
        double lastParameter, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        RangedArray<Point> newPoles, RangedArrayOfDoubles newWeights)
    {
        boolean rational = weights != null;
        int dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        trim(degree, periodic, dimension, knots, multiplicities, poleCoordinates, firstParameter, lastParameter,
            newKnots, newMultiplicities, newPoleCoordinates);

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }
}
