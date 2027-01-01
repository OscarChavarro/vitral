package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.List;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsCurve;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class NurbsCurveEvaluationTest
{
    private static final double PI = 3.141592653589793;

    private static void expectNear(Vector3Dd expected, Vector3Dd value, String what, double parameter)
    {
        assertThat(value.distance(expected)).as(what + " at " + parameter)
            .isLessThanOrEqualTo(1e-10 * (1.0 + expected.length()));
    }

    /** Circle of radius 1 in four arcs: each one is a parabola in homogeneous coordinates. */
    private static class CircleCurve extends NurbsCurve
    {
        private static RangedArray<Vector3Dd> getCirclePoles()
        {
            RangedArray<Vector3Dd> poles = new RangedArray<>(1, 9);
            for (int index = 1; index <= 9; index++) {
                double angle = (index - 1) * PI / 4.0;
                double radius = index % 2 == 0 ? Math.sqrt(2.0) : 1.0;
                poles.setValue(index, new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
            }
            poles.setValue(9, poles.getValue(1));
            return poles;
        }

        private static RangedArrayOfDoubles getCircleWeights()
        {
            RangedArrayOfDoubles weights = new RangedArrayOfDoubles(1, 9);
            for (int index = 1; index <= 9; index++) {
                weights.setValue(index, index % 2 == 0 ? Math.sqrt(0.5) : 1.0);
            }
            return weights;
        }

        CircleCurve()
        {
            super(getCirclePoles(), getCircleWeights(), NurbsTestDirection.toArray(0.0, 1.0, 2.0, 3.0, 4.0),
                NurbsTestDirection.toArray(3, 2, 2, 2, 3), 2);
        }
    }

    /** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
    private static class FixedEvaluation extends AlternateCurveEvaluation
    {
        private final int answeredOrder;
        private boolean rejectsTheCurve = false;
        private int validations = 0;

        FixedEvaluation(int answeredOrder)
        {
            this.answeredOrder = answeredOrder;
        }

        static Vector3Dd getFixed()
        {
            return new Vector3Dd(100.0, 200.0, 300.0);
        }

        @Override
        public boolean tryEvaluatePoint(double parameter, Vector3Dd[] result)
        {
            result[0] = getFixed();
            return answeredOrder == 0;
        }

        @Override
        public boolean tryEvaluateUpToFirstDerivative(double parameter,
            DifferentiableCurve.ValuesUpToFirstDerivative result)
        {
            result.setFirstDerivative(getFixed());
            return answeredOrder == 1;
        }

        @Override
        public boolean tryEvaluateUpToSecondDerivative(double parameter,
            DifferentiableCurve.ValuesUpToSecondDerivative result)
        {
            result.setSecondDerivative(getFixed());
            return answeredOrder == 2;
        }

        @Override
        public boolean tryEvaluateUpToThirdDerivative(double parameter,
            DifferentiableCurve.ValuesUpToThirdDerivative result)
        {
            result.setThirdDerivative(getFixed());
            return answeredOrder == 3;
        }

        @Override
        public boolean tryEvaluateDerivative(double parameter, int derivativeOrder, Vector3Dd[] result)
        {
            result[0] = getFixed();
            return answeredOrder == 4;
        }

        @Override
        public void validate(DifferentiableCurve user)
        {
            validations++;
            if (rejectsTheCurve) {
                throw new IllegalArgumentException("FixedEvaluation");
            }
        }
    }

    @Test
    void PointsAndDerivativesAreTheOnesOfTheDefinition()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            for (boolean rational : new boolean[] {false, true}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                assertThat(curve.isRational()).isEqualTo(rational);
                for (double parameter : NurbsTestReference.getNurbsTestParameters(curve.getKnotSequence(),
                    direction.degree())) {
                    Vector3Dd[] expected = new Vector3Dd[4];
                    for (int order = 0; order <= 3; order++) {
                        expected[order] = NurbsTestReference.derivative(curve, parameter, order);
                    }
                    expectNear(expected[0], curve.evaluatePoint(parameter), "point", parameter);

                    DifferentiableCurve.ValuesUpToFirstDerivative firstValues =
                        curve.computeUpToFirstDerivative(parameter);
                    expectNear(expected[0], firstValues.getPoint(), "point of D1", parameter);
                    expectNear(expected[1], firstValues.getFirstDerivative(), "first derivative of D1", parameter);

                    DifferentiableCurve.ValuesUpToSecondDerivative secondValues =
                        curve.computeUpToSecondDerivative(parameter);
                    expectNear(expected[0], secondValues.getPoint(), "point of D2", parameter);
                    expectNear(expected[1], secondValues.getFirstDerivative(), "first derivative of D2", parameter);
                    expectNear(expected[2], secondValues.getSecondDerivative(), "second derivative of D2", parameter);

                    DifferentiableCurve.ValuesUpToThirdDerivative thirdValues =
                        curve.computeUpToThirdDerivative(parameter);
                    expectNear(expected[0], thirdValues.getPoint(), "point of D3", parameter);
                    expectNear(expected[1], thirdValues.getFirstDerivative(), "first derivative of D3", parameter);
                    expectNear(expected[2], thirdValues.getSecondDerivative(), "second derivative of D3", parameter);
                    expectNear(expected[3], thirdValues.getThirdDerivative(), "third derivative of D3", parameter);

                    // Also the orders greater than the degree, that are not zero only in a rational curve
                    for (int order = 1; order <= 5; order++) {
                        expectNear(NurbsTestReference.derivative(curve, parameter, order),
                            curve.evaluateDerivative(parameter, order), "derivative", parameter);
                    }
                }
            }
        }
    }

    @Test
    void TheEndOfTheDomainBelongsToTheLastInterval()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            if (direction.periodic()) {
                continue;
            }
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, true);
            double end = curve.getLastParameter();
            DifferentiableCurve.ValuesUpToThirdDerivative result = curve.evaluateUpToThirdDerivative(end);
            expectNear(NurbsTestReference.derivative(curve, end, 0), result.getPoint(), "point", end);
            expectNear(NurbsTestReference.derivative(curve, end, 1), result.getFirstDerivative(), "first derivative",
                end);
            expectNear(NurbsTestReference.derivative(curve, end, 2), result.getSecondDerivative(), "second derivative",
                end);
            expectNear(NurbsTestReference.derivative(curve, end, 3), result.getThirdDerivative(), "third derivative",
                end);
            expectNear(curve.getEndPoint(), result.getPoint(), "end point", end);
            expectNear(curve.getStartPoint(), curve.evaluatePoint(curve.getFirstParameter()), "start point",
                curve.getFirstParameter());
        }
    }

    @Test
    void OutsideOfTheDomainTheEndPolynomialsContinue()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            if (direction.periodic()) {
                continue;
            }
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, false);
            for (double parameter : new double[] {curve.getFirstParameter() - 0.4, curve.getLastParameter() + 0.4}) {
                DifferentiableCurve.ValuesUpToSecondDerivative result = curve.evaluateUpToSecondDerivative(parameter);
                expectNear(NurbsTestReference.derivative(curve, parameter, 0), result.getPoint(), "point", parameter);
                expectNear(NurbsTestReference.derivative(curve, parameter, 1), result.getFirstDerivative(),
                    "first derivative", parameter);
                expectNear(NurbsTestReference.derivative(curve, parameter, 2), result.getSecondDerivative(),
                    "second derivative", parameter);
            }
        }
    }

    @Test
    void APeriodicCurveRepeatsInEveryPeriod()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            if (!direction.periodic()) {
                continue;
            }
            SampleNurbsCurve curve = new SampleNurbsCurve(direction, true);
            double period = curve.getPeriod();
            assertThat(period)
                .isEqualTo(direction.knotValues()[direction.knotValues().length - 1] - direction.knotValues()[0]);
            assertThat(curve.isClosed()).isTrue();
            for (double parameter : new double[] {1.25, 2.5, 3.75}) {
                for (int numberOfPeriods : new int[] {-3, -1, 1, 2}) {
                    double shifted = parameter + numberOfPeriods * period;
                    double normalized = curve.normalizeParameter(shifted);
                    assertThat(normalized).isCloseTo(parameter, within(1e-14));
                    DifferentiableCurve.ValuesUpToThirdDerivative result = curve.evaluateUpToThirdDerivative(shifted);
                    expectNear(NurbsTestReference.derivative(curve, parameter, 0), result.getPoint(), "point", shifted);
                    expectNear(NurbsTestReference.derivative(curve, parameter, 3), result.getThirdDerivative(),
                        "third derivative", shifted);
                    expectNear(NurbsTestReference.derivative(curve, parameter, 2), curve.evaluateDerivative(shifted, 2),
                        "derivative", shifted);
                }
            }
        }
    }

    @Test
    void LocalEvaluationUsesThePolynomialOfTheInterval()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            for (boolean rational : new boolean[] {false, true}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                for (int knotIndex = curve.getFirstUKnotIndex(); knotIndex < curve.getLastUKnotIndex(); knotIndex++) {
                    double start = curve.getKnot(knotIndex);
                    double length = curve.getKnot(knotIndex + 1) - start;
                    int span = NurbsTestReference.findSpanOfKnot(curve.getKnotSequence(), start);
                    for (double share : new double[] {0.0, 0.4, 1.0}) {
                        double parameter = start + share * length;
                        Vector3Dd[] expected = new Vector3Dd[4];
                        for (int order = 0; order <= 3; order++) {
                            expected[order] = NurbsTestReference.derivativeInSpan(curve, span, parameter, order);
                        }
                        expectNear(expected[0], curve.evaluateLocalPoint(parameter, knotIndex, knotIndex + 1), "point",
                            parameter);
                        expectNear(expected[0], curve.computeLocalPoint(parameter, knotIndex, knotIndex + 1),
                            "point of D0", parameter);
                        DifferentiableCurve.ValuesUpToFirstDerivative firstValues =
                            curve.computeLocalUpToFirstDerivative(parameter, knotIndex, knotIndex + 1);
                        expectNear(expected[0], firstValues.getPoint(), "point of D1", parameter);
                        expectNear(expected[1], firstValues.getFirstDerivative(), "first derivative of D1", parameter);
                        DifferentiableCurve.ValuesUpToSecondDerivative secondValues =
                            curve.computeLocalUpToSecondDerivative(parameter, knotIndex, knotIndex + 1);
                        expectNear(expected[1], secondValues.getFirstDerivative(), "first derivative of D2", parameter);
                        expectNear(expected[2], secondValues.getSecondDerivative(), "second derivative of D2",
                            parameter);
                        DifferentiableCurve.ValuesUpToThirdDerivative thirdValues =
                            curve.computeLocalUpToThirdDerivative(parameter, knotIndex, knotIndex + 1);
                        expectNear(expected[0], thirdValues.getPoint(), "point of D3", parameter);
                        expectNear(expected[2], thirdValues.getSecondDerivative(), "second derivative of D3",
                            parameter);
                        expectNear(expected[3], thirdValues.getThirdDerivative(), "third derivative of D3", parameter);
                        expectNear(expected[2], curve.evaluateLocalDerivative(parameter, knotIndex, knotIndex + 1, 2),
                            "derivative", parameter);
                    }
                }
            }
        }
    }

    @Test
    void WrongArgumentsOfTheEvaluationThrow()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(2), false);
        assertThatThrownBy(() -> curve.evaluateDerivative(0.5, 0)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> curve.evaluateLocalPoint(0.5, 2, 2)).isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> curve.computeLocalUpToFirstDerivative(0.5, 2, 2))
            .isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void ACircleIsExact()
    {
        CircleCurve circle = new CircleCurve();
        for (int sample = 0; sample < 40; sample++) {
            double parameter = sample / 10.0;
            DifferentiableCurve.ValuesUpToSecondDerivative result = circle.evaluateUpToSecondDerivative(parameter);
            Vector3Dd tangent = result.getFirstDerivative();
            assertThat(result.getPoint().length()).isCloseTo(1.0, within(1e-15));
            assertThat(result.getPoint().dotProduct(tangent)).isCloseTo(0.0, within(1e-14));
            // The curvature of a circle of radius 1
            assertThat(tangent.crossProduct(result.getSecondDerivative()).z() / Math.pow(tangent.length(), 3.0))
                .isCloseTo(1.0, within(1e-13));
        }
        assertThat(circle.isClosed()).isTrue();
        assertThat(circle.isPeriodic()).isFalse();
    }

    @Test
    void TangentContinuityLooksAtTheDirectionsAndNotOnlyAtTheKnots()
    {
        CircleCurve circle = new CircleCurve();
        assertThat(circle.getContinuity()).isEqualTo(ContinuityOrder.CONTINUITY_C0);
        assertThat(circle.hasContinuityOrder(1)).isFalse();
        assertThat(circle.isTangentContinuous(0.0, 4.0, 1e-10)).isTrue();
        circle.setPeriodic();
        assertThat(circle.isTangentContinuous(3.5, 4.5, 1e-10)).isTrue();

        // The poles 1, 2 and 3 of a polyline are not in a line
        SampleNurbsCurve polyline = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(0), false);
        assertThat(polyline.isTangentContinuous(0.0, 3.0, 1e-3)).isFalse();
        assertThat(polyline.isTangentContinuous(0.5, 1.5, 1e-3)).isFalse();
        assertThat(polyline.isTangentContinuous(1.2, 1.8, 1e-3)).isTrue();
        assertThat(polyline.isTangentContinuous(0.0, 3.0, PI)).isTrue();
        polyline.setPole(2, polyline.getPole(1));
        assertThat(polyline.isTangentContinuous(0.0, 3.0, PI)).isFalse(); // there is no tangent
    }

    @Test
    void ThePeriodicSeamIsAlsoAKnot()
    {
        // A triangle that starts at a vertex: the seam is as much a corner as the knots 1 and 2
        NurbsTestDirection triangle = new NurbsTestDirection(1, new double[] {0.0, 1.0, 2.0, 3.0},
            new int[] {1, 1, 1, 1}, true);
        SampleNurbsCurve curve = new SampleNurbsCurve(triangle, false);
        assertThat(curve.isTangentContinuous(0.2, 0.8, 1e-3)).isTrue();
        assertThat(curve.isTangentContinuous(3.2, 3.8, 1e-3)).isTrue();
        assertThat(curve.isTangentContinuous(2.5, 3.5, 1e-3)).isFalse();
        assertThat(curve.isTangentContinuous(-0.5, 0.5, 1e-3)).isFalse();
        assertThat(curve.isTangentContinuous(0.0, 0.5, 1e-3)).isFalse();
        assertThat(curve.isTangentContinuous(0.2, 9.1, 1e-3)).isFalse();
    }

    private record Expected(BSplineKnotDistribution distribution, ContinuityOrder continuity, int firstKnot,
        int lastKnot)
    {
    }

    @Test
    void KnotsDefineTheFormAndTheContinuity()
    {
        Expected[] expected = {
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_C0, 1, 4),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_CN, 1, 2),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM, ContinuityOrder.CONTINUITY_C2, 4, 7),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C2, 1, 3),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_CN, 1, 2),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
        };
        List<NurbsTestDirection> directions = NurbsTestReference.getNurbsTestDirections();
        for (int index = 0; index < directions.size(); index++) {
            SampleNurbsCurve curve = new SampleNurbsCurve(directions.get(index), false);
            assertThat(curve.getKnotDistribution()).isEqualTo(expected[index].distribution());
            assertThat(curve.getContinuity()).isEqualTo(expected[index].continuity());
            assertThat(curve.getFirstUKnotIndex()).isEqualTo(expected[index].firstKnot());
            assertThat(curve.getLastUKnotIndex()).isEqualTo(expected[index].lastKnot());
            assertThat(curve.getFirstParameter()).isEqualTo(curve.getKnot(expected[index].firstKnot()));
            assertThat(curve.getLastParameter()).isEqualTo(curve.getKnot(expected[index].lastKnot()));
        }
    }

    @Test
    void FlatKnotsOfAPeriodicCurveContinueBeforeAndAfterThePeriod()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(new NurbsTestDirection(2, new double[] {0.0, 1.0, 3.0, 4.0},
            new int[] {1, 1, 1, 1}, true), false);
        double[] expected = {-3.0, -1.0, 0.0, 1.0, 3.0, 4.0, 5.0, 7.0};
        assertThat(curve.getKnotSequence().getLength()).isEqualTo(8);
        for (int index = 1; index <= 8; index++) {
            assertThat(curve.getKnotSequence().getValue(index)).as("index %s", index).isEqualTo(expected[index - 1]);
        }
    }

    private static void expectLocated(NurbsCurve curve, double parameter, boolean withRepetition, int first, int last)
    {
        int[] firstKnot = {-1};
        int[] lastKnot = {-1};
        curve.locateUParameter(parameter, 1e-6, firstKnot, lastKnot, withRepetition);
        assertThat(firstKnot[0]).as("parameter %s", parameter).isEqualTo(first);
        assertThat(lastKnot[0]).as("parameter %s", parameter).isEqualTo(last);
    }

    @Test
    void LocateFindsTheKnotsAroundTheParameter()
    {
        // knots 0, 1, 2.5 and 3, multiplicities 4, 1, 2 and 4
        SampleNurbsCurve curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(2), false);
        expectLocated(curve, 1.7, false, 2, 3);
        expectLocated(curve, 1.0 + 1e-7, false, 2, 2);
        expectLocated(curve, 1.0 - 1e-7, false, 2, 2);
        expectLocated(curve, -1.0, false, 0, 1);
        expectLocated(curve, 4.0, false, 4, 5);
        expectLocated(curve, 3.0, false, 4, 4);
        expectLocated(curve, 1.7, true, 5, 6);

        // knots 0, 1, 3 and 4
        SampleNurbsCurve periodic = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(6), false);
        int[] firstKnot = {0};
        int[] lastKnot = {0};
        periodic.locateUParameter(4.0 + 2.0, 1e-6, firstKnot, lastKnot);
        assertThat(firstKnot[0]).isEqualTo(2);
        assertThat(lastKnot[0]).isEqualTo(3);
    }

    @Test
    void ResolutionLimitsTheDistanceBetweenPoints()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            for (boolean rational : new boolean[] {false, true}) {
                SampleNurbsCurve curve = new SampleNurbsCurve(direction, rational);
                double tolerance = 0.01;
                double parametricTolerance = curve.computeParametricTolerance(tolerance);
                assertThat(parametricTolerance).isGreaterThan(0.0);
                double maximumSpeed = 0.0;
                for (int sample = 0; sample < 500; sample++) {
                    double parameter = curve.getFirstParameter()
                        + (curve.getLastParameter() - curve.getFirstParameter()) * sample / 500.0;
                    maximumSpeed = Math.max(maximumSpeed,
                        curve.evaluateUpToFirstDerivative(parameter).getFirstDerivative().length());
                }
                assertThat(maximumSpeed * parametricTolerance).isLessThanOrEqualTo(tolerance * (1.0 + 1e-12));
                // It is a bound, but not a useless one
                assertThat(maximumSpeed * parametricTolerance).isGreaterThanOrEqualTo(tolerance * 0.02);
            }
        }
    }

    @Test
    void ResolutionIsComputedAgainAfterAChange()
    {
        RangedArray<Vector3Dd> poles = new RangedArray<>(1, 2);
        poles.setValue(1, new Vector3Dd(0.0, 0.0, 0.0));
        poles.setValue(2, new Vector3Dd(4.0, 0.0, 0.0));
        NurbsCurve line = new NurbsCurve(poles, NurbsTestDirection.toArray(0.0, 1.0), NurbsTestDirection.toArray(2, 2),
            1);
        double parametricTolerance = line.computeParametricTolerance(1.0);
        assertThat(parametricTolerance).isEqualTo(0.25);
        line.setPole(2, new Vector3Dd(8.0, 0.0, 0.0));
        parametricTolerance = line.computeParametricTolerance(1.0);
        assertThat(parametricTolerance).isEqualTo(0.125);
    }

    private static void expectAnswer(NurbsCurve curve, int answeredOrder, int order, int derivative, Vector3Dd value)
    {
        Vector3Dd expected = order == answeredOrder ? FixedEvaluation.getFixed()
            : NurbsTestReference.derivative(curve, 0.4, derivative);
        expectNear(expected, value, "value", 0.4);
    }

    @Test
    void TheAlternateEvaluationIsAskedFirst()
    {
        for (int answeredOrder = -1; answeredOrder <= 4; answeredOrder++) {
            SampleNurbsCurve curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(2), true);
            FixedEvaluation alternate = new FixedEvaluation(answeredOrder);
            curve.setAlternateEvaluation(alternate);
            assertThat(alternate.validations).isEqualTo(1);
            assertThat(curve.getAlternateEvaluation()).isSameAs(alternate);

            expectAnswer(curve, answeredOrder, 0, 0, curve.evaluatePoint(0.4));
            expectAnswer(curve, answeredOrder, 1, 1, curve.evaluateUpToFirstDerivative(0.4).getFirstDerivative());
            expectAnswer(curve, answeredOrder, 2, 2, curve.evaluateUpToSecondDerivative(0.4).getSecondDerivative());
            expectAnswer(curve, answeredOrder, 3, 3, curve.evaluateUpToThirdDerivative(0.4).getThirdDerivative());
            expectAnswer(curve, answeredOrder, 4, 2, curve.evaluateDerivative(0.4, 2));
        }
    }

    @Test
    void TheAlternateEvaluationIsForgottenWithTheShape()
    {
        SampleNurbsCurve curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections().get(2), false);
        FixedEvaluation alternate = new FixedEvaluation(0);
        curve.setAlternateEvaluation(alternate);
        NurbsCurve copy = curve.copy();
        assertThat(copy.getAlternateEvaluation()).isSameAs(alternate);

        curve.increaseDegree(3); // it changes nothing
        assertThat(curve.hasAlternateEvaluation()).isTrue();
        curve.setPole(1, new Vector3Dd(9.0, 9.0, 9.0));
        assertThat(curve.hasAlternateEvaluation()).isFalse();
        expectNear(new Vector3Dd(9.0, 9.0, 9.0), curve.evaluatePoint(0.0), "point", 0.0);
        assertThat(copy.hasAlternateEvaluation()).isTrue();

        alternate.rejectsTheCurve = true;
        assertThatThrownBy(() -> curve.setAlternateEvaluation(alternate)).isInstanceOf(IllegalArgumentException.class);
        assertThat(curve.hasAlternateEvaluation()).isFalse();
        curve.setAlternateEvaluation(null);
        assertThat(curve.hasAlternateEvaluation()).isFalse();
    }
}
