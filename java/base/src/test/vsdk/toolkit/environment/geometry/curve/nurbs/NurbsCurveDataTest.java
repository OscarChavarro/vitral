package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.NoSuchElementException;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class NurbsCurveDataTest
{
    /** Parabola through (0, 0, 0), (1, 1, 0) and (2, 0, 0). */
    private static _NurbsCurveData parabola()
    {
        RangedArray<Vector3Dd> poles = new RangedArray<>(1, 3);
        poles.setValue(1, new Vector3Dd(0.0, 0.0, 0.0));
        poles.setValue(2, new Vector3Dd(1.0, 2.0, 0.0));
        poles.setValue(3, new Vector3Dd(2.0, 0.0, 0.0));
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        return new _NurbsCurveData(poles, knots, RangedArrayOfInts.filled(1, 2, 3), 2, false);
    }

    @Test
    void NumberOfPolesIsTheOneOfTheBasis()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, 4, new Vector3Dd(0.0, 0.0, 0.0));
        assertThatThrownBy(() -> new _NurbsCurveData(poles, knots, RangedArrayOfInts.filled(1, 2, 3), 2, false))
            .isInstanceOf(InvalidBSplineException.class);
    }

    @Test
    void WeightsMakeTheCurveRational()
    {
        _NurbsCurveData data = parabola();
        assertThat(data.isRational()).isFalse();
        assertThat(data.getWeights()).isNull();

        data.setWeight(2, 3.0);
        assertThat(data.isRational()).isTrue();
        _NurbsCurveData copy = new _NurbsCurveData(data);
        assertThat(copy.getWeightsArray().getValue(2)).isEqualTo(3.0);
        // (0.5 * 3 * 2) / (0.25 + 0.5 * 3 + 0.25)
        assertThat(_NurbsCurveEvaluation.evaluatePoint(copy, 0.5).y()).isEqualTo(1.5);

        data.setWeight(2, 1.0);
        assertThat(data.isRational()).isFalse();
        assertThat(data.getWeightsArray().getValue(2)).isEqualTo(1.0);
        assertThat(_NurbsCurveEvaluation.evaluatePoint(data, 0.5).y()).isEqualTo(1.0);
    }

    @Test
    void ModificationKeepsTheShape()
    {
        _NurbsCurveData data = parabola();
        Vector3Dd before = _NurbsCurveEvaluation.evaluatePoint(data, 0.3);
        assertThat(_NurbsCurveModification.increaseDegree(data, 2)).isFalse();
        assertThat(_NurbsCurveModification.increaseDegree(data, 4)).isTrue();
        assertThat(_NurbsCurveModification.insertKnots(
            data, RangedArrayOfDoubles.filled(1, 1, 0.4), RangedArrayOfInts.filled(1, 1, 2), 1.0e-9, true)).isTrue();
        assertThat(data.getNumberOfPoles()).isEqualTo(data.getBasis().getNumberOfFunctions());
        assertThat(_NurbsCurveEvaluation.evaluatePoint(data, 0.3).distance(before)).isLessThan(1.0e-14);
    }

    @Test
    void WrongArgumentsThrow()
    {
        NurbsCurve curve = new NurbsCurve(parabola());
        assertThatThrownBy(() -> curve.getKnot(0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getKnot(3)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getMultiplicity(3)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getPole(0)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getPole(4)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getWeight(4)).isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> curve.getPeriod()).isInstanceOf(NoSuchElementException.class);
        assertThatThrownBy(() -> curve.hasContinuityOrder(-1)).isInstanceOf(IllegalArgumentException.class);
    }
}
