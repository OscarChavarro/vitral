package vsdk.toolkit.environment.geometry.curve;

import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ParametricCurveTest
{
    private static final double EPSILON = 1.0e-12;

    private static Vector3Dd v(double x, double y)
    {
        return new Vector3Dd(x, y, 0);
    }

    private static Vector3Dd[] at(Vector3Dd... p)
    {
        return p;
    }

    private static void expectPoint(Vector3Dd actual, double x, double y)
    {
        assertThat(Vector3Dd.distance(actual, v(x, y))).isCloseTo(0, within(EPSILON));
    }

    /// From <0, 0> to <2, 0> with control point <1, 2>
    private static ParametricCurve quadratic()
    {
        final ParametricCurve curve = new ParametricCurve();

        curve.addPoint(at(v(0, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(2, 0), v(1, 2)), ParametricCurve.QUAD);
        return curve;
    }

    private static ParametricCurve bspline()
    {
        final ParametricCurve curve = new ParametricCurve();

        for ( Vector3Dd p : List.of(v(0, 0), v(1, 3), v(3, 3), v(4, 0), v(6, -1), v(8, 2)) ) {
            curve.addPoint(at(p), ParametricCurve.UNRBSPLINE);
        }
        return curve;
    }

    @ParameterizedTest
    @CsvSource({"0, 1, 1", "0.25, 1.5, 2", "1, 3, 5"})
    void given_aCorner_when_evaluating_then_itInterpolatesTheSegment(double t, double x, double y)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(at(v(3, 5)), ParametricCurve.CORNER);

        // Action
        final Vector3Dd point = curve.evaluate(1, t);

        // Assert
        expectPoint(point, x, y);
    }

    /// (1-t)^2 p0 + 2t(1-t) p1 + t^2 p2
    @ParameterizedTest
    @CsvSource({"0, 0, 0", "0.25, 0.5, 0.75", "0.5, 1, 1", "0.75, 1.5, 0.75", "1, 2, 0"})
    void given_aQuadratic_when_evaluating_then_itIsTheQuadraticBezierCurve(
        double t, double x, double y)
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();

        // Action
        final Vector3Dd point = curve.evaluate(1, t);

        // Assert
        expectPoint(point, x, y);
    }

    @ParameterizedTest
    @CsvSource({"0, 0, 0", "0.5, 1.5, 1.5", "1, 3, 0"})
    void given_aBezier_when_evaluating_then_itUsesTheControlsOfBothEnds(double t, double x, double y)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0), v(-9, -9), v(0, 2)), ParametricCurve.BEZIER);
        curve.addPoint(at(v(3, 0), v(3, 2), v(-9, -9)), ParametricCurve.BEZIER);

        // Action
        final Vector3Dd point = curve.evaluate(1, t);

        // Assert
        expectPoint(point, x, y);
    }

    /// Hermite with tangents <0, 6> and <0, -6> is the former Bezier curve
    @ParameterizedTest
    @CsvSource({"0, 0, 0", "0.5, 1.5, 1.5", "1, 3, 0"})
    void given_anHermite_when_evaluating_then_itUsesTheTangentsOfBothEnds(
        double t, double x, double y)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0), v(-9, -9), v(0, 6)), ParametricCurve.HERMITE);
        curve.addPoint(at(v(3, 0), v(0, -6), v(-9, -9)), ParametricCurve.HERMITE);

        // Action
        final Vector3Dd point = curve.evaluate(1, t);

        // Assert
        expectPoint(point, x, y);
    }

    @Test
    void given_aBspline_when_evaluatingTheEndsOfASegment_then_itGoesForward()
    {
        // 1. Arrange
        final ParametricCurve curve = bspline();

        // Action
        final Vector3Dd start = curve.evaluate(3, 0);
        final Vector3Dd end = curve.evaluate(3, 1);

        // Assert
        expectPoint(start, (0 + 4*1 + 3)/6.0, (0 + 4*3 + 3)/6.0);
        expectPoint(end, (1 + 4*3 + 4)/6.0, (3 + 4*3 + 0)/6.0);
    }

    @ParameterizedTest
    @ValueSource(ints = {3, 4})
    void given_aBspline_when_evaluatingConsecutiveSegments_then_theyAreJoined(int segment)
    {
        // 1. Arrange
        final ParametricCurve curve = bspline();

        // Action
        final Vector3Dd end = curve.evaluate(segment, 1);
        final Vector3Dd start = curve.evaluate(segment + 1, 0);

        // Assert
        assertThat(Vector3Dd.distance(end, start)).isCloseTo(0, within(EPSILON));
    }

    @Test
    void given_aBsplineWithFewPoints_when_sampling_then_itIsEmpty()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0)), ParametricCurve.UNRBSPLINE);
        curve.addPoint(at(v(1, 0)), ParametricCurve.UNRBSPLINE);
        curve.addPoint(at(v(2, 1)), ParametricCurve.UNRBSPLINE);

        // Action
        final Vector3Dd point = curve.evaluate(2, 0.5);
        final List<Vector3Dd> polyline = curve.calculatePoints(2, false);

        // Assert
        assertThat(point).isNull();
        assertThat(polyline).isEmpty();
    }

    @ParameterizedTest
    @ValueSource(ints = {ParametricCurve.BREAK, ParametricCurve.NUNRBSPLINE, ParametricCurve.CATMULLROM})
    void given_aTypeWithoutEvaluation_when_sampling_then_itIsEmpty(int type)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 0)), type);

        // Action
        final Vector3Dd point = curve.evaluate(1, 0.5);
        final List<Vector3Dd> polyline = curve.calculatePoints(1, false);

        // Assert
        assertThat(point).isNull();
        assertThat(polyline).isEmpty();
    }

    @Test
    void given_aCurveSegment_when_sampling_then_itHasTheApproximationSteps()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        final int initialSteps = curve.getApproximationSteps();
        curve.setApproximationSteps(4);

        // Action
        final List<Vector3Dd> polyline = curve.calculatePoints(1, false);

        // Assert
        assertThat(initialSteps).isEqualTo(50);
        assertThat(curve.getApproximationSteps()).isEqualTo(4);
        assertThat(polyline).hasSize(5);
        expectPoint(polyline.get(0), 0, 0);
        expectPoint(polyline.get(2), 1, 1);
        expectPoint(polyline.get(4), 2, 0);
    }

    @ParameterizedTest
    @CsvSource({"false, 2", "true, 5"})
    void given_aCorner_when_sampling_then_itIsDividedOnlyIfAsked(boolean withBrokenRects, int size)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(4, 4)), ParametricCurve.CORNER);
        curve.setApproximationSteps(4);

        // Action
        final List<Vector3Dd> polyline = curve.calculatePoints(1, withBrokenRects);

        // Assert
        assertThat(polyline).hasSize(size);
        expectPoint(polyline.get(0), 0, 0);
        expectPoint(polyline.get(size - 1), 4, 4);
    }

    /// The first segment after a break used to be drawn as a straight line
    @Test
    void given_aPieceAfterABreak_when_sampling_then_itsFirstSegmentIsCurved()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(v(10, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(12, 0), v(11, 2)), ParametricCurve.QUAD);
        curve.setApproximationSteps(2);

        // Action
        final List<Vector3Dd> breakSegment = curve.calculatePoints(2, false);
        final List<Vector3Dd> startSegment = curve.calculatePoints(3, false);
        final List<Vector3Dd> polyline = curve.calculatePoints(4, false);

        // Assert
        assertThat(curve.getNumPieces()).isEqualTo(2);
        assertThat(breakSegment).isEmpty();
        assertThat(startSegment).isEmpty();
        assertThat(polyline).hasSize(3);
        expectPoint(polyline.get(1), 11, 1);
    }

    @Test
    void given_aBsplineAfterABreak_when_sampling_then_itStartsAtItsFourthPoint()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        curve.addPoint(null, ParametricCurve.BREAK);
        for ( int i = 0; i < 4; i++ ) {
            curve.addPoint(at(v(i, 5)), ParametricCurve.UNRBSPLINE);
        }
        curve.setApproximationSteps(1);

        // Action
        final List<Vector3Dd> third = curve.calculatePoints(5, false);
        final List<Vector3Dd> fourth = curve.calculatePoints(6, false);

        // Assert
        assertThat(third).isEmpty();
        assertThat(fourth).hasSize(2);
        expectPoint(fourth.get(0), 1, 5);
        expectPoint(fourth.get(1), 2, 5);
    }

    @Test
    void given_aCurveWithNegativeCoordinates_when_gettingMinMax_then_itIsTight()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(new Vector3Dd(-5, -6, -7)), ParametricCurve.CORNER);
        curve.addPoint(at(new Vector3Dd(-1, -8, -2)), ParametricCurve.CORNER);

        // Action
        final double[] minMax = curve.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(-5, -8, -7, -1, -6, -2);
    }

    @Test
    void given_aQuadratic_when_gettingMinMax_then_itIsTheOneOfTheCurveAndNotOfItsControls()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();

        // Action
        final double[] minMax = curve.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(new double[] {0, 0, 0, 2, 1, 0}, within(EPSILON));
    }

    @ParameterizedTest
    @CsvSource({"0, 0, 0", "2, 0, 0", "4, 0, 0", "2, 0.05, 0", "2, 0.2, -1", "-0.2, 0, -1",
        "4.2, 0, -1", "7, 0, -1", "10, 3, 0", "10, 6.2, -1"})
    void given_aBrokenPolyline_when_testingContainment_then_itsSegmentsAreTheLimit(
        double x, double y, int expected)
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(0, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(4, 0)), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(v(10, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(10, 6)), ParametricCurve.CORNER);

        // Action
        final int containment = curve.doContainmentTest(v(x, y), 0.1);

        // Assert
        assertThat(containment).isEqualTo(expected);
        assertThat(Geometry.LIMIT).isZero();
        assertThat(Geometry.OUTSIDE).isEqualTo(-1);
    }

    @Test
    void given_aSegmentOfOnePoint_when_testingContainment_then_itIsThatPoint()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPointAt(at(v(1, 1)), ParametricCurve.CORNER, 1);

        // Action
        final int near = curve.doContainmentTest(v(1, 1.05), 0.1);
        final int far = curve.doContainmentTest(v(1, 1.5), 0.1);

        // Assert
        assertThat(near).isEqualTo(Geometry.LIMIT);
        assertThat(far).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_aBrokenCurve_when_exportingLines_then_thePiecesAreNotJoined()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(v(10, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(v(12, 0)), ParametricCurve.CORNER);
        curve.setApproximationSteps(3);

        // Action
        final Calligraphic3DBuffer lines = curve.exportToCalligraphic3DBuffer();

        // Assert
        assertThat(lines.getNumLines()).isEqualTo(4);
    }

    @Test
    void given_consecutiveEqualPoints_when_adding_then_theyAreStoredOnce()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();

        // Action
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPointAt(null, ParametricCurve.BREAK, 0);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);

        // Assert
        assertThat(curve.getTypes()).containsExactly(ParametricCurve.CORNER, ParametricCurve.BREAK,
            ParametricCurve.CORNER);
    }

    @Test
    void given_consecutivePointsWithEqualControls_when_adding_then_theyAreStoredOnce()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();

        // Action
        curve.addPoint(at(v(1, 1), v(0, 1), v(2, 1)), ParametricCurve.BEZIER);
        curve.addPoint(at(v(1, 1), v(0, 1), v(2, 1 + 1.0e-7)), ParametricCurve.BEZIER);

        // Assert
        assertThat(curve.getTypes()).containsExactly(ParametricCurve.BEZIER);
    }

    @Test
    void given_consecutivePointsWithADifferentParameter_when_adding_then_allAreStored()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();

        // Action: always the same place, with another control, type or number of controls
        curve.addPoint(at(v(1, 1), v(0, 1), v(2, 1)), ParametricCurve.BEZIER);
        curve.addPoint(at(v(1, 1), v(0, 2), v(2, 1)), ParametricCurve.BEZIER);
        curve.addPoint(at(v(1, 1), v(0, 2), v(3, 1)), ParametricCurve.BEZIER);
        curve.addPoint(at(v(1, 1), v(0, 2), v(3, 1)), ParametricCurve.HERMITE);
        curve.addPoint(at(v(1, 1), v(0, 2)), ParametricCurve.QUAD);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 1 + 1.0e-5)), ParametricCurve.CORNER);

        // Assert
        assertThat(curve.getPointSize()).isEqualTo(7);
    }

    @Test
    void given_incompletePoints_when_adding_then_theyAreStored()
    {
        // 1. Arrange
        final ParametricCurve curve = new ParametricCurve();

        // Action
        curve.addPoint(at(), ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(at((Vector3Dd)null), ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.CORNER);
        curve.addPoint(at(v(1, 1)), ParametricCurve.CORNER);

        // Assert
        assertThat(curve.getPointSize()).isEqualTo(6);
    }

    @Test
    void given_aCurve_when_editingItsPoints_then_theyChange()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        final Vector3Dd[] inserted = at(v(1, 1));
        final Vector3Dd[] replaced = at(v(7, 7));

        // Action
        curve.addPointAt(inserted, ParametricCurve.CORNER, 1);
        curve.setPointAt(replaced, 0);
        curve.removePoint(2);

        // Assert
        assertThat(curve.getPointSize()).isEqualTo(2);
        assertThat(curve.getPoint(0)).isSameAs(replaced);
        assertThat(curve.getPoint(1)).isSameAs(inserted);
        assertThat(curve.getTypes()).containsExactly(ParametricCurve.CORNER, ParametricCurve.CORNER);
    }

    /// A curve is infinitely thin
    @Test
    void given_aCurve_when_intersectingARay_then_thereIsNoHit()
    {
        // 1. Arrange
        final ParametricCurve curve = quadratic();
        final Ray ray = new Ray(v(-1, 0), v(1, 0));

        // Action
        final boolean hit = curve.doIntersectionFirstHit(ray, new RayHit());

        // Assert
        assertThat(hit).isFalse();
        assertThat(curve.doIntersectionFirstHit(ray)).isNull();
    }
}
