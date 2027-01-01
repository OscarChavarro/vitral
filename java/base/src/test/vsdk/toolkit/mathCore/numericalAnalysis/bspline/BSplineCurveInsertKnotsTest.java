package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import java.util.Arrays;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class BSplineCurveInsertKnotsTest
{
    private static final int THE_DEGREE = 3;
    private static final double THE_PI = 3.141592653589793;
    private static final double THE_TOLERANCE = 8.881784197001252e-16;

    /** The middle knot is one ulp below PI, as in the failing insertion. */
    private static void setInsertionKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        boolean periodic)
    {
        for (int offset = 0; offset < knots.size(); offset++) {
            knots.setAt(offset, 2.0 * THE_PI * offset / 22);
            multiplicities.setAt(offset, 1);
        }
        knots.setAt(11, Math.nextAfter(THE_PI, 0.0));
        knots.setAt(22, 2.0 * THE_PI);
        if (!periodic) {
            multiplicities.setAt(0, THE_DEGREE + 1);
            multiplicities.setAt(22, THE_DEGREE + 1);
        }
    }

    /** Checks the raw 2D interface, including the output arrays used by the curve wrappers. */
    private static void checkInsertion(RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities,
        boolean addMultiplicities, boolean periodic, int expectedKnots, int expectedPoles)
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 23);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, 23);
        setInsertionKnots(knots, multiplicities, periodic);
        int oldNumberOfPoles = BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, periodic, multiplicities);
        RangedArrayOfDoubles poles = new RangedArrayOfDoubles(1, 2 * oldNumberOfPoles);
        for (int index = poles.getLower(); index <= poles.getUpper(); index++) {
            poles.setValue(index, index);
        }

        int[] poleCount = {0};
        int[] knotCount = {0};
        assertThat(BSplineCurveKnotModification.prepareInsertKnots(THE_DEGREE, periodic, knots, multiplicities,
            insertedKnots, insertedMultiplicities, poleCount, knotCount, THE_TOLERANCE, addMultiplicities)).isTrue();
        int numberOfPoles = poleCount[0];
        int numberOfKnots = knotCount[0];
        assertThat(numberOfKnots).isEqualTo(expectedKnots);
        assertThat(numberOfPoles).isEqualTo(expectedPoles);

        // Keep guard elements outside the declared result bounds. Unchecked writes in
        // a build without precondition checks remain inside this storage and fail the assertions.
        RangedArrayOfDoubles knotStorage = new RangedArrayOfDoubles(1, numberOfKnots + THE_DEGREE + 1);
        RangedArrayOfInts multiplicityStorage = new RangedArrayOfInts(1, knotStorage.getLength());
        RangedArrayOfDoubles poleStorage = new RangedArrayOfDoubles(1, 2 * numberOfPoles + 2 * (THE_DEGREE + 1));
        knotStorage.init(Double.NaN);
        multiplicityStorage.init(-1);
        poleStorage.init(Double.NaN);
        RangedArrayOfDoubles newKnots =
            new RangedArrayOfDoubles(knotStorage.getData(), knotStorage.getPosition(1), 1, numberOfKnots);
        RangedArrayOfInts newMultiplicities =
            new RangedArrayOfInts(multiplicityStorage.getData(), multiplicityStorage.getPosition(1), 1, numberOfKnots);
        RangedArrayOfDoubles newPoles =
            new RangedArrayOfDoubles(poleStorage.getData(), poleStorage.getPosition(1), 1, 2 * numberOfPoles);
        BSplineCurveKnotModification.insertKnots(THE_DEGREE, periodic, 2, poles, knots, multiplicities, insertedKnots,
            insertedMultiplicities, newPoles, newKnots, newMultiplicities, THE_TOLERANCE, addMultiplicities);

        int writtenKnots = 0;
        for (int index = knotStorage.getLower(); index <= knotStorage.getUpper(); index++) {
            if (Double.isFinite(knotStorage.getValue(index))) {
                writtenKnots++;
            }
            if (index > numberOfKnots) {
                assertThat(knotStorage.getValue(index)).isNaN();
                assertThat(multiplicityStorage.getValue(index)).isEqualTo(-1);
            }
        }
        assertThat(writtenKnots).isEqualTo(numberOfKnots);
        for (int index = newKnots.getLower(); index <= newKnots.getUpper(); index++) {
            assertThat(newKnots.getValue(index)).isFinite();
            assertThat(newMultiplicities.getValue(index)).isGreaterThan(0);
            if (index > newKnots.getLower()) {
                assertThat(newKnots.getValue(index)).isGreaterThan(newKnots.getValue(index - 1));
            }
        }
        assertThat(BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, periodic, newMultiplicities))
            .isEqualTo(numberOfPoles);
        for (int index = poleStorage.getLower(); index <= poleStorage.getUpper(); index++) {
            if (index <= newPoles.getUpper()) {
                assertThat(poleStorage.getValue(index)).isFinite();
            } else {
                assertThat(poleStorage.getValue(index)).isNaN();
            }
        }

        RangedArray<Vector2Dd> oldPoints = new RangedArray<>(1, oldNumberOfPoles);
        RangedArray<Vector2Dd> newPoints = new RangedArray<>(1, numberOfPoles);
        for (int index = 1; index <= oldNumberOfPoles; index++) {
            oldPoints.setValue(index, new Vector2Dd(poles.getValue(2 * index - 1), poles.getValue(2 * index)));
        }
        for (int index = 1; index <= numberOfPoles; index++) {
            newPoints.setValue(index, new Vector2Dd(newPoles.getValue(2 * index - 1), newPoles.getValue(2 * index)));
        }

        // The poles are at most 50. This allows roundoff from cubic insertion and
        // evaluation while detecting changed geometry or wrapped pole writes.
        for (int sample = 0; sample <= 64; sample++) {
            double parameter = 2.0 * THE_PI * sample / 64;
            Vector2Dd oldPoint = computePoint(parameter, periodic, oldPoints, knots, multiplicities);
            Vector2Dd newPoint = computePoint(parameter, periodic, newPoints, newKnots, newMultiplicities);
            assertThat(Vector2Dd.distance(oldPoint, newPoint)).as("U=%s", parameter).isCloseTo(0.0, within(1.0e-11));
        }
        for (int index = insertedKnots.getLower(); index <= insertedKnots.getUpper(); index++) {
            double parameter = insertedKnots.getValue(index);
            Vector2Dd oldPoint = computePoint(parameter, periodic, oldPoints, knots, multiplicities);
            Vector2Dd newPoint = computePoint(parameter, periodic, newPoints, newKnots, newMultiplicities);
            assertThat(Vector2Dd.distance(oldPoint, newPoint)).isCloseTo(0.0, within(1.0e-11));
        }
    }

    private static <Point> Point computePoint(double parameter, boolean periodic, RangedArray<Point> poles,
        RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        return BSplineCurveAlgorithms.computePoint(
            parameter, 0, THE_DEGREE, periodic, poles, null, knots, multiplicities);
    }

    @Test
    void InsertKnots_NontransitiveTolerance_CountsAndGeometry()
    {
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(1, 2);
        RangedArrayOfInts insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 23, 27);
    }

    @Test
    void InsertKnots_SecondKnotUlpScan_CountsAndGeometry()
    {
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(-1, 0);
        RangedArrayOfInts insertedMultiplicities = new RangedArrayOfInts(-1, 0);
        insertedKnots.init(THE_PI);
        insertedMultiplicities.init(THE_DEGREE);
        for (int offset = 0; offset <= 8; offset++) {
            for (boolean isPeriodic : new boolean[] {false, true}) {
                for (boolean addMultiplicities : new boolean[] {false, true}) {
                    int numberOfKnots = offset <= 2 ? 23 : 24;
                    int numberOfPoles = (isPeriodic ? 24 : 27) + (offset <= 2 ? 0 : 3);
                    checkInsertion(insertedKnots, insertedMultiplicities, addMultiplicities, isPeriodic, numberOfKnots,
                        numberOfPoles);
                }
            }
            insertedKnots.setValue(0, Math.nextAfter(insertedKnots.getValue(0), Double.POSITIVE_INFINITY));
        }
    }

    @Test
    void InsertKnots_GroupMultiplicities_MaximumAndSum()
    {
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(1, 2);
        RangedArrayOfInts insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.setValue(1, 1);
        insertedMultiplicities.setValue(2, THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 23, 27);
        checkInsertion(insertedKnots, insertedMultiplicities, true, false, 23, 27);
        checkInsertion(insertedKnots, null, false, false, 23, 25);
        checkInsertion(insertedKnots, null, true, false, 23, 27);
        insertedMultiplicities.setValue(1, -1);
        insertedMultiplicities.setValue(2, 0);
        checkInsertion(insertedKnots, insertedMultiplicities, true, false, 23, 25);
        insertedKnots.setValue(2, THE_PI + 0.1);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 24, 30);
    }

    @Test
    void InsertKnots_PeriodicEndpoints_CountOnce()
    {
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(1, 2);
        RangedArrayOfInts insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, 0.0);
        insertedKnots.setValue(2, 2.0 * THE_PI);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, true, 23, 24);
        insertedMultiplicities.init(1);
        checkInsertion(insertedKnots, insertedMultiplicities, true, true, 23, 23);
    }

    @Test
    void PrepareInsertKnots_DecreasingWithinGroup_Rejects()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 23);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, 23);
        setInsertionKnots(knots, multiplicities, false);
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(1, 3);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, Math.nextAfter(THE_PI, Double.POSITIVE_INFINITY));
        insertedKnots.setValue(3, THE_PI);
        assertThat(BSplineCurveKnotModification.prepareInsertKnots(THE_DEGREE, false, knots, multiplicities,
            insertedKnots, null, new int[1], new int[1], THE_TOLERANCE, false)).isFalse();
    }

    @Test
    void InsertKnots_NontransitiveTolerance_BothDirections()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 23);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, 23);
        setInsertionKnots(knots, multiplicities, false);
        RangedArrayOfDoubles insertedKnots = new RangedArrayOfDoubles(1, 2);
        RangedArrayOfInts insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.init(THE_DEGREE);
        int[] poleCount = {0};
        int[] knotCount = {0};
        assertThat(BSplineCurveKnotModification.prepareInsertKnots(THE_DEGREE, false, knots, multiplicities,
            insertedKnots, insertedMultiplicities, poleCount, knotCount, THE_TOLERANCE, false)).isTrue();
        int numberOfPoles = poleCount[0];
        int numberOfKnots = knotCount[0];
        assertThat(numberOfPoles).isEqualTo(27);
        assertThat(numberOfKnots).isEqualTo(23);
        for (boolean isUDirection : new boolean[] {false, true}) {
            RangedArray2D<Vector3Dd> poles =
                new RangedArray2D<>(1, isUDirection ? 25 : 2, 1, isUDirection ? 2 : 25);
            RangedArray2D<Vector3Dd> newPoles =
                new RangedArray2D<>(1, isUDirection ? numberOfPoles : 2, 1, isUDirection ? 2 : numberOfPoles);
            for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    int along = isUDirection ? row : column;
                    int across = isUDirection ? column : row;
                    poles.setValue(row, column, new Vector3Dd(2 * along - 1, 2 * along, across));
                }
            }
            RangedArrayOfDoubles knotStorage = new RangedArrayOfDoubles(1, numberOfKnots + THE_DEGREE + 1);
            RangedArrayOfInts multiplicityStorage = new RangedArrayOfInts(1, knotStorage.getLength());
            knotStorage.init(Double.NaN);
            multiplicityStorage.init(-1);
            RangedArrayOfDoubles newKnots =
                new RangedArrayOfDoubles(knotStorage.getData(), knotStorage.getPosition(1), 1, numberOfKnots);
            RangedArrayOfInts newMultiplicities = new RangedArrayOfInts(
                multiplicityStorage.getData(), multiplicityStorage.getPosition(1), 1, numberOfKnots);
            BSplineSurfaceKnotModification.insertKnots(isUDirection, THE_DEGREE, false, poles, null, knots,
                multiplicities, insertedKnots, insertedMultiplicities, newPoles, null, newKnots, newMultiplicities,
                THE_TOLERANCE, false);
            for (int index = numberOfKnots + 1; index <= knotStorage.getUpper(); index++) {
                assertThat(knotStorage.getValue(index)).isNaN();
                assertThat(multiplicityStorage.getValue(index)).isEqualTo(-1);
            }
            assertThat(BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, false, newMultiplicities))
                .isEqualTo(numberOfPoles);
            RangedArray<Vector3Dd> oldRow = new RangedArray<>(1, 25);
            RangedArray<Vector3Dd> newRow = new RangedArray<>(1, numberOfPoles);
            for (int across = 1; across <= 2; across++) {
                for (int index = 1; index <= 25; index++) {
                    oldRow.setValue(index, isUDirection ? poles.getValue(index, across)
                        : poles.getValue(across, index));
                }
                for (int index = 1; index <= numberOfPoles; index++) {
                    newRow.setValue(
                        index, isUDirection ? newPoles.getValue(index, across) : newPoles.getValue(across, index));
                }
                for (int sample = 0; sample <= 32; sample++) {
                    double parameter = 2.0 * THE_PI * sample / 32;
                    Vector3Dd oldPoint = computePoint(parameter, false, oldRow, knots, multiplicities);
                    Vector3Dd newPoint = computePoint(parameter, false, newRow, newKnots, newMultiplicities);
                    assertThat(oldPoint.distance(newPoint)).isCloseTo(0.0, within(1.0e-11));
                }
            }
        }
    }

    @Test
    void PeriodicInsertionAcrossEpsilonChangeKeepsSeamMultiplicity()
    {
        RangedArrayOfDoubles knots = NurbsTestDirection.toArray(0.0, 2.0, 4.0, 6.0, 8.0);
        RangedArrayOfInts multiplicities = NurbsTestDirection.toArray(1, 1, 1, 1, 1);
        RangedArrayOfDoubles insertedKnots = NurbsTestDirection.toArray(1.0 - 2.220446049250313e-16, 1.0);
        int[] numberOfPoles = {0};
        int[] numberOfKnots = {0};
        assertThat(BSplineCurveKnotModification.prepareInsertKnots(
            3, true, knots, multiplicities, insertedKnots, null, numberOfPoles, numberOfKnots, 0.0, true)).isTrue();
        assertThat(numberOfKnots[0]).isEqualTo(6);
        assertThat(numberOfPoles[0]).isEqualTo(6);
        RangedArrayOfDoubles poles = RangedArrayOfDoubles.filled(1, 4, 1.0);
        RangedArrayOfDoubles newPoles = new RangedArrayOfDoubles(1, numberOfPoles[0]);
        RangedArrayOfDoubles newKnots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts newMultiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);
        BSplineCurveKnotModification.insertKnots(3, true, 1, poles, knots, multiplicities, insertedKnots, null,
            newPoles, newKnots, newMultiplicities, 0.0, true);
        assertThat(newMultiplicities.getFirst()).isEqualTo(1);
        assertThat(newMultiplicities.getValue(2)).isEqualTo(2);
        assertThat(newMultiplicities.getLast()).isEqualTo(1);
    }

    @Test
    void DegreeZeroRepeatedRequestsPreservePoleCount()
    {
        int[] numberOfPoles = {0};
        int[] numberOfKnots = {0};
        assertThat(BSplineCurveKnotModification.prepareInsertKnots(0, false, NurbsTestDirection.toArray(0.0, 1.0),
            NurbsTestDirection.toArray(1, 1), NurbsTestDirection.toArray(0.5, 0.5), null, numberOfPoles, numberOfKnots,
            0.0, false)).isTrue();
        assertThat(numberOfKnots[0]).isEqualTo(2);
        assertThat(numberOfPoles[0]).isEqualTo(1);
    }

    @Test
    void InsertKnots_DifferentLowerBounds_SamePoles()
    {
        RangedArrayOfDoubles knots = NurbsTestDirection.toArray(0.0, 1.0, 2.0);
        RangedArrayOfInts multiplicities = NurbsTestDirection.toArray(4, 1, 4);
        RangedArrayOfDoubles insertedKnots = NurbsTestDirection.toArray(0.5, 1.5);
        RangedArrayOfDoubles poles = NurbsTestDirection.toArray(1.0, 4.0, 2.0, 7.0, 3.0);
        double[] expectedPoles = {1.0, 2.5, 3.5, 3.3125, 5.75, 5.0, 3.0};
        for (int polesLower = 0; polesLower <= 2; polesLower++) {
            // The elements around the result detect a write in a wrong place
            double[] storage = new double[11];
            Arrays.fill(storage, -1.0);
            RangedArrayOfDoubles newPoles = new RangedArrayOfDoubles(storage, 2, polesLower, polesLower + 6);
            BSplineCurveKnotModification.insertKnots(3, false, 1, poles, knots, multiplicities, insertedKnots, null,
                newPoles, new RangedArrayOfDoubles(1, 5), new RangedArrayOfInts(1, 5), 0.0, true);
            for (int index = 0; index < storage.length; index++) {
                double expected = index >= 2 && index <= 8 ? expectedPoles[index - 2] : -1.0;
                assertThat(storage[index]).as("lower bound %d, element %d", polesLower, index)
                    .isCloseTo(expected, within(1e-14));
            }
        }
    }
}
