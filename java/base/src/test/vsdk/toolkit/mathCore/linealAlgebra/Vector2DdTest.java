package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class Vector2DdTest
{
    private static final double EPS = 1.0e-9;

    @ParameterizedTest
    @MethodSource("addCases")
    void given_twoVectors_when_adding_then_componentsMatch(
        Vector2Dd a, Vector2Dd b, Vector2Dd expected)
    {
        // Action
        Vector2Dd c = a.add(b);

        // Assert
        assertThat(c.epsilonEquals(expected, EPS)).isTrue();
    }

    private static Stream<Arguments> addCases()
    {
        return Stream.of(
            Arguments.of(new Vector2Dd(1.5, -2.0), new Vector2Dd(-0.5, 3.0),
                new Vector2Dd(1.0, 1.0)),
            Arguments.of(new Vector2Dd(0.0, 0.0), new Vector2Dd(0.0, 0.0),
                new Vector2Dd(0.0, 0.0)),
            Arguments.of(new Vector2Dd(1.0e-12, -1.0e-12), new Vector2Dd(-1.0e-12, 1.0e-12),
                new Vector2Dd(0.0, 0.0))
        );
    }

    @ParameterizedTest
    @MethodSource("scaleCases")
    void given_vector_when_scaling_then_componentsAndLengthScale(
        Vector2Dd v, double scalar, Vector2Dd expected)
    {
        // Action
        Vector2Dd scaled = v.multiply(scalar);

        // Assert
        assertThat(scaled.epsilonEquals(expected, 1.0e-12)).isTrue();
        assertThat(scaled.length()).isCloseTo(
            Math.abs(scalar) * v.length(),
            org.assertj.core.data.Offset.offset(1.0e-12));
    }

    private static Stream<Arguments> scaleCases()
    {
        return Stream.of(
            Arguments.of(new Vector2Dd(2.0, -3.0), 2.5, new Vector2Dd(5.0, -7.5)),
            Arguments.of(new Vector2Dd(0.0, 0.0), 9.0, new Vector2Dd(0.0, 0.0)),
            Arguments.of(new Vector2Dd(4.0, -8.0), 0.0, new Vector2Dd(0.0, 0.0))
        );
    }

    @Test
    void given_vector_when_usingWithMethods_then_originalRemainsImmutable()
    {
        // 1. Arrange
        Vector2Dd v = new Vector2Dd(3.0, 4.0);

        // Action
        Vector2Dd withX = v.withX(10.0);
        Vector2Dd withY = v.withY(-1.0);

        // Assert
        assertThat(withX.epsilonEquals(new Vector2Dd(10.0, 4.0), EPS)).isTrue();
        assertThat(withY.epsilonEquals(new Vector2Dd(3.0, -1.0), EPS)).isTrue();
        assertThat(v.epsilonEquals(new Vector2Dd(3.0, 4.0), EPS)).isTrue();
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector2Dd a = new Vector2Dd(1.0, 2.0);
        Vector2Dd b = new Vector2Dd(1.0 + 1.0e-7, 2.0 - 1.0e-7);

        // Action
        boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
        boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_vectors_when_subtract_then_lengthSquaredIsExact()
    {
        // Action
        final Vector2Dd d = new Vector2Dd(4.0, -1.0).subtract(new Vector2Dd(1.0, 3.0));

        // Assert
        assertThat(d.x()).isEqualTo(3.0);
        assertThat(d.y()).isEqualTo(-4.0);

        // Action
        final double lengthSquared = d.lengthSquared();

        // Assert
        assertThat(lengthSquared).isEqualTo(25.0);
    }

    @Test
    void given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent()
    {
        // 1. Arrange
        final Vector2Dd original = new Vector2Dd(1.0, 2.0);

        // Action
        final Vector2Dd copy = Vector2Dd.copyOf(original);

        // Assert
        assertThat(copy).isEqualTo(original).hasSameHashCodeAs(original).isNotSameAs(original);
        assertThat(original)
            .isEqualTo(original)
            .isNotEqualTo(new Vector2Dd(9.0, 2.0))
            .isNotEqualTo(new Vector2Dd(1.0, 9.0))
            .isNotEqualTo(null)
            .isNotEqualTo("vector");
        assertThat(original.epsilonEquals(copy)).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(new Vector2Dd(1.1, 2.0))).isFalse();
        assertThat(original.epsilonEquals(new Vector2Dd(1.0, 2.1))).isFalse();
        assertThatThrownBy(() -> Vector2Dd.copyOf(null)).isInstanceOf(NullPointerException.class);
    }

    @Test
    void given_twoPoints_when_distance_then_itIsEuclidean()
    {
        // Action
        final double distance = Vector2Dd.distance(new Vector2Dd(1.0, -1.0), new Vector2Dd(-2.0, 3.0));

        // Assert
        assertThat(distance).isEqualTo(5.0);
    }

    @Test
    void given_vector_when_written_then_itHasTwoDecimals()
    {
        // Action / Assert
        assertThat(new Vector2Dd(1.0, 2.5).toString()).isEqualTo("<1.00, 2.50>");
    }
}
