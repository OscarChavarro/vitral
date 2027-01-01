package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.NoSuchElementException;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.nurbs._NurbsCurveData;
import vsdk.toolkit.environment.geometry.curve.nurbs._NurbsCurveEvaluation;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class NurbsSurfaceDataTest
{
    /** Quadratic in u, linear in v, with the pole (2, 2) higher than the others. */
    private static _NurbsSurfaceData patch()
    {
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 3, 1, 2);
        for (int row = 1; row <= 3; row++) {
            for (int column = 1; column <= 2; column++) {
                poles.setValue(row, column, new Vector3Dd(row, column, row == 2 && column == 2 ? 2.0 : 0.0));
            }
        }
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        return new _NurbsSurfaceData(poles, knots, knots, RangedArrayOfInts.filled(1, 2, 3),
            RangedArrayOfInts.filled(1, 2, 2), 2, 1, false, false);
    }

    @Test
    void WeightsMakeEachDirectionRational()
    {
        _NurbsSurfaceData data = patch();
        assertThat(data.isRational()).isFalse();
        data.setWeightLine(true, 2, RangedArrayOfDoubles.filled(1, 2, 3.0));
        assertThat(data.isURational()).isFalse();
        assertThat(data.isVRational()).isTrue();
        data.exchangeUV();
        assertThat(data.isURational()).isTrue();
        assertThat(data.isVRational()).isFalse();
        assertThat(data.getUBasis().getDegree()).isEqualTo(1);
        assertThat(data.getWeightsArray().getValue(1, 2)).isEqualTo(3.0);
    }

    @Test
    void IsoCurvesAreInTheSurface()
    {
        _NurbsSurfaceData data = patch();
        Vector3Dd point = _NurbsSurfaceEvaluation.evaluatePoint(data, 0.25, 0.5);
        _NurbsCurveData curveAtU = _NurbsSurfaceEvaluation.extractIsoparametricCurve(data, true, 0.25, true);
        _NurbsCurveData curveAtV = _NurbsSurfaceEvaluation.extractIsoparametricCurve(data, false, 0.5, true);
        assertThat(_NurbsCurveEvaluation.evaluatePoint(curveAtU, 0.5).distance(point)).isLessThan(1.0e-15);
        assertThat(_NurbsCurveEvaluation.evaluatePoint(curveAtV, 0.25).distance(point)).isLessThan(1.0e-15);
    }

    @Test
    void SegmentKeepsTheShape()
    {
        _NurbsSurfaceData data = patch();
        Vector3Dd before = _NurbsSurfaceEvaluation.evaluatePoint(data, 0.3, 0.6);
        _NurbsSurfaceModification.segment(data, new _NurbsSurfaceModification.Interval(0.2, 0.5, 1.0e-9, true),
            new _NurbsSurfaceModification.Interval(0.5, 0.9, 1.0e-9, true));
        assertThat(data.getUBasis().getFirstParameter()).isEqualTo(0.2);
        assertThat(data.getVBasis().getLastParameter()).isEqualTo(0.9);
        assertThat(data.getNumberOfUPoles()).isEqualTo(3);
        assertThat(_NurbsSurfaceEvaluation.evaluatePoint(data, 0.3, 0.6).distance(before)).isLessThan(1.0e-15);
    }

    @Test
    void WrongArgumentsThrow()
    {
        RangedArray2D<Vector3Dd> poles = RangedArray2D.filled(1, 3, 1, 2, new Vector3Dd());
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        NurbsSurface surface = new NurbsSurface(
            poles, knots, knots, RangedArrayOfInts.filled(1, 2, 3), RangedArrayOfInts.filled(1, 2, 2), 2, 1);
        assertThatThrownBy(() -> surface.getUKnot(0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.getVMultiplicity(3)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.getPole(4, 1)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.getPole(1, 0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> surface.getUPeriod()).isInstanceOf(NoSuchElementException.class);
        assertThatThrownBy(() -> surface.getVPeriod()).isInstanceOf(NoSuchElementException.class);
    }
}
