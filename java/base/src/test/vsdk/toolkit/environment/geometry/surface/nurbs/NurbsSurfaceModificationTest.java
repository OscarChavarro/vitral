package vsdk.toolkit.environment.geometry.surface.nurbs;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.nurbs.InvalidNurbsSegmentException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class NurbsSurfaceModificationTest
{
    /** Knots 0, 1, 2...: the ends have full multiplicity if the direction is not periodic. */
    private record Direction(int degree, int spans, boolean periodic)
    {
        int getNumberOfPoles()
        {
            return periodic ? spans : spans + degree;
        }

        RangedArrayOfDoubles getKnots()
        {
            RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, spans + 1);
            for (int knotIndex = 1; knotIndex <= spans + 1; knotIndex++) {
                knots.setValue(knotIndex, knotIndex - 1);
            }
            return knots;
        }

        RangedArrayOfInts getMultiplicities()
        {
            RangedArrayOfInts multiplicities = RangedArrayOfInts.filled(1, spans + 1, 1);
            if (!periodic) {
                multiplicities.setValue(1, degree + 1);
                multiplicities.setValue(spans + 1, degree + 1);
            }
            return multiplicities;
        }
    }

    private static RangedArray2D<Vector3Dd> polesOf(int rows, int columns)
    {
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, rows, 1, columns);
        for (int row = 1; row <= rows; row++) {
            for (int column = 1; column <= columns; column++) {
                poles.setValue(row, column, new Vector3Dd(row, column, (row * row + 2 * column) % 5));
            }
        }
        return poles;
    }

    private static RangedArray2DOfDoubles weightsOf(int rows, int columns)
    {
        RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles(1, rows, 1, columns);
        for (int row = 1; row <= rows; row++) {
            for (int column = 1; column <= columns; column++) {
                weights.setValue(row, column, 1.0 + 0.25 * ((row + 2 * column) % 4));
            }
        }
        return weights;
    }

    /** Rational surface with the poles of polesOf. */
    private static class SampleSurface extends NurbsSurface
    {
        SampleSurface(Direction uDirection, Direction vDirection)
        {
            super(polesOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
                weightsOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()), uDirection.getKnots(),
                vDirection.getKnots(), uDirection.getMultiplicities(), vDirection.getMultiplicities(),
                uDirection.degree(), vDirection.degree(), uDirection.periodic(), vDirection.periodic());
        }
    }

    private static void expectSameShape(NurbsSurface expected, NurbsSurface surface)
    {
        double[] uFirstParameter = {0.0};
        double[] uLastParameter = {0.0};
        double[] vFirstParameter = {0.0};
        double[] vLastParameter = {0.0};
        expected.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        for (int uSample = 0; uSample <= 12; uSample++) {
            for (int vSample = 0; vSample <= 12; vSample++) {
                double uParameter = uFirstParameter[0] + (uLastParameter[0] - uFirstParameter[0]) * uSample / 12.0;
                double vParameter = vFirstParameter[0] + (vLastParameter[0] - vFirstParameter[0]) * vSample / 12.0;
                assertThat(surface.evaluatePoint(uParameter, vParameter)
                    .distance(expected.evaluatePoint(uParameter, vParameter)))
                    .as("u " + uParameter + ", v " + vParameter).isLessThanOrEqualTo(1e-9);
            }
        }
    }

    @Test
    void MovePointWithoutInfluenceOfThePolesChangesNothing()
    {
        SampleSurface surface = new SampleSurface(new Direction(2, 4, false), new Direction(3, 3, false));
        int[][] moved = {{-1}, {-1}, {-1}, {-1}};
        // The poles 5 and 6 of u have no influence at 0.5; the ones of v have it
        surface.movePoint(0.5, 0.5, new Vector3Dd(9.0, 9.0, 9.0), 5, 6, 1, 6, moved[0], moved[1], moved[2], moved[3]);
        for (int[] index : moved) {
            assertThat(index[0]).isEqualTo(0);
        }
        surface.movePoint(3.5, 0.5, new Vector3Dd(9.0, 9.0, 9.0), 1, 6, 5, 6, moved[0], moved[1], moved[2], moved[3]);
        for (int[] index : moved) {
            assertThat(index[0]).isEqualTo(0);
        }
        expectSameShape(new SampleSurface(new Direction(2, 4, false), new Direction(3, 3, false)), surface);
    }

    @Test
    void MovePointReachesTheTargetInEverySpan()
    {
        Direction[] directions = {new Direction(2, 4, false), new Direction(2, 6, true), new Direction(3, 4, true),
            new Direction(3, 3, true), new Direction(1, 2, true)};
        Vector3Dd target = new Vector3Dd(-3.0, 8.0, 2.0);
        for (Direction uDirection : directions) {
            for (Direction vDirection : directions) {
                for (int uSpan = uDirection.periodic() ? -1 : 0;
                    uSpan < uDirection.spans() + (uDirection.periodic() ? 1 : 0); uSpan++) {
                    for (int vSpan = vDirection.periodic() ? -1 : 0;
                        vSpan < vDirection.spans() + (vDirection.periodic() ? 1 : 0); vSpan++) {
                        SampleSurface surface = new SampleSurface(uDirection, vDirection);
                        int[][] moved = {{0}, {0}, {0}, {0}};
                        surface.movePoint(uSpan + 0.3, vSpan + 0.6, target, 1, uDirection.getNumberOfPoles(), 1,
                            vDirection.getNumberOfPoles(), moved[0], moved[1], moved[2], moved[3]);
                        for (int[] index : moved) {
                            assertThat(index[0]).isGreaterThanOrEqualTo(1);
                        }
                        assertThat(surface.evaluatePoint(uSpan + 0.3, vSpan + 0.6).distance(target))
                            .as("degrees %s, %s, span %s, %s", uDirection.degree(), vDirection.degree(), uSpan, vSpan)
                            .isLessThanOrEqualTo(1e-9);
                    }
                }
            }
        }
    }

    @Test
    void IncreaseDegreeWithoutFullMultiplicityAtTheEndsKeepsTheShape()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 7);
        for (int knotIndex = 1; knotIndex <= 7; knotIndex++) {
            knots.setValue(knotIndex, knotIndex * knotIndex);
        }
        RangedArrayOfInts multiplicities = RangedArrayOfInts.filled(1, 7, 1);
        NurbsSurface original = new NurbsSurface(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
        NurbsSurface surface = new NurbsSurface(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
        surface.increaseDegree(4, 2);
        assertThat(surface.getUDegree()).isEqualTo(4);
        assertThat(surface.getVDegree()).isEqualTo(2);
        expectSameShape(original, surface);
    }

    @Test
    void APeriodicDirectionNeedsKnotsForItsDegree()
    {
        assertThatCode(() -> new SampleSurface(new Direction(3, 3, true), new Direction(2, 2, false)))
            .doesNotThrowAnyException();
        assertThatThrownBy(() -> new SampleSurface(new Direction(3, 2, true), new Direction(2, 2, false)))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> new SampleSurface(new Direction(2, 2, false), new Direction(5, 1, true)))
            .isInstanceOf(InvalidBSplineException.class);

        SampleSurface surface = new SampleSurface(new Direction(3, 3, true), new Direction(2, 2, false));
        assertThat(surface.removeUKnot(2, 0, 1e10)).isFalse();
        assertThat(surface.getNumberOfUPoles()).isEqualTo(3);
    }

    @Test
    void SegmentThatStartsAtTheEndIsRejected()
    {
        SampleSurface original = new SampleSurface(new Direction(2, 3, false), new Direction(3, 2, false));
        SampleSurface surface = new SampleSurface(new Direction(2, 3, false), new Direction(3, 2, false));
        assertThatThrownBy(() -> surface.segment(3.0, 3.0, 0.0, 1.0)).isInstanceOf(InvalidNurbsSegmentException.class);
        assertThatThrownBy(() -> surface.segment(0.0, 1.0, 2.0 - 1e-10, 2.0))
            .isInstanceOf(InvalidNurbsSegmentException.class);
        assertThat(surface.getNumberOfUKnots()).isEqualTo(4);
        assertThat(surface.getNumberOfVKnots()).isEqualTo(3);
        expectSameShape(original, surface);
    }

    @Test
    void SegmentShorterThanTheToleranceHasPoles()
    {
        for (boolean periodic : new boolean[] {false, true}) {
            SampleSurface surface = new SampleSurface(new Direction(3, 5, periodic), new Direction(2, 2, false));
            surface.segment(2.0 - 9e-9, 2.0 - 1e-9, 0.0, 1.0);
            assertThat(surface.getNumberOfUKnots()).isEqualTo(2);
            assertThat(surface.getNumberOfUPoles()).isEqualTo(4);
            assertThat(surface.getNumberOfVPoles()).isEqualTo(3);
        }
    }

    @Test
    void CheckAndSegmentKeepsADirectionThatIsNotCut()
    {
        // The start of the period is a little before its first knot, that is at the end of the previous period
        SampleSurface original = new SampleSurface(new Direction(3, 5, true), new Direction(2, 3, false));
        SampleSurface surface = new SampleSurface(new Direction(3, 5, true), new Direction(2, 3, false));
        surface.checkAndSegment(-1e-10, 5.0, 1.0, 2.0);
        assertThat(surface.isUPeriodic()).isTrue();
        assertThat(surface.getNumberOfUKnots()).isEqualTo(6);
        assertThat(surface.getNumberOfUPoles()).isEqualTo(5);
        assertThat(surface.getNumberOfVKnots()).isEqualTo(2);
        for (double uParameter : new double[] {0.2, 2.5, 4.9}) {
            assertThat(surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)))
                .isLessThanOrEqualTo(1e-9);
        }
    }

    @Test
    void CheckAndSegmentKeepsADirectionWithoutFullMultiplicityAtItsEnds()
    {
        RangedArrayOfDoubles uKnots = new RangedArrayOfDoubles(1, 5);
        for (int knotIndex = 1; knotIndex <= 5; knotIndex++) {
            uKnots.setValue(knotIndex, knotIndex - 1);
        }
        Direction vDirection = new Direction(2, 3, false);
        NurbsSurface original = new NurbsSurface(polesOf(3, 5), uKnots, vDirection.getKnots(),
            RangedArrayOfInts.filled(1, 5, 1), vDirection.getMultiplicities(), 1, 2);
        NurbsSurface surface = new NurbsSurface(polesOf(3, 5), uKnots, vDirection.getKnots(),
            RangedArrayOfInts.filled(1, 5, 1), vDirection.getMultiplicities(), 1, 2);
        surface.checkAndSegment(0.0, 4.0, 1.0, 2.0);
        assertThat(surface.getNumberOfUPoles()).isEqualTo(3);
        assertThat(surface.getNumberOfVPoles()).isEqualTo(3);
        for (double uParameter : new double[] {1.0, 1.5, 2.8}) {
            assertThat(surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)))
                .isLessThanOrEqualTo(1e-9);
        }
    }
}
