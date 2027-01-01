package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.List;
import java.util.NoSuchElementException;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsSurface;
import vsdk.toolkit.environment.geometry.curve.nurbs.InvalidNurbsSegmentException;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class NurbsSurfaceChangeTest
{
    private static final double TOLERANCE = 1e-9;

    private static final NurbsTestDirection QUADRATIC =
        new NurbsTestDirection(2, new double[] {0.0, 1.0, 3.0}, new int[] {3, 1, 3}, false);
    private static final NurbsTestDirection CUBIC = new NurbsTestDirection(3, new double[] {0.0, 1.0, 2.0, 3.0, 4.0},
        new int[] {4, 1, 1, 1, 4}, false);
    private static final NurbsTestDirection PERIODIC_CUBIC =
        new NurbsTestDirection(3, new double[] {0.0, 1.0, 2.0, 3.0, 4.0, 5.0}, new int[] {1, 1, 1, 1, 1, 1}, true);

    private record Bounds(double uFirst, double uLast, double vFirst, double vLast)
    {
        static Bounds of(NurbsSurface surface)
        {
            double[] uFirst = {0.0};
            double[] uLast = {0.0};
            double[] vFirst = {0.0};
            double[] vLast = {0.0};
            surface.computeBounds(uFirst, uLast, vFirst, vLast);
            return new Bounds(uFirst[0], uLast[0], vFirst[0], vLast[0]);
        }
    }

    /** Both surfaces have the same points in a rectangle of the parameters. */
    private static void expectSameShape(NurbsSurface expected, NurbsSurface surface, Bounds bounds)
    {
        double greatestDistance = 0.0;
        for (int uSample = 0; uSample <= 14; uSample++) {
            for (int vSample = 0; vSample <= 14; vSample++) {
                double uParameter = bounds.uFirst() + (bounds.uLast() - bounds.uFirst()) * uSample / 14.0;
                double vParameter = bounds.vFirst() + (bounds.vLast() - bounds.vFirst()) * vSample / 14.0;
                double distance = surface.evaluatePoint(uParameter, vParameter)
                    .distance(expected.evaluatePoint(uParameter, vParameter));
                if (!(distance <= greatestDistance)) {
                    greatestDistance = distance;
                }
            }
        }
        assertThat(greatestDistance).isLessThanOrEqualTo(TOLERANCE);
    }

    private static void expectSameShape(NurbsSurface expected, NurbsSurface surface)
    {
        expectSameShape(expected, surface, Bounds.of(expected));
    }

    /**
     * Surface with a direction under test, that is the one of u or the one of v, and its operations: each test is the
     * same for both.
     * The other direction is quadratic.
     */
    private static class DirectionSurface extends SampleNurbsSurface
    {
        private final boolean inU;

        DirectionSurface(NurbsTestDirection direction, boolean inU, int rationalMode)
        {
            super(inU ? direction : QUADRATIC, inU ? QUADRATIC : direction,
                (rationalMode & 1) != 0, (rationalMode & 2) != 0);
            this.inU = inU;
        }

        int getDegree()
        {
            return inU ? getUDegree() : getVDegree();
        }

        int getNumberOfPoles()
        {
            return inU ? getNumberOfUPoles() : getNumberOfVPoles();
        }

        int getNumberOfKnots()
        {
            return inU ? getNumberOfUKnots() : getNumberOfVKnots();
        }

        double getKnot(int index)
        {
            return inU ? getUKnot(index) : getVKnot(index);
        }

        int getMultiplicity(int index)
        {
            return inU ? getUMultiplicity(index) : getVMultiplicity(index);
        }

        RangedArrayOfDoubles getFlatKnots()
        {
            return inU ? getUKnotSequence() : getVKnotSequence();
        }

        boolean isPeriodic()
        {
            return inU ? isUPeriodic() : isVPeriodic();
        }

        double getFirst()
        {
            return inU ? Bounds.of(this).uFirst() : Bounds.of(this).vFirst();
        }

        double getLast()
        {
            return inU ? Bounds.of(this).uLast() : Bounds.of(this).vLast();
        }

        /** The point of a parameter of the direction, and of a fixed one of the other. */
        Vector3Dd evaluate(double parameter)
        {
            return inU ? evaluatePoint(parameter, 0.7) : evaluatePoint(0.7, parameter);
        }

        /** The bounds, with another interval in the direction. */
        Bounds getBoundsWith(double first, double last)
        {
            Bounds bounds = Bounds.of(this);
            return inU ? new Bounds(first, last, bounds.vFirst(), bounds.vLast())
                : new Bounds(bounds.uFirst(), bounds.uLast(), first, last);
        }

        void increase(int degree)
        {
            if (inU) {
                increaseDegree(degree, 2);
            } else {
                increaseDegree(2, degree);
            }
        }

        void insert(double parameter, int multiplicity, boolean addMultiplicities)
        {
            if (inU) {
                insertUKnot(parameter, multiplicity, 0.0, addMultiplicities);
            } else {
                insertVKnot(parameter, multiplicity, 0.0, addMultiplicities);
            }
        }

        void insert(double parameter, int multiplicity)
        {
            insert(parameter, multiplicity, true);
        }

        boolean remove(int index, int multiplicity, double tolerance)
        {
            return inU ? removeUKnot(index, multiplicity, tolerance) : removeVKnot(index, multiplicity, tolerance);
        }

        void increaseMultiplicities(int first, int last, int multiplicity)
        {
            if (inU) {
                increaseUMultiplicity(first, last, multiplicity);
            } else {
                increaseVMultiplicity(first, last, multiplicity);
            }
        }

        void incrementMultiplicities(int first, int last, int step)
        {
            if (inU) {
                incrementUMultiplicity(first, last, step);
            } else {
                incrementVMultiplicity(first, last, step);
            }
        }

        void reverse()
        {
            if (inU) {
                reverseU();
            } else {
                reverseV();
            }
        }

        double getReversed(double parameter)
        {
            return inU ? getUReversedParameter(parameter) : getVReversedParameter(parameter);
        }

        void cut(double first, double last, boolean onlyIfNeeded)
        {
            Bounds bounds = getBoundsWith(first, last);
            if (onlyIfNeeded) {
                checkAndSegment(bounds.uFirst(), bounds.uLast(), bounds.vFirst(), bounds.vLast());
            } else {
                segment(bounds.uFirst(), bounds.uLast(), bounds.vFirst(), bounds.vLast());
            }
        }

        void cut(double first, double last)
        {
            cut(first, last, false);
        }

        void setPeriodic()
        {
            if (inU) {
                setUPeriodic();
            } else {
                setVPeriodic();
            }
        }

        void setNotPeriodic()
        {
            if (inU) {
                setUNotPeriodic();
            } else {
                setVNotPeriodic();
            }
        }

        void setOrigin(int index)
        {
            if (inU) {
                setUOrigin(index);
            } else {
                setVOrigin(index);
            }
        }

        void setKnot(int index, double value)
        {
            if (inU) {
                setUKnot(index, value);
            } else {
                setVKnot(index, value);
            }
        }

        void setKnot(int index, double value, int multiplicity)
        {
            if (inU) {
                setUKnot(index, value, multiplicity);
            } else {
                setVKnot(index, value, multiplicity);
            }
        }

        void setKnots(RangedArrayOfDoubles values)
        {
            if (inU) {
                setUKnots(values);
            } else {
                setVKnots(values);
            }
        }
    }

    private interface SampleFunction
    {
        void accept(NurbsTestDirection direction, boolean inU, int rationalMode);
    }

    /**
     * Calls a function with the arguments of a DirectionSurface: each direction as u and as v, without weights and with
     * them.
     */
    private static void forEachSample(List<NurbsTestDirection> directions, SampleFunction function)
    {
        for (NurbsTestDirection direction : directions) {
            for (boolean inU : new boolean[] {true, false}) {
                for (int rationalMode = 0; rationalMode < 4; rationalMode++) {
                    function.accept(direction, inU, rationalMode);
                }
            }
        }
    }

    @Test
    void IncreaseDegreeKeepsTheShape()
    {
        forEachSample(List.of(NurbsTestReference.getNurbsTestDirections().get(2), CUBIC, PERIODIC_CUBIC),
            (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.increase(5);
            assertThat(surface.getDegree()).isEqualTo(5);
            assertThat(surface.getNumberOfKnots()).isEqualTo(original.getNumberOfKnots());
            assertThat(surface.getMultiplicity(2)).isEqualTo(original.getMultiplicity(2) + 2);
            assertThat(surface.isURational()).isEqualTo(original.isURational());
            assertThat(surface.isVRational()).isEqualTo(original.isVRational());
            expectSameShape(original, surface);
            assertThatThrownBy(() -> surface.increase(4)).isInstanceOf(InvalidBSplineException.class);
            assertThatThrownBy(() -> surface.increase(NurbsSurface.getMaximumDegree() + 1))
                .isInstanceOf(InvalidBSplineException.class);
        });
    }

    @Test
    void InsertedKnotsCanBeRemoved()
    {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            double parameter = surface.getFirst() + 0.37 * (surface.getLast() - surface.getFirst());
            surface.insert(parameter, direction.degree());
            assertThat(surface.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles() + direction.degree());
            expectSameShape(original, surface);

            int knotIndex = 1;
            while (surface.getKnot(knotIndex) != parameter) {
                knotIndex++;
            }
            assertThat(surface.remove(knotIndex, 0, TOLERANCE)).isTrue();
            assertThat(surface.getNumberOfKnots()).isEqualTo(original.getNumberOfKnots());
            assertThat(surface.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
            expectSameShape(original, surface);
        });
    }

    @Test
    void RemoveKnotOnlyChangesTheShapeWithinTheTolerance()
    {
        forEachSample(List.of(CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            assertThat(surface.remove(3, 0, 1e-3)).isFalse();
            assertThat(surface.getNumberOfKnots()).isEqualTo(5);
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), surface);
            assertThat(surface.remove(3, 1, 0.0)).isTrue(); // it has that multiplicity already
            assertThat(surface.remove(3, -1, 0.0)).isTrue();
            assertThat(surface.remove(3, 0, 1000.0)).isTrue();
            assertThat(surface.getNumberOfKnots()).isEqualTo(4);
            assertThat(surface.getNumberOfPoles()).isEqualTo(6);
            assertThatThrownBy(() -> surface.remove(1, 0, 1000.0)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.remove(4, 0, 1000.0)).isInstanceOf(IndexOutOfBoundsException.class);
        });
    }

    @Test
    void MultiplicitiesAreAddedOrReached()
    {
        forEachSample(List.of(CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.insert(2.0, 1, false);
            assertThat(surface.getMultiplicity(3)).isEqualTo(1);
            surface.insert(2.0, 1, true);
            assertThat(surface.getMultiplicity(3)).isEqualTo(2);
            surface.incrementMultiplicities(2, 4, 1);
            assertThat(surface.getMultiplicity(2)).isEqualTo(2);
            assertThat(surface.getMultiplicity(3)).isEqualTo(3);
            assertThat(surface.getMultiplicity(4)).isEqualTo(2);
            if (inU) {
                surface.increaseUMultiplicity(2, 3);
            } else {
                surface.increaseVMultiplicity(2, 3);
            }
            assertThat(surface.getMultiplicity(2)).isEqualTo(3);
            surface.increaseMultiplicities(2, 4, 3);
            assertThat(inU ? surface.getUKnotDistribution() : surface.getVKnotDistribution())
                .isEqualTo(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER);
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), surface);
            assertThatThrownBy(() -> surface.insert(-1.0, 1)).isInstanceOf(InvalidBSplineException.class);
            assertThatThrownBy(() -> surface.insert(5.0, 1)).isInstanceOf(InvalidBSplineException.class);
        });
    }

    @Test
    void ReverseGoesThroughTheSamePoints()
    {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.reverse();
            for (double parameter : NurbsTestReference.getNurbsTestParameters(original.getFlatKnots(),
                direction.degree())) {
                assertThat(surface.evaluate(original.getReversed(parameter)).distance(original.evaluate(parameter)))
                    .as("parameter %s", parameter).isLessThanOrEqualTo(TOLERANCE);
            }
            surface.reverse();
            expectSameShape(original, surface);
        });
    }

    @Test
    void ExchangeUVTransposesTheSurface()
    {
        SampleNurbsSurface original = new SampleNurbsSurface(CUBIC, PERIODIC_CUBIC, true, false);
        SampleNurbsSurface surface = new SampleNurbsSurface(CUBIC, PERIODIC_CUBIC, true, false);
        surface.exchangeUV();
        assertThat(surface.isUPeriodic()).isTrue();
        assertThat(surface.isVPeriodic()).isFalse();
        assertThat(surface.isURational()).isEqualTo(original.isVRational());
        assertThat(surface.isVRational()).isEqualTo(original.isURational());
        for (double uParameter : new double[] {0.3, 2.0, 3.9}) {
            for (double vParameter : new double[] {0.1, 2.5, 4.8}) {
                assertThat(surface.evaluatePoint(vParameter, uParameter)
                    .distance(original.evaluatePoint(uParameter, vParameter))).isLessThanOrEqualTo(TOLERANCE);
            }
        }
        surface.exchangeUV();
        expectSameShape(original, surface);
    }

    @Test
    void SegmentKeepsTheShapeOfTheInterval()
    {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            double first = original.getFirst();
            double length = original.getLast() - first;
            double[][] ends = {{0.2, 0.7}, {0.0, 0.5}, {0.5, 1.0}, {0.0, 1.0}};
            for (double[] interval : ends) {
                double start = first + interval[0] * length;
                double end = first + interval[1] * length;
                DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
                surface.cut(start, end);
                assertThat(surface.isPeriodic()).isFalse();
                assertThat(surface.getFirst()).isCloseTo(start, within(1e-14));
                assertThat(surface.getLast()).isCloseTo(end, within(1e-14));
                assertThat(surface.getMultiplicity(1)).isEqualTo(direction.degree() + 1);
                expectSameShape(original, surface, original.getBoundsWith(start, end));
            }
        });
    }

    @Test
    void SegmentOfAPeriodicDirectionCanCrossTheSeam()
    {
        forEachSample(List.of(PERIODIC_CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            assertThatThrownBy(() -> surface.cut(0.0, 5.1)).isInstanceOf(InvalidNurbsSegmentException.class);
            assertThatThrownBy(() -> surface.cut(2.0, 1.0)).isInstanceOf(InvalidNurbsSegmentException.class);
            expectSameShape(original, surface);

            surface.cut(3.5, 6.5);
            assertThat(surface.getLast() - surface.getFirst()).isCloseTo(3.0, within(1e-14));
            expectSameShape(original, surface, original.getBoundsWith(3.5, 6.5));

            DirectionSurface whole = new DirectionSurface(direction, inU, rationalMode);
            whole.cut(0.0, 5.0, true);
            assertThat(whole.isPeriodic()).isTrue(); // it is not cut
            expectSameShape(original, whole);
        });
    }

    @Test
    void SegmentOfAPeriodicDirectionKeepsTheParameters()
    {
        double[][] ends = {{1.0, 3.0}, {5.0, 7.0}, {6.0, 8.0}, {6.3, 9.1}, {7.2, 12.2}, {10.0, 15.0}, {-2.0, 1.0},
            {-4.5, -2.5}, {-5.0, 0.0}};
        forEachSample(List.of(PERIODIC_CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            for (double[] interval : ends) {
                for (boolean onlyIfNeeded : new boolean[] {false, true}) {
                    DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
                    surface.cut(interval[0], interval[1], onlyIfNeeded);
                    assertThat(surface.isPeriodic()).isFalse();
                    assertThat(surface.getFirst()).isCloseTo(interval[0], within(1e-14));
                    assertThat(surface.getLast()).isCloseTo(interval[1], within(1e-14));
                    expectSameShape(original, surface, original.getBoundsWith(interval[0], interval[1]));
                }
            }
        });
    }

    @Test
    void SegmentThatStartsAtTheFirstKnotWithinTheToleranceStaysInItsPeriod()
    {
        forEachSample(List.of(PERIODIC_CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            for (double start : new double[] {-1e-10, 0.0, 1e-10}) {
                DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
                Bounds bounds = original.getBoundsWith(start, 2.5);
                surface.segment(bounds.uFirst(), bounds.uLast(), bounds.vFirst(), bounds.vLast(), 1e-9, 1e-9);
                assertThat(surface.getFirst()).isCloseTo(0.0, within(2e-10));
                assertThat(surface.getLast()).isCloseTo(2.5, within(2e-10));
                for (double parameter : new double[] {0.1, 1.2, 2.4}) {
                    assertThat(surface.evaluate(parameter).distance(original.evaluate(parameter)))
                        .as("parameter %s", parameter).isLessThanOrEqualTo(1e-8);
                }
            }
        });
    }

    @Test
    void MultiplicitiesOfKnotsOutOfTheDomainAreRejected()
    {
        // the knots of the domain of the third one are the ones from 4 to 7
        for (NurbsTestDirection direction : List.of(CUBIC, PERIODIC_CUBIC,
            NurbsTestReference.getNurbsTestDirections().get(3))) {
            forEachSample(List.of(direction), (sample, inU, rationalMode) -> {
                DirectionSurface surface = new DirectionSurface(sample, inU, rationalMode);
                int first = inU ? surface.getFirstUKnotIndex() : surface.getFirstVKnotIndex();
                int last = inU ? surface.getLastUKnotIndex() : surface.getLastVKnotIndex();
                for (int index : new int[] {-1, 0, first - 1, last + 1, last + 20}) {
                    assertThatThrownBy(() -> {
                        if (inU) {
                            surface.increaseUMultiplicity(index, 2);
                        } else {
                            surface.increaseVMultiplicity(index, 2);
                        }
                    }).isInstanceOf(IndexOutOfBoundsException.class);
                    assertThatThrownBy(() -> surface.incrementMultiplicities(index, index, 1))
                        .isInstanceOf(IndexOutOfBoundsException.class);
                }
                assertThatThrownBy(() -> surface.increaseMultiplicities(first, last + 1, 2))
                    .isInstanceOf(IndexOutOfBoundsException.class);
                assertThatThrownBy(() -> surface.incrementMultiplicities(first - 1, last, 1))
                    .isInstanceOf(IndexOutOfBoundsException.class);
                expectSameShape(new DirectionSurface(sample, inU, rationalMode), surface);
                surface.increaseMultiplicities(first, last, 2);
                assertThat(surface.getMultiplicity(first + 1)).isEqualTo(2);
                expectSameShape(new DirectionSurface(sample, inU, rationalMode), surface);
            });
        }
    }

    @Test
    void WeightsOutOfTheGridAreRejected()
    {
        for (boolean rational : new boolean[] {false, true}) {
            // 4 rows and 7 columns
            SampleNurbsSurface surface = new SampleNurbsSurface(QUADRATIC, CUBIC, rational, rational);
            assertThatCode(() -> surface.getWeight(4, 7)).doesNotThrowAnyException();
            assertThatThrownBy(() -> surface.getWeight(0, 1)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.getWeight(5, 1)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.getWeight(1, 0)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.getWeight(1, 8)).isInstanceOf(IndexOutOfBoundsException.class);
        }
    }

    @Test
    void APeriodicDirectionCanBeOpenedAndClosedAgain()
    {
        forEachSample(List.of(PERIODIC_CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.setNotPeriodic();
            assertThat(surface.isPeriodic()).isFalse();
            expectSameShape(original, surface);
            surface.setNotPeriodic();
            expectSameShape(original, surface);
            surface.setPeriodic();
            assertThat(surface.isPeriodic()).isTrue();
            assertThat(surface.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
            expectSameShape(original, surface);
        });
    }

    @Test
    void OriginMovesToAnotherKnot()
    {
        forEachSample(List.of(PERIODIC_CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            for (int knotIndex = 1; knotIndex <= 6; knotIndex++) {
                DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
                surface.setOrigin(knotIndex);
                assertThat(surface.getFirst()).isEqualTo(knotIndex - 1.0);
                assertThat(surface.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
                expectSameShape(original, surface, original.getBoundsWith(0.0, 10.0));
            }
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            assertThatThrownBy(() -> surface.setOrigin(0)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.setOrigin(7)).isInstanceOf(IndexOutOfBoundsException.class);
            DirectionSurface open = new DirectionSurface(CUBIC, inU, rationalMode);
            assertThatThrownBy(() -> open.setOrigin(2)).isInstanceOf(NoSuchElementException.class);
        });
    }

    @Test
    void KnotsChangeTheParameter()
    {
        forEachSample(List.of(CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.setKnots(NurbsTestDirection.toArray(10.0, 12.0, 14.0, 16.0, 18.0));
            for (double parameter : new double[] {0.0, 0.7, 2.2, 4.0}) {
                assertThat(surface.evaluate(10.0 + 2.0 * parameter).distance(original.evaluate(parameter)))
                    .isLessThanOrEqualTo(TOLERANCE);
            }
            surface.setKnot(2, 13.0);
            assertThat(surface.getKnot(2)).isEqualTo(13.0);
            assertThat(surface.getFlatKnots().getValue(5)).isEqualTo(13.0);
            surface.setKnot(2, 11.0, 3);
            assertThat(surface.getKnot(2)).isEqualTo(11.0);
            assertThat(surface.getMultiplicity(2)).isEqualTo(3);

            RangedArrayOfDoubles someKnots = new RangedArrayOfDoubles(3, 4);
            someKnots.setValue(3, 13.0);
            someKnots.setValue(4, 17.0);
            surface.setKnots(someKnots);
            assertThat(surface.getKnot(2)).isEqualTo(11.0);
            assertThat(surface.getKnot(3)).isEqualTo(13.0);
            assertThat(surface.getKnot(4)).isEqualTo(17.0);

            assertThatThrownBy(() -> surface.setKnot(2, 13.0)).isInstanceOf(InvalidBSplineException.class);
            assertThatThrownBy(() -> surface.setKnot(0, 1.0)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.setKnot(6, 20.0)).isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> surface.setKnots(NurbsTestDirection.toArray(0.0, 1.0, 1.0, 3.0, 4.0)))
                .isInstanceOf(InvalidBSplineException.class);
            assertThatThrownBy(() -> surface.setKnots(NurbsTestDirection.toArray(10.0, 12.0, 14.0, 16.0, 18.0, 20.0)))
                .isInstanceOf(IndexOutOfBoundsException.class);
            someKnots.setValue(3, 11.0); // the one of the knot 2
            assertThatThrownBy(() -> surface.setKnots(someKnots)).isInstanceOf(InvalidBSplineException.class);
            assertThat(surface.getKnot(3)).isEqualTo(13.0);
        });
    }

    @Test
    void KnotsThatDecreaseAreRejected()
    {
        SampleNurbsSurface surface = new SampleNurbsSurface(CUBIC, CUBIC, false, false);
        assertThatThrownBy(() -> surface.setUKnots(NurbsTestDirection.toArray(0.0, 2.0, 1.0, 3.0, 4.0)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> surface.setVKnots(NurbsTestDirection.toArray(4.0, 3.0, 2.0, 1.0, 0.0)))
            .isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void PolesAndWeightsOfAPoint()
    {
        SampleNurbsSurface surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        assertThat(surface.getWeights()).isNull();
        surface.setPole(2, 3, new Vector3Dd(1.0, 2.0, 3.0), 4.0);
        assertThat(surface.getPole(2, 3).z()).isEqualTo(3.0);
        assertThat(surface.getWeight(2, 3)).isEqualTo(4.0);
        assertThat(surface.getWeight(3, 2)).isEqualTo(1.0);
        assertThat(surface.isURational()).isTrue();
        assertThat(surface.isVRational()).isTrue();
        assertThat(surface.evaluatePoint(0.6, 1.3).distance(NurbsTestReference.derivative(surface, 0.6, 1.3, 0, 0)))
            .isLessThanOrEqualTo(TOLERANCE);
        surface.setWeight(2, 3, 1.0);
        assertThat(surface.isURational()).isFalse();
        assertThat(surface.isVRational()).isFalse();

        assertThatThrownBy(() -> surface.setWeight(0, 1, 2.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setWeight(1, 8, 2.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setWeight(1, 1, 0.0)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> surface.setWeight(1, 1, -1.0)).isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void SetPoleOutOfTheGridIsRejected()
    {
        SampleNurbsSurface surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        assertThatThrownBy(() -> surface.setPole(1, 8, new Vector3Dd(0.0, 0.0, 0.0)))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setPole(2, 0, new Vector3Dd(0.0, 0.0, 0.0)))
            .isInstanceOf(IndexOutOfBoundsException.class);
    }

    @Test
    void RowsAndColumnsOfPolesAndWeights()
    {
        SampleNurbsSurface surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false); // 4 rows and 7 columns
        RangedArray<Vector3Dd> row = RangedArray.filled(1, 7, new Vector3Dd(1.0, 1.0, 1.0));
        RangedArray<Vector3Dd> column = RangedArray.filled(2, 3, new Vector3Dd(2.0, 2.0, 2.0));
        surface.setPoleRow(1, row, RangedArrayOfDoubles.filled(1, 7, 2.0));
        assertThat(surface.getPole(1, 7).x()).isEqualTo(1.0);
        assertThat(surface.getWeight(1, 7)).isEqualTo(2.0);
        assertThat(surface.isURational()).isFalse(); // all the weights of each row are equal
        assertThat(surface.isVRational()).isTrue();
        Vector3Dd kept = surface.getPole(4, 5);
        surface.setPoleColumn(5, column, RangedArrayOfDoubles.filled(2, 3, 3.0));
        assertThat(surface.getPole(1, 5).x()).isEqualTo(1.0);
        assertThat(surface.getPole(2, 5).x()).isEqualTo(2.0);
        assertThat(surface.getPole(3, 5).x()).isEqualTo(2.0);
        assertThat(surface.getPole(4, 5).distance(kept)).isEqualTo(0.0);
        assertThat(surface.getWeight(3, 5)).isEqualTo(3.0);
        assertThat(surface.isURational()).isTrue();

        assertThatThrownBy(() -> surface.setPoleRow(0, row)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setPoleRow(5, row)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setPoleColumn(8, column)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.setPoleColumn(1, row))
            .isInstanceOf(InvalidBSplineException.class); // longer than a column
        assertThatThrownBy(() -> surface.setWeightRow(1, RangedArrayOfDoubles.filled(1, 7, 0.0)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> surface.setWeightColumn(0, RangedArrayOfDoubles.filled(1, 4, 2.0)))
            .isInstanceOf(IndexOutOfBoundsException.class);
    }

    private static NurbsSurface build(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights)
    {
        return new NurbsSurface(poles, weights, QUADRATIC.getKnots(), CUBIC.getKnots(), QUADRATIC.getMultiplicities(),
            CUBIC.getMultiplicities(), 2, 3);
    }

    @Test
    void ConstructorsRejectDataThatDoNotMatch()
    {
        SampleNurbsSurface sample = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        RangedArray2DOfDoubles weights = RangedArray2DOfDoubles.filled(1, 4, 1, 7, 2.0);
        assertThatCode(() -> build(sample.getPoles(), weights)).doesNotThrowAnyException();
        assertThatThrownBy(() -> build(sample.getPoles(), RangedArray2DOfDoubles.filled(1, 3, 1, 7, 2.0)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> build(sample.getPoles(), RangedArray2DOfDoubles.filled(1, 4, 1, 6, 2.0)))
            .isInstanceOf(InvalidBSplineException.class);
        weights.setValue(4, 7, 0.0);
        assertThatThrownBy(() -> build(sample.getPoles(), weights)).isInstanceOf(InvalidBSplineException.class);
        Vector3Dd origin = new Vector3Dd(0.0, 0.0, 0.0);
        weights.setValue(4, 7, 2.0);
        assertThatThrownBy(() -> build(RangedArray2D.filled(1, 5, 1, 7, origin), weights))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> build(RangedArray2D.filled(1, 4, 1, 8, origin), weights))
            .isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void TransformMovesEveryPoint()
    {
        Matrix4x4d matrix = new Matrix4x4d().translation(1.0, -2.0, 3.0)
            .multiply(new Matrix4x4d().scale(2.0, 3.0, -1.0));
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) -> {
            DirectionSurface original = new DirectionSurface(direction, inU, rationalMode);
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            surface.transform(matrix);
            for (double parameter : NurbsTestReference.getNurbsTestParameters(original.getFlatKnots(),
                direction.degree())) {
                assertThat(surface.evaluate(parameter).distance(matrix.multiply(original.evaluate(parameter))))
                    .as("parameter %s", parameter).isLessThanOrEqualTo(TOLERANCE);
            }
        });
    }

    @Test
    void ACopyIsIndependent()
    {
        forEachSample(List.of(CUBIC), (direction, inU, rationalMode) -> {
            DirectionSurface surface = new DirectionSurface(direction, inU, rationalMode);
            NurbsSurface copy = surface.copy();
            surface.setPole(1, 1, new Vector3Dd(50.0, 50.0, 50.0), 9.0);
            surface.increaseDegree(5, 5);
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), copy);
        });
    }
}
