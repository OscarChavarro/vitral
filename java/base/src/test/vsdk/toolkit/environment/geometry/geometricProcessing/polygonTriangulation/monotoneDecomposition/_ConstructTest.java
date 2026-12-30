package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.HashSet;
import java.util.Objects;
import java.util.Set;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
Properties of the steps of the algorithm of [SEID1991].3
*/
class _ConstructTest
{
    @ParameterizedTest
    @ValueSource(ints = { 1, 2, 3, 100, 50000 })
    void given_anyNumberOfSegments_when_ordered_then_eachOneIsChosenOnce(int n)
    {
        // 1. Arrange
        _RandomSegmentOrder.generateRandomOrdering(n);
        Set<Integer> chosen = new HashSet<>();

        // Action
        for ( int i = 0; i < n; i++ ) {
            chosen.add(_RandomSegmentOrder.chooseSegment());
        }

        // Assert
        assertThat(chosen).hasSize(n).allMatch(i -> i >= 1 && i <= n);
    }

    @ParameterizedTest
    @CsvSource({ "1,0", "2,1", "3,1", "4,2", "15,2", "16,3", "65535,3", "65536,4" })
    void given_aNumberOfSegments_when_scheduled_then_thePhasesAreTheIteratedLogarithm(
        int n, int expected)
    {
        // Action
        int phases = _InsertionBatchSchedule.mathLogStarN(n);

        // Assert
        assertThat(phases).isEqualTo(expected);
        assertThat(_InsertionBatchSchedule.mathN(n, 0)).isEqualTo(1);
        for ( int h = 1; h <= phases; h++ ) {
            assertThat(_InsertionBatchSchedule.mathN(n, h))
                .isGreaterThanOrEqualTo(_InsertionBatchSchedule.mathN(n, h - 1))
                .isLessThanOrEqualTo(n);
        }
    }

    @Test
    void given_pointsWithTheSameY_when_compared_then_theLeftOneIsLower()
    {
        // 1. Arrange
        Vector2Dd left = new Vector2Dd(1, 5);
        Vector2Dd right = new Vector2Dd(2, 5);
        Vector2Dd higher = new Vector2Dd(0, 5 + 1e-15);

        // Action / Assert
        assertThat(_Construct.greaterThan(right, left)).isTrue();
        assertThat(_Construct.lessThan(left, right)).isTrue();
        assertThat(_Construct.greaterThan(higher, right)).isTrue();
        assertThat(_Construct.greaterThan(left, left)).isFalse();
        assertThat(_Construct.greaterThanEqualTo(left, left)).isTrue();
        assertThat(_Construct.equalTo(left, right)).isFalse();
    }

    /**
    Each vertex and each segment adds one trapezoid to the first one, in any order
    */
    @ParameterizedTest
    @ValueSource(ints = { 3, 4, 10, 100, 1000 })
    void given_aContour_when_decomposed_then_thereAreTwoTrapezoidsPerVertexAndOneMore(int n)
    {
        // 1. Arrange
        double[] vertices = new double[2*n];
        for ( int i = 0; i < n; i++ ) {
            double radius = 5 + (i*37 % 101)/20.0;
            vertices[2*i] = radius*Math.cos(i*2*Math.PI/n);
            vertices[2*i+1] = radius*Math.sin(i*2*Math.PI/n);
        }
        _SegmentTableBuilder.prepareSegments(vertices, n, new int[] { n }, 1);
        _RandomSegmentOrder.generateRandomOrdering(n);

        // Action
        _Construct.constructTrapezoids(n);

        // Assert
        long count = _Construct.getTrapezoids().stream()
            .filter(Objects::nonNull)
            .filter(t -> t.getStatus() == _Construct.ST_VALID)
            .count();
        assertThat(count).isEqualTo(2*n + 1);
    }
}
