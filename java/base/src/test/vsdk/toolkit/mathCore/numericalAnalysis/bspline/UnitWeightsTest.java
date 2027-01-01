package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;

import static org.assertj.core.api.Assertions.assertThat;

class UnitWeightsTest
{
    @Test
    void Curve_SmallSize_ReturnsNonOwning()
    {
        int numberOfPoles = 10;
        RangedArrayOfDoubles weights = UnitWeights.forCurve(numberOfPoles);

        assertThat(weights.getLower()).isEqualTo(1);
        assertThat(weights.getUpper()).isEqualTo(numberOfPoles);
        assertThat(weights.getLength()).isEqualTo(numberOfPoles);
        assertThat(weights.isDeletable()).isFalse();

        for (int poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            assertThat(weights.getValue(poleIndex)).isEqualTo(1.0);
        }
    }

    @Test
    void Curve_MaxSize_ReturnsNonOwning()
    {
        int numberOfPoles = UnitWeights.getMaximumSize();
        RangedArrayOfDoubles weights = UnitWeights.forCurve(numberOfPoles);

        assertThat(weights.getLength()).isEqualTo(numberOfPoles);
        assertThat(weights.isDeletable()).isFalse();

        assertThat(weights.getValue(1)).isEqualTo(1.0);
        assertThat(weights.getValue(numberOfPoles)).isEqualTo(1.0);
    }

    @Test
    void Curve_OverMaxSize_ReturnsOwning()
    {
        int numberOfPoles = UnitWeights.getMaximumSize() + 1;
        RangedArrayOfDoubles weights = UnitWeights.forCurve(numberOfPoles);

        assertThat(weights.getLower()).isEqualTo(1);
        assertThat(weights.getUpper()).isEqualTo(numberOfPoles);
        assertThat(weights.getLength()).isEqualTo(numberOfPoles);
        assertThat(weights.isDeletable()).isTrue();

        for (int poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            assertThat(weights.getValue(poleIndex)).isEqualTo(1.0);
        }
    }

    @Test
    void Curve_SingleElement()
    {
        RangedArrayOfDoubles weights = UnitWeights.forCurve(1);

        assertThat(weights.getLength()).isEqualTo(1);
        assertThat(weights.isDeletable()).isFalse();
        assertThat(weights.getValue(1)).isEqualTo(1.0);
    }

    @Test
    void MaxSize_IsPositive()
    {
        assertThat(UnitWeights.getMaximumSize()).isGreaterThan(0);
        assertThat(UnitWeights.getMaximumSize()).isEqualTo(2049);
    }

    @Test
    void Surface_SmallSurface_ReturnsNonOwning()
    {
        int numberOfUPoles = 4;
        int numberOfVPoles = 5;
        RangedArray2DOfDoubles weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        assertThat(weights.getColLength()).isEqualTo(numberOfUPoles);
        assertThat(weights.getRowLength()).isEqualTo(numberOfVPoles);
        assertThat(weights.size()).isEqualTo(numberOfUPoles * numberOfVPoles);
        assertThat(weights.isDeletable()).isFalse();

        for (int row = 1; row <= numberOfUPoles; row++) {
            for (int column = 1; column <= numberOfVPoles; column++) {
                assertThat(weights.getValue(row, column)).isEqualTo(1.0);
            }
        }
    }

    @Test
    void Surface_MaxBezierSize_ReturnsNonOwning()
    {
        // Max Bezier: 26x26 = 676 poles, well within limit
        int numberOfUPoles = 26;
        int numberOfVPoles = 26;
        RangedArray2DOfDoubles weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        assertThat(weights.size()).isEqualTo(numberOfUPoles * numberOfVPoles);
        assertThat(weights.isDeletable()).isFalse();
        assertThat(weights.getValue(1, 1)).isEqualTo(1.0);
        assertThat(weights.getValue(numberOfUPoles, numberOfVPoles)).isEqualTo(1.0);
    }

    @Test
    void Surface_AtMaxLimit_ReturnsNonOwning()
    {
        // Exactly at the limit: 2049 total poles
        int numberOfUPoles = 3;
        int numberOfVPoles = 683;
        RangedArray2DOfDoubles weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        assertThat(weights.size()).isEqualTo(numberOfUPoles * numberOfVPoles);
        assertThat(weights.isDeletable()).isFalse();
        assertThat(weights.getValue(1, 1)).isEqualTo(1.0);
        assertThat(weights.getValue(numberOfUPoles, numberOfVPoles)).isEqualTo(1.0);
    }

    @Test
    void Surface_OverMaxLimit_ReturnsOwning()
    {
        // Over the limit: needs allocation
        int numberOfUPoles = 50;
        int numberOfVPoles = 50;
        RangedArray2DOfDoubles weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        assertThat(weights.getColLength()).isEqualTo(numberOfUPoles);
        assertThat(weights.getRowLength()).isEqualTo(numberOfVPoles);
        assertThat(weights.size()).isEqualTo(numberOfUPoles * numberOfVPoles);
        assertThat(weights.isDeletable()).isTrue();

        for (int row = 1; row <= numberOfUPoles; row++) {
            for (int column = 1; column <= numberOfVPoles; column++) {
                assertThat(weights.getValue(row, column)).isEqualTo(1.0);
            }
        }
    }

    @Test
    void Surface_SingleElement()
    {
        RangedArray2DOfDoubles weights = UnitWeights.forSurface(1, 1);

        assertThat(weights.size()).isEqualTo(1);
        assertThat(weights.isDeletable()).isFalse();
        assertThat(weights.getValue(1, 1)).isEqualTo(1.0);
    }
}
