package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class BSplineBasisTest
{
    /** Cubic, with the knots 0, 1 and 3; the one of the middle is double. */
    private static BSplineBasis cubicBasis()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 3);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        knots.setValue(3, 3.0);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, 3);
        multiplicities.setValue(1, 4);
        multiplicities.setValue(2, 2);
        multiplicities.setValue(3, 4);
        return new BSplineBasis(knots, multiplicities, 3, false);
    }

    /** Quadratic and periodic, with the knots 0, 1, 2 and 4. */
    private static BSplineBasis periodicBasis()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 4);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        knots.setValue(3, 2.0);
        knots.setValue(4, 4.0);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, 4);
        multiplicities.setValue(1, 1);
        multiplicities.setValue(2, 2);
        multiplicities.setValue(3, 1);
        multiplicities.setValue(4, 1);
        return new BSplineBasis(knots, multiplicities, 2, true);
    }

    @Test
    void DerivedData()
    {
        BSplineBasis basis = cubicBasis();
        assertThat(basis.getNumberOfFunctions()).isEqualTo(6);
        assertThat(basis.getFlatKnots().getLength()).isEqualTo(10);
        assertThat(basis.getFirstParameter()).isEqualTo(0.0);
        assertThat(basis.getLastParameter()).isEqualTo(3.0);
        assertThat(basis.getContinuity()).isEqualTo(ContinuityOrder.CONTINUITY_C1);
        assertThat(basis.hasContinuityOrder(1)).isTrue();
        assertThat(basis.hasContinuityOrder(2)).isFalse();
    }

    @Test
    void RejectsInvalidData()
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 1.0);
        knots.setValue(2, 1.0);
        RangedArrayOfInts multiplicities = RangedArrayOfInts.filled(1, 2, 2);
        assertThatThrownBy(() -> new BSplineBasis(knots, multiplicities, 1, false))
            .isInstanceOf(InvalidBSplineException.class);
        knots.setValue(2, 2.0);
        assertThatThrownBy(() -> new BSplineBasis(knots, multiplicities, 0, false))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatThrownBy(() -> new BSplineBasis(knots, RangedArrayOfInts.filled(1, 3, 2), 1, false))
            .isInstanceOf(InvalidBSplineException.class);
        assertThatCode(() -> new BSplineBasis(knots, multiplicities, 1, false)).doesNotThrowAnyException();
    }

    @Test
    void LocatesKnotsAroundAParameter()
    {
        BSplineBasis basis = cubicBasis();
        int[] firstIndex = {0};
        int[] lastIndex = {0};
        basis.locate(2.0, 1.0e-9, firstIndex, lastIndex, false);
        assertThat(firstIndex[0]).isEqualTo(2);
        assertThat(lastIndex[0]).isEqualTo(3);
        basis.locate(1.0, 1.0e-9, firstIndex, lastIndex, false);
        assertThat(firstIndex[0]).isEqualTo(2);
        assertThat(lastIndex[0]).isEqualTo(2);
        basis.locate(2.0, 1.0e-9, firstIndex, lastIndex, true);
        assertThat(firstIndex[0]).isEqualTo(6);
        assertThat(lastIndex[0]).isEqualTo(7);
        basis.locate(-1.0, 1.0e-9, firstIndex, lastIndex, false);
        assertThat(firstIndex[0]).isEqualTo(0);
        assertThat(lastIndex[0]).isEqualTo(1);
    }

    @Test
    void PeriodicParameterAndOrigin()
    {
        BSplineBasis basis = periodicBasis();
        assertThat(basis.getNumberOfFunctions()).isEqualTo(4);
        double parameter = 9.0;
        parameter = basis.normalizeParameter(parameter);
        assertThat(parameter).isEqualTo(1.0);
        parameter = -1.0;
        parameter = basis.normalizeParameter(parameter);
        assertThat(parameter).isEqualTo(3.0);

        assertThat(basis.moveOrigin(3)).isEqualTo(4);
        assertThat(basis.getFirstParameter()).isEqualTo(2.0);
        assertThat(basis.getLastParameter()).isEqualTo(6.0);
        assertThat(basis.getKnots().getValue(3)).isEqualTo(5.0);
        assertThat(basis.getMultiplicities().getValue(3)).isEqualTo(2);
    }

    @Test
    void ChangesOfKnots()
    {
        BSplineBasis basis = cubicBasis();
        assertThat(basis.setKnot(2, 1.0)).isFalse();
        assertThat(basis.setKnot(2, 2.5)).isTrue();
        assertThatThrownBy(() -> basis.setKnot(2, 3.0)).isInstanceOf(InvalidBSplineException.class);
        basis.translate(1.0);
        assertThat(basis.getFirstParameter()).isEqualTo(1.0);
        assertThat(basis.getKnots().getValue(2)).isEqualTo(3.5);
        basis.reverse();
        assertThat(basis.getFirstParameter()).isEqualTo(1.0);
        assertThat(basis.getKnots().getValue(2)).isEqualTo(1.5);
    }
}
