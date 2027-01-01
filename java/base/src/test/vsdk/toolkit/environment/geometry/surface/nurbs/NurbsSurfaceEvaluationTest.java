package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.List;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsSurface;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class NurbsSurfaceEvaluationTest
{
    private static final double PI = 3.141592653589793;

    private static void expectNear(Vector3Dd expected, Vector3Dd value, String what)
    {
        assertThat(value.distance(expected)).as(what).isLessThanOrEqualTo(1e-10 * (1.0 + expected.length()));
    }

    private interface SampleFunction
    {
        void accept(NurbsSurface surface);
    }

    /** Calls a function with each pair of directions, and with weights that change in none, one and both of them. */
    private static void forEachSample(SampleFunction function)
    {
        for (NurbsTestDirection uDirection : NurbsTestReference.getNurbsTestDirections()) {
            for (NurbsTestDirection vDirection : NurbsTestReference.getNurbsTestDirections()) {
                for (int rationalMode = 0; rationalMode < 4; rationalMode++) {
                    SampleNurbsSurface surface = new SampleNurbsSurface(uDirection, vDirection, (rationalMode & 1) != 0,
                        (rationalMode & 2) != 0);
                    function.accept(surface);
                }
            }
        }
    }

    /** Some of the parameters: all the combinations of the two directions would be too many. */
    private static List<Double> getSomeParameters(RangedArrayOfDoubles flatKnots, int degree)
    {
        List<Double> all = NurbsTestReference.getNurbsTestParameters(flatKnots, degree);
        return List.of(all.get(1), all.get(all.size() / 2), all.get(all.size() - 1));
    }

    private static void expectSecondOrder(Vector3Dd[][] expected,
        DifferentiableSurface.ValuesUpToSecondDerivative result)
    {
        expectNear(expected[0][0], result.getPoint(), "point");
        expectNear(expected[1][0], result.getFirstDerivativeU(), "derivative u");
        expectNear(expected[0][1], result.getFirstDerivativeV(), "derivative v");
        expectNear(expected[2][0], result.getSecondDerivativeU(), "derivative uu");
        expectNear(expected[0][2], result.getSecondDerivativeV(), "derivative vv");
        expectNear(expected[1][1], result.getMixedDerivativeUV(), "derivative uv");
    }

    private static void expectThirdOrder(Vector3Dd[][] expected, DifferentiableSurface.ValuesUpToThirdDerivative result)
    {
        expectSecondOrder(expected, new DifferentiableSurface.ValuesUpToSecondDerivative(result.getPoint(),
            result.getFirstDerivativeU(), result.getFirstDerivativeV(), result.getSecondDerivativeU(),
            result.getSecondDerivativeV(), result.getMixedDerivativeUV()));
        expectNear(expected[3][0], result.getThirdDerivativeU(), "derivative uuu");
        expectNear(expected[0][3], result.getThirdDerivativeV(), "derivative vvv");
        expectNear(expected[2][1], result.getMixedDerivativeUUV(), "derivative uuv");
        expectNear(expected[1][2], result.getMixedDerivativeUVV(), "derivative uvv");
    }

    /** Bilinear patch of 4 x 3 x 0, for the values that can be computed by hand. */
    private static class RectangleSurface extends NurbsSurface
    {
        private static RangedArray2D<Vector3Dd> getRectanglePoles()
        {
            RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 2, 1, 2);
            poles.setValue(1, 1, new Vector3Dd(0.0, 0.0, 0.0));
            poles.setValue(2, 1, new Vector3Dd(4.0, 0.0, 0.0));
            poles.setValue(1, 2, new Vector3Dd(0.0, 3.0, 0.0));
            poles.setValue(2, 2, new Vector3Dd(4.0, 3.0, 0.0));
            return poles;
        }

        RectangleSurface()
        {
            super(getRectanglePoles(), NurbsTestDirection.toArray(0.0, 1.0), NurbsTestDirection.toArray(0.0, 1.0),
            NurbsTestDirection.toArray(2, 2), NurbsTestDirection.toArray(2, 2), 1, 1);
        }
    }

    /** Torus of radii 3 and 1: the product of two circles of four arcs. */
    private static class TorusSurface extends NurbsSurface
    {
        private static double getCircleWeight(int index)
        {
            return index % 2 == 0 ? Math.sqrt(0.5) : 1.0;
        }

        private static double getCircleCosine(int index)
        {
            return Math.cos((index - 1) * PI / 4.0) / getCircleWeight(index);
        }

        private static double getCircleSine(int index)
        {
            return Math.sin((index - 1) * PI / 4.0) / getCircleWeight(index);
        }

        private static RangedArray2D<Vector3Dd> getTorusPoles()
        {
            RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 9, 1, 9);
            for (int row = 1; row <= 9; row++) {
                for (int column = 1; column <= 9; column++) {
                    double radius = 3.0 + getCircleCosine(column);
                    poles.setValue(row, column, new Vector3Dd(radius * getCircleCosine(row),
                        radius * getCircleSine(row), getCircleSine(column)));
                }
            }
            return poles;
        }

        private static RangedArray2DOfDoubles getTorusWeights()
        {
            RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles(1, 9, 1, 9);
            for (int row = 1; row <= 9; row++) {
                for (int column = 1; column <= 9; column++) {
                    weights.setValue(row, column, getCircleWeight(row) * getCircleWeight(column));
                }
            }
            return weights;
        }

        private static RangedArrayOfDoubles getCircleKnots()
        {
            return NurbsTestDirection.toArray(0.0, 1.0, 2.0, 3.0, 4.0);
        }

        private static RangedArrayOfInts getCircleMultiplicities()
        {
            return NurbsTestDirection.toArray(3, 2, 2, 2, 3);
        }

        TorusSurface()
        {
            super(getTorusPoles(), getTorusWeights(), getCircleKnots(), getCircleKnots(), getCircleMultiplicities(),
            getCircleMultiplicities(), 2, 2);
        }
    }

    /** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
    private static class FixedEvaluation extends AlternateSurfaceEvaluation
    {
        private final int answeredOrder;
        private boolean rejectsTheSurface = false;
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
        public boolean tryEvaluatePoint(double uParameter, double vParameter, Vector3Dd[] result)
        {
            result[0] = getFixed();
            return answeredOrder == 0;
        }

        @Override
        public boolean tryEvaluateUpToFirstDerivative(double uParameter, double vParameter,
            DifferentiableSurface.ValuesUpToFirstDerivative result)
        {
            result.setFirstDerivativeU(getFixed());
            return answeredOrder == 1;
        }

        @Override
        public boolean tryEvaluateUpToSecondDerivative(double uParameter, double vParameter,
            DifferentiableSurface.ValuesUpToSecondDerivative result)
        {
            result.setMixedDerivativeUV(getFixed());
            return answeredOrder == 2;
        }

        @Override
        public boolean tryEvaluateUpToThirdDerivative(double uParameter, double vParameter,
            DifferentiableSurface.ValuesUpToThirdDerivative result)
        {
            result.setMixedDerivativeUUV(getFixed());
            return answeredOrder == 3;
        }

        @Override public boolean tryEvaluateDerivative(double uParameter, double vParameter, int uDerivativeOrder,
            int vDerivativeOrder, Vector3Dd[] result)
        {
            result[0] = getFixed();
            return answeredOrder == 4;
        }

        @Override
        public void validate(DifferentiableSurface user)
        {
            validations++;
            if (rejectsTheSurface) {
                throw new IllegalArgumentException("FixedEvaluation");
            }
        }
    }

    @Test
    void PointsAndDerivativesAreTheOnesOfTheDefinition()
    {
        forEachSample(surface -> {
            for (double uParameter : getSomeParameters(surface.getUKnotSequence(), surface.getUDegree())) {
                for (double vParameter : getSomeParameters(surface.getVKnotSequence(), surface.getVDegree())) {
                    Vector3Dd[][] expected = new Vector3Dd[4][4];
                    for (int uOrder = 0; uOrder <= 3; uOrder++) {
                        for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                            expected[uOrder][vOrder] = NurbsTestReference.derivative(surface, uParameter, vParameter,
                                uOrder, vOrder);
                            if (uOrder + vOrder > 0) {
                                expectNear(expected[uOrder][vOrder],
                                    surface.evaluateDerivative(uParameter, vParameter, uOrder, vOrder), "derivative");
                            }
                        }
                    }
                    expectNear(expected[0][0], surface.evaluatePoint(uParameter, vParameter), "point");
                    DifferentiableSurface.ValuesUpToFirstDerivative result =
                        surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                    expectNear(expected[0][0], result.getPoint(), "point of D1");
                    expectNear(expected[1][0], result.getFirstDerivativeU(), "derivative u of D1");
                    expectNear(expected[0][1], result.getFirstDerivativeV(), "derivative v of D1");
                    expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
                    expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
                }
            }
        });
    }

    @Test
    void DerivativesOfHighOrderInBothDirections()
    {
        List<NurbsTestDirection> directions = NurbsTestReference.getNurbsTestDirections();
        for (int rationalMode = 0; rationalMode < 4; rationalMode++) {
            SampleNurbsSurface surface = new SampleNurbsSurface(directions.get(2), directions.get(4),
                (rationalMode & 1) != 0, (rationalMode & 2) != 0);
            for (int uOrder = 0; uOrder <= 4; uOrder++) {
                for (int vOrder = uOrder == 0 ? 1 : 0; vOrder <= 4; vOrder++) {
                    expectNear(NurbsTestReference.derivative(surface, 1.3, 0.1, uOrder, vOrder),
                        surface.evaluateDerivative(1.3, 0.1, uOrder, vOrder), "derivative");
                }
            }
        }
    }

    @Test
    void AtTheKnotsTheIntervalAtTheRightIsUsed()
    {
        forEachSample(surface -> {
            for (int uKnot = surface.getFirstUKnotIndex(); uKnot < surface.getLastUKnotIndex(); uKnot++) {
                double uParameter = surface.getUKnot(uKnot);
                double vParameter = surface.getVKnot(surface.getLastVKnotIndex() - 1);
                DifferentiableSurface.ValuesUpToFirstDerivative result =
                    surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                expectNear(NurbsTestReference.derivative(surface, uParameter, vParameter, 0, 0), result.getPoint(),
                    "point");
                expectNear(NurbsTestReference.derivative(surface, uParameter, vParameter, 1, 0),
                    result.getFirstDerivativeU(), "derivative u");
                expectNear(NurbsTestReference.derivative(surface, uParameter, vParameter, 0, 1),
                    result.getFirstDerivativeV(), "derivative v");
                expectNear(NurbsTestReference.derivative(surface, uParameter, vParameter, 1, 1),
                    surface.evaluateDerivative(uParameter, vParameter, 1, 1), "derivative uv");
            }
        });
    }

    @Test
    void LocalEvaluationUsesThePolynomialsOfThePatch()
    {
        forEachSample(surface -> {
            int uFirst = surface.getFirstUKnotIndex();
            int vLast = surface.getLastVKnotIndex();
            int uSpan = NurbsTestReference.findSpanOfKnot(surface.getUKnotSequence(), surface.getUKnot(uFirst));
            int vSpan = NurbsTestReference.findSpanOfKnot(surface.getVKnotSequence(), surface.getVKnot(vLast - 1));
            // The corner at the end of the first interval of u and at the start of the last one of v, and a point
            // inside
            for (double share : new double[] {0.0, 0.4}) {
                double uParameter = surface.getUKnot(uFirst + 1) - share * (
                    surface.getUKnot(uFirst + 1) - surface.getUKnot(uFirst));
                double vParameter = surface.getVKnot(vLast - 1) + share * (
                    surface.getVKnot(vLast) - surface.getVKnot(vLast - 1));
                Vector3Dd[][] expected = new Vector3Dd[4][4];
                for (int uOrder = 0; uOrder <= 3; uOrder++) {
                    for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                        expected[uOrder][vOrder] = NurbsTestReference.derivativeInSpan(surface, uSpan, vSpan,
                            uParameter, vParameter, uOrder, vOrder);
                    }
                }
                expectNear(expected[0][0], surface.evaluateLocalPoint(uParameter, vParameter, uFirst, uFirst + 1,
                    vLast - 1, vLast), "point");
                expectNear(expected[0][0], surface.computeLocalPoint(uParameter, vParameter, uFirst, uFirst + 1,
                    vLast - 1, vLast), "point of D0");
                DifferentiableSurface.ValuesUpToFirstDerivative firstValues =
                    surface.computeLocalUpToFirstDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1,
                    vLast);
                expectNear(expected[1][0], firstValues.getFirstDerivativeU(), "derivative u of D1");
                expectNear(expected[0][1], firstValues.getFirstDerivativeV(), "derivative v of D1");
                expectSecondOrder(expected, surface.computeLocalUpToSecondDerivative(uParameter, vParameter, uFirst,
                    uFirst + 1, vLast - 1, vLast));
                expectThirdOrder(expected, surface.computeLocalUpToThirdDerivative(uParameter, vParameter, uFirst,
                    uFirst + 1, vLast - 1, vLast));
                expectNear(expected[1][1], surface.evaluateLocalDerivative(uParameter, vParameter, uFirst, uFirst + 1,
                    vLast - 1, vLast, 1, 1), "local derivative");
            }
        });
    }

    @Test
    void APeriodicDirectionRepeats()
    {
        List<NurbsTestDirection> directions = NurbsTestReference.getNurbsTestDirections();
        SampleNurbsSurface surface = new SampleNurbsSurface(directions.get(6), directions.get(7), true, true);
        assertThat(surface.getUPeriod()).isEqualTo(4.0);
        assertThat(surface.getVPeriod()).isEqualTo(4.0);
        assertThat(surface.isUClosed()).isTrue();
        assertThat(surface.isVClosed()).isTrue();
        Vector3Dd[][] expected = new Vector3Dd[4][4];
        for (int uOrder = 0; uOrder <= 3; uOrder++) {
            for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                expected[uOrder][vOrder] = NurbsTestReference.derivative(surface, 2.3, 3.4, uOrder, vOrder);
            }
        }
        for (int uPeriods : new int[] {-2, 0, 1}) {
            for (int vPeriods : new int[] {-1, 0, 3}) {
                double uParameter = 2.3 + 4.0 * uPeriods;
                double vParameter = 3.4 + 4.0 * vPeriods;
                expectNear(expected[0][0], surface.evaluatePoint(uParameter, vParameter), "point");
                expectNear(expected[1][1], surface.evaluateDerivative(uParameter, vParameter, 1, 1), "derivative uv");
                expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
                expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
                double[] uNormalized = {uParameter};
                double[] vNormalized = {vParameter};
                surface.normalizeParameters(uNormalized, vNormalized);
                assertThat(uNormalized[0]).isCloseTo(2.3, within(1e-14));
                assertThat(vNormalized[0]).isCloseTo(3.4, within(1e-14));
            }
        }
    }

    @Test
    void WrongArgumentsOfTheEvaluationThrow()
    {
        RectangleSurface surface = new RectangleSurface();
        assertThatThrownBy(() -> surface.evaluateDerivative(0.5, 0.5, 0, 0))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> surface.evaluateDerivative(0.5, 0.5, -1, 2))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> surface.evaluateDerivative(0.5, 0.5, 2, -1))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> surface.evaluateLocalPoint(0.5, 0.5, 1, 1, 1, 2))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> surface.evaluateLocalPoint(0.5, 0.5, 1, 2, 2, 2))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> surface.hasUContinuityOrder(-1)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void ATorusIsExact()
    {
        TorusSurface torus = new TorusSurface();
        assertThat(torus.isUClosed()).isTrue();
        assertThat(torus.isVClosed()).isTrue();
        for (int uSample = 0; uSample < 20; uSample++) {
            for (int vSample = 0; vSample < 20; vSample++) {
                DifferentiableSurface.ValuesUpToFirstDerivative result =
                    torus.evaluateUpToFirstDerivative(uSample / 5.0, vSample / 5.0);
                Vector3Dd point = result.getPoint();
                double ringDistance = Math.sqrt(point.x() * point.x() + point.y() * point.y()) - 3.0;
                assertThat(ringDistance * ringDistance + point.z() * point.z()).isCloseTo(1.0, within(1e-14));
                // The normal goes to the circle of the centers
                Vector3Dd normal = result.getFirstDerivativeU().crossProduct(result.getFirstDerivativeV()).normalized();
                double scale = 3.0 / (ringDistance + 3.0);
                Vector3Dd center = new Vector3Dd(point.x() * scale, point.y() * scale, 0.0);
                assertThat(normal.dotProduct(point.subtract(center))).isCloseTo(1.0, within(1e-13));
            }
        }
    }

    @Test
    void ClosedOnlyInTheDirectionWhoseEndsAreEqual()
    {
        RectangleSurface surface = new RectangleSurface();
        assertThat(surface.isUClosed()).isFalse();
        assertThat(surface.isVClosed()).isFalse();
        surface.setPole(2, 1, surface.getPole(1, 1));
        surface.setPole(2, 2, surface.getPole(1, 2));
        assertThat(surface.isUClosed()).isTrue();
        assertThat(surface.isVClosed()).isFalse();
    }

    @Test
    void IsoparametricCurvesAreInTheSurface()
    {
        forEachSample(surface -> {
            double uParameter = NurbsTestReference.getNurbsTestParameters(surface.getUKnotSequence(),
                surface.getUDegree()).get(1);
            double vParameter = NurbsTestReference.getNurbsTestParameters(surface.getVKnotSequence(),
                surface.getVDegree()).get(2);
            NurbsCurve curveAtU = surface.getUIsoparametricCurve(uParameter);
            NurbsCurve curveAtV = surface.getVIsoparametricCurve(vParameter);
            assertThat(curveAtU.getDegree()).isEqualTo(surface.getVDegree());
            assertThat(curveAtU.isPeriodic()).isEqualTo(surface.isVPeriodic());
            assertThat(curveAtV.getDegree()).isEqualTo(surface.getUDegree());
            assertThat(curveAtV.isPeriodic()).isEqualTo(surface.isUPeriodic());
            for (double parameter : NurbsTestReference.getNurbsTestParameters(surface.getVKnotSequence(),
                surface.getVDegree())) {
                expectNear(surface.evaluatePoint(uParameter, parameter), curveAtU.evaluatePoint(parameter),
                    "curve at u");
            }
            for (double parameter : NurbsTestReference.getNurbsTestParameters(surface.getUKnotSequence(),
                surface.getUDegree())) {
                expectNear(surface.evaluatePoint(parameter, vParameter), curveAtV.evaluatePoint(parameter),
                    "curve at v");
            }
        });
    }

    @Test
    void ResolutionLimitsTheDistanceBetweenPoints()
    {
        forEachSample(sample -> {
            NurbsSurface surface = sample.copy();
            double[] uTolerance = {0.0};
            double[] vTolerance = {0.0};
            surface.computeParametricTolerance(0.01, uTolerance, vTolerance);
            assertThat(uTolerance[0]).isGreaterThan(0.0);
            assertThat(vTolerance[0]).isGreaterThan(0.0);
            double uSpeed = 0.0;
            double vSpeed = 0.0;
            for (double uParameter : NurbsTestReference.getNurbsTestParameters(surface.getUKnotSequence(),
                surface.getUDegree())) {
                for (double vParameter : NurbsTestReference.getNurbsTestParameters(surface.getVKnotSequence(),
                    surface.getVDegree())) {
                    DifferentiableSurface.ValuesUpToFirstDerivative result =
                        surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                    uSpeed = Math.max(uSpeed, result.getFirstDerivativeU().length());
                    vSpeed = Math.max(vSpeed, result.getFirstDerivativeV().length());
                }
            }
            assertThat(uSpeed * uTolerance[0]).isLessThanOrEqualTo(0.01 * (1.0 + 1e-12));
            assertThat(vSpeed * vTolerance[0]).isLessThanOrEqualTo(0.01 * (1.0 + 1e-12));
        });
    }

    @Test
    void ResolutionIsExchangedWithTheParameters()
    {
        forEachSample(surface -> {
            NurbsSurface original = surface.copy();
            NurbsSurface exchanged = surface.copy();
            double[] uTolerance = {0.0};
            double[] vTolerance = {0.0};
            double[] exchangedUTolerance = {0.0};
            double[] exchangedVTolerance = {0.0};
            original.computeParametricTolerance(0.01, uTolerance, vTolerance);
            exchanged.exchangeUV();
            exchanged.computeParametricTolerance(0.01, exchangedUTolerance, exchangedVTolerance);
            assertThat(exchangedVTolerance[0]).isCloseTo(uTolerance[0], within(1e-12 * uTolerance[0]));
            assertThat(exchangedUTolerance[0]).isCloseTo(vTolerance[0], within(1e-12 * vTolerance[0]));
        });
    }

    @Test
    void ResolutionIsComputedAgainAfterAChange()
    {
        RectangleSurface surface = new RectangleSurface();
        // The distance is shared by both parameters, that can change at the same time in perpendicular directions
        double distanceShare = Math.sqrt(0.5);
        double[] uTolerance = {0.0};
        double[] vTolerance = {0.0};
        surface.computeParametricTolerance(1.0, uTolerance, vTolerance);
        assertThat(uTolerance[0]).isCloseTo(distanceShare / 4.0, within(4.0 * Math.ulp(distanceShare / 4.0)));
        assertThat(vTolerance[0]).isCloseTo(distanceShare / 3.0, within(4.0 * Math.ulp(distanceShare / 3.0)));
        surface.exchangeUV();
        surface.computeParametricTolerance(1.0, uTolerance, vTolerance);
        assertThat(uTolerance[0]).isCloseTo(distanceShare / 3.0, within(4.0 * Math.ulp(distanceShare / 3.0)));
        assertThat(vTolerance[0]).isCloseTo(distanceShare / 4.0, within(4.0 * Math.ulp(distanceShare / 4.0)));
    }

    @Test
    void ContinuityIsTheLowestOfBothDirections()
    {
        List<NurbsTestDirection> directions = NurbsTestReference.getNurbsTestDirections();
        // C1 and C2
        SampleNurbsSurface surface = new SampleNurbsSurface(directions.get(2), directions.get(3), false, false);
        assertThat(surface.getContinuity()).isEqualTo(ContinuityOrder.CONTINUITY_C1);
        assertThat(surface.hasUContinuityOrder(2)).isFalse();
        assertThat(surface.hasVContinuityOrder(2)).isTrue();
        assertThat(surface.getUKnotDistribution()).isEqualTo(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM);
        assertThat(surface.getVKnotDistribution()).isEqualTo(BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM);
        double[] uFirst = {0.0};
        double[] uLast = {0.0};
        double[] vFirst = {0.0};
        double[] vLast = {0.0};
        surface.computeBounds(uFirst, uLast, vFirst, vLast);
        assertThat(uFirst[0]).isEqualTo(0.0);
        assertThat(uLast[0]).isEqualTo(3.0);
        assertThat(vFirst[0]).isEqualTo(3.0); // without full multiplicity the domain is not the one of the knots
        assertThat(vLast[0]).isEqualTo(6.0);

        int[] firstKnot = {0};
        int[] lastKnot = {0};
        surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot);
        assertThat(firstKnot[0]).isEqualTo(2);
        assertThat(lastKnot[0]).isEqualTo(3);
        surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot, true);
        assertThat(firstKnot[0]).isEqualTo(5);
        surface.locateVParameter(5.0, 1e-9, firstKnot, lastKnot);
        assertThat(firstKnot[0]).isEqualTo(6);
        assertThat(lastKnot[0]).isEqualTo(6);
    }

    private static void expectAnswer(
        NurbsSurface surface, int answeredOrder, int order, int uOrder, int vOrder, Vector3Dd value)
    {
        Vector3Dd expected = order == answeredOrder ? FixedEvaluation.getFixed()
            : NurbsTestReference.derivative(surface, 0.4, 0.3, uOrder, vOrder);
        expectNear(expected, value, "value");
    }

    @Test
    void TheAlternateEvaluationIsAskedFirst()
    {
        List<NurbsTestDirection> directions = NurbsTestReference.getNurbsTestDirections();
        for (int answeredOrder = -1; answeredOrder <= 4; answeredOrder++) {
            SampleNurbsSurface surface = new SampleNurbsSurface(directions.get(2), directions.get(1), true, false);
            FixedEvaluation alternate = new FixedEvaluation(answeredOrder);
            surface.setAlternateEvaluation(alternate);
            assertThat(alternate.validations).isEqualTo(1);

            expectAnswer(surface, answeredOrder, 0, 0, 0, surface.evaluatePoint(0.4, 0.3));
            expectAnswer(surface, answeredOrder, 1, 1, 0, surface.evaluateUpToFirstDerivative(0.4, 0.3)
                .getFirstDerivativeU());
            expectAnswer(surface, answeredOrder, 2, 1, 1, surface.evaluateUpToSecondDerivative(0.4, 0.3)
                .getMixedDerivativeUV());
            expectAnswer(surface, answeredOrder, 3, 2, 1, surface.evaluateUpToThirdDerivative(0.4, 0.3)
                .getMixedDerivativeUUV());
            expectAnswer(surface, answeredOrder, 4, 2, 2, surface.evaluateDerivative(0.4, 0.3, 2, 2));
        }
    }

    @Test
    void TheAlternateEvaluationIsForgottenWithTheShape()
    {
        RectangleSurface surface = new RectangleSurface();
        FixedEvaluation alternate = new FixedEvaluation(0);
        surface.setAlternateEvaluation(alternate);
        NurbsSurface copy = surface.copy();
        surface.increaseDegree(1, 1); // it changes nothing
        assertThat(surface.hasAlternateEvaluation()).isTrue();
        surface.setPole(1, 1, new Vector3Dd(9.0, 9.0, 9.0));
        assertThat(surface.hasAlternateEvaluation()).isFalse();
        expectNear(new Vector3Dd(9.0, 9.0, 9.0), surface.evaluatePoint(0.0, 0.0), "point");
        assertThat(copy.getAlternateEvaluation()).isSameAs(alternate);
        assertThat(copy.getPole(1, 1).x()).isEqualTo(0.0);

        alternate.rejectsTheSurface = true;
        assertThatThrownBy(() -> surface.setAlternateEvaluation(alternate))
            .isInstanceOf(IllegalArgumentException.class);
        assertThat(surface.hasAlternateEvaluation()).isFalse();
    }
}
