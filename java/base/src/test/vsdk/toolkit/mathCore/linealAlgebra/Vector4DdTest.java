package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class Vector4DdTest
{
    private static final double EPS = 1.0e-9;

    @ParameterizedTest
    @MethodSource("divideByWCases")
    void given_homogeneousVector_when_dividingByW_then_handlesEdgeCases(
        Vector4Dd input, Vector4Dd expected)
    {
        // Action
        Vector4Dd result = input.dividedByW();

        // Assert
        assertThat(result.epsilonEquals(expected, 1.0e-12)).isTrue();
    }

    private static Stream<Arguments> divideByWCases()
    {
        return Stream.of(
            Arguments.of(new Vector4Dd(4.0, 6.0, 8.0, 2.0), new Vector4Dd(2.0, 3.0, 4.0, 1.0)),
            Arguments.of(new Vector4Dd(1.0, 2.0, 3.0, 0.0), new Vector4Dd(1.0, 2.0, 3.0, 0.0)),
            Arguments.of(new Vector4Dd(1.0, 2.0, 3.0, 1.0e-12), new Vector4Dd(1.0, 2.0, 3.0, 1.0e-12))
        );
    }

    @Test
    void given_vectors_when_addAndScale_then_componentsMatch()
    {
        // 1. Arrange
        Vector4Dd a = new Vector4Dd(1.0, 2.0, 3.0, 1.0);
        Vector4Dd b = new Vector4Dd(-1.0, 4.0, 0.5, 2.0);

        Vector4Dd sum = a.add(b);

        // Action
        Vector4Dd scaled = sum.multiply(2.0);

        // Assert
        assertThat(scaled.epsilonEquals(new Vector4Dd(0.0, 12.0, 7.0, 6.0), EPS)).isTrue();
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector4Dd a = new Vector4Dd(1.0, 2.0, 3.0, 1.0);
        Vector4Dd b = new Vector4Dd(1.0, 2.0 + 1.0e-7, 3.0, 1.0);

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
    void given_vector_when_oneComponentIsReplaced_then_theOthersAndTheOriginalAreKept()
    {
        // 1. Arrange
        final Vector4Dd original = new Vector4Dd(1.0, 2.0, 3.0, 4.0);

        // Action
        final Vector4Dd withX = original.withX(9.0);
        final Vector4Dd withY = original.withY(9.0);
        final Vector4Dd withZ = original.withZ(9.0);
        final Vector4Dd withW = original.withW(9.0);

        // Assert
        assertThat(withX).isEqualTo(new Vector4Dd(9.0, 2.0, 3.0, 4.0)).isNotEqualTo(original);
        assertThat(withY).isEqualTo(new Vector4Dd(1.0, 9.0, 3.0, 4.0)).isNotEqualTo(original);
        assertThat(withZ).isEqualTo(new Vector4Dd(1.0, 2.0, 9.0, 4.0)).isNotEqualTo(original);
        assertThat(withW).isEqualTo(new Vector4Dd(1.0, 2.0, 3.0, 9.0)).isNotEqualTo(original);
        assertThat(original).isEqualTo(new Vector4Dd(1.0, 2.0, 3.0, 4.0));
    }

    @Test
    void given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent()
    {
        // 1. Arrange
        final Vector4Dd original = new Vector4Dd(1.0, 2.0, 3.0, 4.0);

        // Action
        final Vector4Dd copy = new Vector4Dd(original);

        // Assert
        assertThat(copy).isEqualTo(original).hasSameHashCodeAs(original).isNotSameAs(original);
        assertThat(original).isEqualTo(original).isNotEqualTo(null).isNotEqualTo("vector");
        assertThat(original.epsilonEquals(copy)).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(original.withX(1.1))).isFalse();
        assertThat(original.epsilonEquals(original.withY(2.1))).isFalse();
        assertThat(original.epsilonEquals(original.withZ(3.1))).isFalse();
        assertThat(original.epsilonEquals(original.withW(4.1))).isFalse();
        assertThatThrownBy(() -> new Vector4Dd((Vector4Dd)null))
            .isInstanceOf(NullPointerException.class);
    }

    @Test
    void given_vector_when_length_then_theFourComponentsContribute()
    {
        // Action
        final double length = new Vector4Dd(2.0, -4.0, 5.0, 6.0).length();

        // Assert
        // 4 + 16 + 25 + 36 = 81
        assertThat(length).isEqualTo(9.0);
    }
}
