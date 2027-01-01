package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.NoSuchElementException;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsCurve;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class NurbsCurveModificationTest
{
    private static final double TOLERANCE = 1e-9;

    /** Both curves have the same points in an interval of the parameters. */
    private static void expectSameShape(NurbsCurve expected, NurbsCurve curve, double first, double last)
    {
        double greatestDistance = 0.0;
        double farthest = first;
        for (int sample = 0; sample <= 40; sample++) {
            double parameter = first + (last - first) * sample / 40.0;
            double distance = curve.evaluatePoint(parameter).distance(expected.evaluatePoint(parameter));
            if (!(distance <= greatestDistance)) {
                greatestDistance = distance;
                farthest = parameter;
            }
        }
        assertThat(greatestDistance).as("at " + farthest).isLessThanOrEqualTo(TOLERANCE);
    }

    private static void expectSameShape(NurbsCurve expected, NurbsCurve curve)
    {
        assertThat(curve.getFirstParameter()).isCloseTo(expected.getFirstParameter(), within(1e-14));
        assertThat(curve.getLastParameter()).isCloseTo(expected.getLastParameter(), within(1e-14));
        expectSameShape(expected, curve, expected.getFirstParameter(), expected.getLastParameter());
    }

    private interface SampleFunction
    {
        void accept(NurbsTestDirection direction, boolean rational);
    }

    /** Calls a function with each direction, with weights and without them. */
    private static void forEachSample(SampleFunction function)
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            for (boolean rational : new boolean[] {false, true}) {
                function.accept(direction, rational);
            }
        }
    }

    private static final NurbsTestDirection CUBIC = new NurbsTestDirection(3, new double[] {0.0, 1.0, 2.0, 3.0, 4.0},
        new int[] {4, 1, 1, 1, 4}, false);
    private static final NurbsTestDirection PERIODIC_CUBIC =
        new NurbsTestDirection(3, new double[] {0.0, 1.0, 2.0, 3.0, 4.0, 5.0}, new int[] {1, 1, 1, 1, 1, 1}, true);

    @Test
    void IncreaseDegreeKeepsTheShapeAndTheContinuity()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            for (int step : new int[] {1, 3}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                curve.increaseDegree(direction.degree() + step);
                assertThat(curve.getDegree()).isEqualTo(direction.degree() + step);
                assertThat(curve.isRational()).isEqualTo(rational);
                assertThat(curve.isPeriodic()).isEqualTo(direction.periodic());
                expectSameShape(original, curve);
                int maximumOrder = original.getContinuity() == ContinuityOrder.CONTINUITY_CN ? 0 : direction.degree();
                for (int order = 0; order <= maximumOrder; order++) {
                    assertThat(curve.hasContinuityOrder(order)).as("order %s", order)
                        .isEqualTo(original.hasContinuityOrder(order));
                }
            }
        });
    }

    @Test
    void IncreaseDegreeOfAPeriodicCurveWithSymmetricKnots()
    {
        for (int[] multiplicities : new int[][] {{1, 1, 1, 1, 1}, {2, 1, 1, 1, 2}, {1, 2, 1, 2, 1}, {2, 2, 2, 2, 2}}) {
            NurbsTestDirection direction = new NurbsTestDirection(2, new double[] {0.0, 1.0, 2.0, 3.0, 4.0},
                multiplicities, true);
            SampleNurbsCurve original = new SampleNurbsCurve(direction, true);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, true);
            curve.increaseDegree(4);
            assertThat(curve.isPeriodic()).isTrue();
            assertThat(curve.getMultiplicity(2)).isEqualTo(multiplicities[1] + 2);
            expectSameShape(original, curve);
        }
    }

    @Test
    void IncreaseDegreeOfAPeriodicCurveWithAsymmetricKnots()
    {
        for (int[] multiplicities : new int[][] {{2, 1, 1, 2, 2}, {2, 2, 1, 1, 2}}) {
            NurbsTestDirection direction = new NurbsTestDirection(2, new double[] {0.0, 1.0, 2.0, 3.0, 4.0},
                multiplicities, true);
            SampleNurbsCurve original = new SampleNurbsCurve(direction, false);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, false);
            curve.increaseDegree(3);
            expectSameShape(original, curve);
        }
    }

    @Test
    void MultiplicitiesOfKnotsOutOfTheDomainAreRejected()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            int first = curve.getFirstUKnotIndex();
            int last = curve.getLastUKnotIndex();
            for (int index : new int[] {-1, 0, first - 1, last + 1, last + 20}) {
                assertThatThrownBy(() -> curve.increaseMultiplicity(index, 2))
                    .isInstanceOf(IndexOutOfBoundsException.class);
                assertThatThrownBy(() -> curve.incrementMultiplicity(index, index, 1))
                    .isInstanceOf(IndexOutOfBoundsException.class);
            }
            assertThatThrownBy(() -> curve.increaseMultiplicity(first, last + 1, 2))
                .isInstanceOf(IndexOutOfBoundsException.class);
            assertThatThrownBy(() -> curve.incrementMultiplicity(first - 1, last, 1))
                .isInstanceOf(IndexOutOfBoundsException.class);
            assertThat(curve.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
            expectSameShape(original, curve);
        });
    }

    @Test
    void IncreaseDegreeHasLimits()
    {
        SampleNurbsCurve original = new SampleNurbsCurve(CUBIC, true);
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, true);
        assertThatThrownBy(() -> curve.increaseDegree(2)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.increaseDegree(NurbsCurve.getMaximumDegree() + 1))
            .isInstanceOf(InvalidBSplineException.class);
        assertThat(curve.getDegree()).isEqualTo(3);
        curve.increaseDegree(NurbsCurve.getMaximumDegree());
        assertThat(curve.getDegree()).isEqualTo(25);
        expectSameShape(original, curve);
    }

    @Test
    void InsertedKnotsKeepTheShape()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            double first = curve.getFirstParameter();
            double length = curve.getLastParameter() - first;
            curve.insertKnot(first + 0.37 * length);
            curve.insertKnot(first + 0.81 * length, direction.degree());
            assertThat(curve.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles() + 1 + direction.degree());
            assertThat(curve.getNumberOfKnots()).isEqualTo(original.getNumberOfKnots() + 2);
            expectSameShape(original, curve);
        });
    }

    private static int insertAt2(NurbsCurve curve, int multiplicity, boolean addMultiplicities)
    {
        curve.insertKnots(NurbsTestDirection.toArray(2.0), NurbsTestDirection.toArray(multiplicity), 0.0,
            addMultiplicities);
        return curve.getMultiplicity(3);
    }

    @Test
    void MultiplicitiesAreAddedOrReached()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, false);
        assertThat(insertAt2(curve, 1, false)).isEqualTo(1);
        assertThat(insertAt2(curve, 0, true)).isEqualTo(1);
        assertThat(insertAt2(curve, 1, true)).isEqualTo(2);
        assertThat(insertAt2(curve, 2, false)).isEqualTo(2);
        assertThat(insertAt2(curve, 9, true)).isEqualTo(3); // the degree is the limit

        curve.increaseMultiplicity(2, 2);
        assertThat(curve.getMultiplicity(2)).isEqualTo(2);
        curve.increaseMultiplicity(2, 1);
        assertThat(curve.getMultiplicity(2)).isEqualTo(2);
        curve.incrementMultiplicity(2, 4, 1);
        assertThat(curve.getMultiplicity(2)).isEqualTo(3);
        assertThat(curve.getMultiplicity(3)).isEqualTo(3);
        assertThat(curve.getMultiplicity(4)).isEqualTo(2);
        curve.increaseMultiplicity(2, 4, 3);
        assertThat(curve.getKnotDistribution()).isEqualTo(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER);
        expectSameShape(new SampleNurbsCurve(CUBIC, false), curve);
        // The joins of the arcs of Bezier are poles
        assertThat(curve.getPole(4).distance(curve.evaluatePoint(1.0))).isLessThanOrEqualTo(TOLERANCE);
        assertThat(curve.getPole(7).distance(curve.evaluatePoint(2.0))).isLessThanOrEqualTo(TOLERANCE);

        assertThatThrownBy(() -> curve.insertKnot(-1.0)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.insertKnot(4.5)).isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void RemoveKnotUndoesAnInsertion()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            double parameter = curve.getFirstParameter() + 0.37
                * (curve.getLastParameter() - curve.getFirstParameter());
            curve.insertKnot(parameter, direction.degree());
            int knotIndex = 1;
            while (curve.getKnot(knotIndex) != parameter) {
                knotIndex++;
            }
            assertThat(curve.removeKnot(knotIndex, direction.degree(), 0.0)).isTrue(); // nothing to do
            if (direction.degree() > 1) {
                assertThat(curve.removeKnot(knotIndex, 1, TOLERANCE)).isTrue();
                assertThat(curve.getMultiplicity(knotIndex)).isEqualTo(1);
                expectSameShape(original, curve);
            }
            assertThat(curve.removeKnot(knotIndex, 0, TOLERANCE)).isTrue();
            assertThat(curve.getNumberOfKnots()).isEqualTo(original.getNumberOfKnots());
            assertThat(curve.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
            for (int poleIndex = 1; poleIndex <= original.getNumberOfPoles(); poleIndex++) {
                assertThat(curve.getPole(poleIndex).distance(original.getPole(poleIndex))).as("pole " + poleIndex)
                    .isLessThanOrEqualTo(TOLERANCE);
                assertThat(curve.getWeight(poleIndex)).as("weight " + poleIndex)
                    .isCloseTo(original.getWeight(poleIndex), within(TOLERANCE));
            }
        });
    }

    @Test
    void RemoveKnotOnlyChangesTheShapeWithinTheTolerance()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, false);
        assertThat(curve.removeKnot(3, 0, 1e-3)).isFalse();
        assertThat(curve.getNumberOfKnots()).isEqualTo(5);
        expectSameShape(new SampleNurbsCurve(CUBIC, false), curve);

        assertThat(curve.removeKnot(3, 0, 100.0)).isTrue();
        assertThat(curve.getNumberOfKnots()).isEqualTo(4);
        assertThat(curve.getNumberOfPoles()).isEqualTo(6);

        assertThatThrownBy(() -> curve.removeKnot(1, 0, 100.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.removeKnot(4, 0, 100.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThat(curve.removeKnot(2, -1, 100.0)).isTrue();
        assertThat(curve.getNumberOfKnots()).isEqualTo(4);
    }

    @Test
    void ReverseGoesThroughTheSamePoints()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            curve.reverse();
            assertThat(curve.getFirstParameter()).isCloseTo(original.getFirstParameter(), within(1e-14));
            assertThat(curve.getLastParameter()).isCloseTo(original.getLastParameter(), within(1e-14));
            for (double parameter : NurbsTestReference.getNurbsTestParameters(original.getKnotSequence(),
                direction.degree())) {
                assertThat(curve.evaluatePoint(original.getReversedParameter(parameter))
                    .distance(original.evaluatePoint(parameter))).as("parameter %s", parameter)
                    .isLessThanOrEqualTo(TOLERANCE);
            }
            curve.reverse();
            expectSameShape(original, curve);
        });
    }

    @Test
    void SegmentKeepsTheShapeOfTheInterval()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            double first = original.getFirstParameter();
            double length = original.getLastParameter() - first;
            double[][] ends = {{0.2, 0.7}, {0.0, 0.5}, {0.5, 1.0}, {0.0, 1.0}, {0.41, 0.43}};
            for (double[] interval : ends) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                double start = first + interval[0] * length;
                double end = first + interval[1] * length;
                curve.segment(start, end);
                assertThat(curve.isPeriodic()).isFalse();
                assertThat(curve.getFirstParameter()).isCloseTo(start, within(1e-14));
                assertThat(curve.getLastParameter()).isCloseTo(end, within(1e-14));
                assertThat(curve.getMultiplicity(1)).isEqualTo(direction.degree() + 1);
                assertThat(curve.getMultiplicity(curve.getNumberOfKnots())).isEqualTo(direction.degree() + 1);
                expectSameShape(original, curve, start, end);
                assertThat(curve.getPole(1).distance(original.evaluatePoint(start))).isLessThanOrEqualTo(TOLERANCE);
            }
        });
    }

    @Test
    void SegmentOfAPeriodicCurveCanCrossTheSeam()
    {
        for (boolean rational : new boolean[] {false, true}) {
            SampleNurbsCurve original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (double start : new double[] {3.5, 4.0, -1.5, 8.5, 5.0}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.segment(start, start + 3.0);
                assertThat(curve.getFirstParameter()).isCloseTo(start, within(1e-14));
                assertThat(curve.getLastParameter()).isCloseTo(start + 3.0, within(1e-14));
                expectSameShape(original, curve, start, start + 3.0);
            }
            SampleNurbsCurve whole = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            whole.segment(1.5, 6.5);
            expectSameShape(original, whole, 1.5, 6.5);
        }
        SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, false);
        assertThatThrownBy(() -> curve.segment(0.0, 5.1)).isInstanceOf(InvalidNurbsSegmentException.class);
        assertThatThrownBy(() -> curve.segment(2.0, 1.0)).isInstanceOf(InvalidNurbsSegmentException.class);
        expectSameShape(new SampleNurbsCurve(PERIODIC_CUBIC, false), curve);

        SampleNurbsCurve open = new SampleNurbsCurve(CUBIC, false);
        assertThatThrownBy(() -> open.segment(4.0, 4.0)).isInstanceOf(InvalidNurbsSegmentException.class);
    }

    @Test
    void KnotsChangeTheParameterAndNotTheImageOfTheEnds()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, true);
        SampleNurbsCurve original = new SampleNurbsCurve(CUBIC, true);
        // An affine change of all the knots is a change of the parameter
        curve.setKnots(NurbsTestDirection.toArray(10.0, 12.0, 14.0, 16.0, 18.0));
        for (double parameter : new double[] {0.0, 0.7, 2.2, 4.0}) {
            assertThat(curve.evaluatePoint(10.0 + 2.0 * parameter).distance(original.evaluatePoint(parameter)))
                .isLessThanOrEqualTo(TOLERANCE);
        }
        curve.setKnot(2, 13.0);
        assertThat(curve.getKnot(2)).isEqualTo(13.0);
        assertThat(curve.getKnotSequence().getValue(5)).isEqualTo(13.0);
        curve.setKnot(2, 11.0, 3);
        assertThat(curve.getKnot(2)).isEqualTo(11.0);
        assertThat(curve.getMultiplicity(2)).isEqualTo(3);
        assertThat(curve.getStartPoint().distance(original.getStartPoint())).isLessThanOrEqualTo(TOLERANCE);

        assertThatThrownBy(() -> curve.setKnot(2, 14.0)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.setKnot(2, 10.0)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.setKnot(0, 1.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setKnot(6, 20.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setKnots(NurbsTestDirection.toArray(0.0, 2.0, 1.0, 3.0, 4.0)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.setKnots(NurbsTestDirection.toArray(0.0, 1.0, 2.0)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThat(curve.getKnot(1)).isEqualTo(10.0);
    }

    @Test
    void APeriodicCurveCanBeOpenedAndClosedAgain()
    {
        for (boolean rational : new boolean[] {false, true}) {
            SampleNurbsCurve original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            curve.setNotPeriodic();
            assertThat(curve.isPeriodic()).isFalse();
            assertThatThrownBy(() -> curve.getPeriod()).isInstanceOf(NoSuchElementException.class);
            assertThat(curve.getStartPoint().distance(curve.getEndPoint())).isLessThanOrEqualTo(TOLERANCE);
            expectSameShape(original, curve);
            curve.setNotPeriodic();
            expectSameShape(original, curve);

            curve.setPeriodic();
            assertThat(curve.isPeriodic()).isTrue();
            assertThat(curve.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
            expectSameShape(original, curve);
        }
    }

    @Test
    void OriginMovesToAnotherKnot()
    {
        for (boolean rational : new boolean[] {false, true}) {
            SampleNurbsCurve original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (int knotIndex = 1; knotIndex <= 6; knotIndex++) {
                SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.setOrigin(knotIndex);
                assertThat(curve.getFirstParameter()).isEqualTo(knotIndex - 1.0);
                assertThat(curve.getPeriod()).isEqualTo(5.0);
                assertThat(curve.getNumberOfPoles()).isEqualTo(original.getNumberOfPoles());
                expectSameShape(original, curve, 0.0, 10.0);
            }
        }
        SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, false);
        assertThatThrownBy(() -> curve.setOrigin(0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setOrigin(7)).isInstanceOf(IndexOutOfBoundsException.class);
        SampleNurbsCurve open = new SampleNurbsCurve(CUBIC, false);
        assertThatThrownBy(() -> open.setOrigin(2)).isInstanceOf(NoSuchElementException.class);
        assertThatThrownBy(() -> open.setOrigin(1.0, 1e-9)).isInstanceOf(NoSuchElementException.class);
    }

    @Test
    void OriginAtAParameterInsertsAKnotIfItIsNeeded()
    {
        for (boolean rational : new boolean[] {false, true}) {
            SampleNurbsCurve original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (double parameter : new double[] {0.0, 2.0, 2.3, 2.8, 7.3, -1.6, 11.0, 5.0}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.setOrigin(parameter, 1e-9);
                assertThat(curve.isPeriodic()).isTrue();
                // The origin can be also the end of the period, that is the same point
                assertThat(curve.evaluatePoint(curve.getFirstParameter()).distance(original.evaluatePoint(parameter)))
                    .isLessThanOrEqualTo(TOLERANCE);
                assertThat(curve.getPeriod()).isCloseTo(5.0, within(1e-14));
                expectSameShape(original, curve, 0.0, 10.0);
                assertThat(curve.getNumberOfPoles()).isEqualTo(parameter == (int)parameter ? 5 : 6);
            }
        }
    }

    @Test
    void PolesAndWeightsChangeTogetherOrAlone()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, false);
        curve.setPole(3, new Vector3Dd(1.0, 2.0, 3.0), 4.0);
        assertThat(curve.getPole(3).z()).isEqualTo(3.0);
        assertThat(curve.getWeight(3)).isEqualTo(4.0);
        assertThat(curve.getWeight(2)).isEqualTo(1.0);
        assertThat(curve.isRational()).isTrue();
        assertThat(curve.evaluatePoint(1.3).distance(NurbsTestReference.derivative(curve, 1.3, 0)))
            .isLessThanOrEqualTo(TOLERANCE);
        curve.setWeight(3, 1.0);
        assertThat(curve.isRational()).isFalse();

        assertThatThrownBy(() -> curve.setPole(0, new Vector3Dd(0.0, 0.0, 0.0)))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setPole(8, new Vector3Dd(0.0, 0.0, 0.0)))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setWeight(0, 2.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setWeight(8, 2.0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.setWeight(2, 0.0)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.setWeight(2, -1.0)).isInstanceOf(InvalidBSplineException.class);
        assertThat(curve.isRational()).isFalse();
    }

    private static boolean build(NurbsCurve sample, RangedArrayOfDoubles weights, boolean checkRational)
    {
        return new NurbsCurve(sample.getPoles(), weights, CUBIC.getKnots(), CUBIC.getMultiplicities(), 3, false,
            checkRational).isRational();
    }

    @Test
    void ConstructorsRejectWrongWeights()
    {
        SampleNurbsCurve sample = new SampleNurbsCurve(CUBIC, false);
        RangedArrayOfDoubles weights = RangedArrayOfDoubles.filled(1, 7, 2.0);
        assertThat(build(sample, weights, true)).isFalse(); // equal weights are the same as none
        assertThat(build(sample, weights, false)).isTrue();
        assertThatThrownBy(() -> build(sample, RangedArrayOfDoubles.filled(1, 6, 2.0), true))
            .isInstanceOf(InvalidBSplineException.class);
        weights.setValue(4, 0.0);
        assertThatThrownBy(() -> build(sample, weights, true)).isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void MovePointReachesTheTargetWithTheAllowedPoles()
    {
        Vector3Dd target = new Vector3Dd(-3.0, 8.0, 2.0);
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            for (double parameter : NurbsTestReference.getNurbsTestParameters(original.getKnotSequence(),
                direction.degree())) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                int[] first = {-1};
                int[] last = {-1};
                curve.movePoint(parameter, target, 1, curve.getNumberOfPoles(), first, last);
                assertThat(curve.evaluatePoint(parameter).distance(target)).as("parameter %s", parameter)
                    .isLessThanOrEqualTo(TOLERANCE);
                for (int poleIndex = 1; poleIndex <= curve.getNumberOfPoles(); poleIndex++) {
                    boolean isMovable = first[0] <= last[0]
                        ? poleIndex >= first[0] && poleIndex <= last[0] : poleIndex >= first[0] || poleIndex <= last[0];
                    if (!isMovable) {
                        assertThat(curve.getPole(poleIndex).distance(original.getPole(poleIndex)))
                            .as(parameter + ", pole " + poleIndex).isEqualTo(0.0);
                    }
                }
            }
        });
    }

    @Test
    void MovePointRespectsTheRangeOfPoles()
    {
        SampleNurbsCurve original = new SampleNurbsCurve(CUBIC, true);
        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, true);
        Vector3Dd target = new Vector3Dd(-3.0, 8.0, 2.0);
        int[] first = {-1};
        int[] last = {-1};
        curve.movePoint(0.5, target, 6, 7, first, last); // they have no influence at 0.5
        assertThat(first[0]).isEqualTo(0);
        assertThat(last[0]).isEqualTo(0);
        expectSameShape(original, curve);

        curve.movePoint(0.5, target, 2, 3, first, last);
        assertThat(first[0]).isEqualTo(2);
        assertThat(last[0]).isEqualTo(3);
        assertThat(curve.evaluatePoint(0.5).distance(target)).isLessThanOrEqualTo(TOLERANCE);
        assertThat(curve.getPole(1).distance(original.getPole(1))).isEqualTo(0.0);
        assertThat(curve.getPole(4).distance(original.getPole(4))).isEqualTo(0.0);

        assertThatThrownBy(() -> curve.movePoint(0.5, target, 0, 3, first, last))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.movePoint(0.5, target, 1, 8, first, last))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.movePoint(0.5, target, 4, 3, first, last))
            .isInstanceOf(IndexOutOfBoundsException.class);
    }

    @Test
    void MovePointAndTangentKeepsTheConditionsOfTheEnds()
    {
        Vector3Dd target = new Vector3Dd(4.0, 1.0, 2.0);
        Vector3Dd tangent = new Vector3Dd(1.0, -2.0, 0.5);
        for (boolean rational : new boolean[] {false, true}) {
            SampleNurbsCurve original = new SampleNurbsCurve(CUBIC, rational);
            for (int condition : new int[] {-1, 0}) {
                for (double parameter : new double[] {1.5, 2.0, 2.6}) {
                    SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, rational);
                    int errorStatus = curve.movePointAndTangent(parameter, target, tangent, 1e-9, condition, condition);
                    assertThat(errorStatus).isEqualTo(0);
                    DifferentiableCurve.ValuesUpToFirstDerivative result = curve.evaluateUpToFirstDerivative(parameter);
                    assertThat(result.getPoint().distance(target)).isLessThanOrEqualTo(TOLERANCE);
                    assertThat(result.getFirstDerivative().distance(tangent)).isLessThanOrEqualTo(TOLERANCE);
                    if (condition == 0) {
                        assertThat(curve.getStartPoint().distance(original.getStartPoint()))
                            .isLessThanOrEqualTo(TOLERANCE);
                        assertThat(curve.getEndPoint().distance(original.getEndPoint())).isLessThanOrEqualTo(TOLERANCE);
                    }
                }
            }
        }
    }

    @Test
    void MovePointAndTangentNeedsEnoughPoles()
    {
        NurbsTestDirection bezier = new NurbsTestDirection(3, new double[] {0.0, 1.0}, new int[] {4, 4}, false);
        SampleNurbsCurve original = new SampleNurbsCurve(bezier, false);
        SampleNurbsCurve curve = new SampleNurbsCurve(bezier, false);
        int errorStatus = curve.movePointAndTangent(0.5, new Vector3Dd(1.0, 1.0, 1.0), new Vector3Dd(1.0, 0.0, 0.0),
            1e-9, 1, 1);
        assertThat(errorStatus).isNotEqualTo(0);
        expectSameShape(original, curve);
    }

    @Test
    void TransformMovesEveryPoint()
    {
        Matrix4x4d matrix = new Matrix4x4d().translation(1.0, -2.0, 3.0)
            .multiply(new Matrix4x4d().scale(2.0, 3.0, -1.0));
        forEachSample((direction, rational) -> {
            SampleNurbsCurve original = new SampleNurbsCurve(direction, rational);
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            curve.transform(matrix);
            for (double parameter : NurbsTestReference.getNurbsTestParameters(original.getKnotSequence(),
                direction.degree())) {
                assertThat(curve.evaluatePoint(parameter).distance(matrix.multiply(original.evaluatePoint(parameter))))
                    .as("parameter %s", parameter).isLessThanOrEqualTo(TOLERANCE);
            }
        });
    }

    @Test
    void ACopyIsEqualAndIndependent()
    {
        forEachSample((direction, rational) -> {
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
            NurbsCurve copy = curve.copy();
            assertThat(curve.isEqual(copy, 0.0)).isTrue();
            copy.setPole(1, curve.getPole(1).add(new Vector3Dd(0.0, 0.0, 0.01)));
            assertThat(curve.isEqual(copy, 0.001)).isFalse();
            assertThat(curve.isEqual(copy, 0.1)).isTrue();
            copy.setWeight(1, 7.0);
            assertThat(curve.isEqual(copy, 0.1)).isFalse();
            assertThat(curve.getWeight(1)).isNotEqualTo(7.0);
        });

        SampleNurbsCurve curve = new SampleNurbsCurve(CUBIC, false);
        NurbsCurve otherDegree = curve.copy();
        otherDegree.increaseDegree(4);
        assertThat(curve.isEqual(otherDegree, 1e9)).isFalse();
        NurbsCurve otherKnot = curve.copy();
        otherKnot.setKnot(3, 2.1);
        assertThat(curve.isEqual(otherKnot, 1e-3)).isFalse();
    }
}
