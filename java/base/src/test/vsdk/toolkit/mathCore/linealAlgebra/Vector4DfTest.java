package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class Vector4DfTest
{
    private static final float EPS = 1.0e-5f;

    @ParameterizedTest
    @MethodSource("divideByWCases")
    void given_homogeneousVector_when_dividingByW_then_handlesEdgeCases(
        Vector4Df input, Vector4Df expected)
    {
        // Action
        Vector4Df result = input.dividedByW();

        // Assert
        assertThat(result.epsilonEquals(expected, 1.0e-5f)).isTrue();
    }

    private static Stream<Arguments> divideByWCases()
    {
        return Stream.of(
            Arguments.of(new Vector4Df(4.0f, 6.0f, 8.0f, 2.0f), new Vector4Df(2.0f, 3.0f, 4.0f, 1.0f)),
            Arguments.of(new Vector4Df(1.0f, 2.0f, 3.0f, 0.0f), new Vector4Df(1.0f, 2.0f, 3.0f, 0.0f)),
            Arguments.of(new Vector4Df(1.0f, 2.0f, 3.0f, 1.0e-8f), new Vector4Df(1.0f, 2.0f, 3.0f, 1.0e-8f))
        );
    }

    @Test
    void given_vectors_when_addAndScale_then_componentsMatch()
    {
        // 1. Arrange
        Vector4Df a = new Vector4Df(1.0f, 2.0f, 3.0f, 1.0f);
        Vector4Df b = new Vector4Df(-1.0f, 4.0f, 0.5f, 2.0f);

        Vector4Df sum = a.add(b);

        // Action
        Vector4Df scaled = sum.multiply(2.0f);

        // Assert
        assertThat(scaled.epsilonEquals(new Vector4Df(0.0f, 12.0f, 7.0f, 6.0f), EPS)).isTrue();
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector4Df a = new Vector4Df(1.0f, 2.0f, 3.0f, 1.0f);
        Vector4Df b = new Vector4Df(1.0f, 2.0f + 1.0e-4f, 3.0f, 1.0f);

        // Action
        boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
        boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0f))
            .isInstanceOf(IllegalArgumentException.class);
    }

    private static float[] components(Vector4Df v)
    {
        return new float[] {v.x(), v.y(), v.z(), v.w()};
    }

    @Test
    void given_otherVectors_when_constructed_then_pointsGetUnitW()
    {
        // Action
        final Vector4Df narrowed = new Vector4Df(new Vector4Dd(0.1, 2.0, 3.0, 4.0));
        final Vector4Df copy = new Vector4Df(narrowed);
        final Vector4Df point = new Vector4Df(new Vector3Df(5.0f, 6.0f, 7.0f));

        // Assert
        assertThat(components(narrowed)).containsExactly(0.1f, 2.0f, 3.0f, 4.0f);
        assertThat(components(copy)).containsExactly(0.1f, 2.0f, 3.0f, 4.0f);
        assertThat(components(point)).containsExactly(5.0f, 6.0f, 7.0f, 1.0f);
    }

    @Test
    void given_vector_when_oneComponentIsReplaced_then_theOthersAndTheOriginalAreKept()
    {
        // 1. Arrange
        final Vector4Df original = new Vector4Df(1.0f, 2.0f, 3.0f, 4.0f);

        // Action
        final Vector4Df withX = original.withX(9.0f);
        final Vector4Df withY = original.withY(9.0f);
        final Vector4Df withZ = original.withZ(9.0f);
        final Vector4Df withW = original.withW(9.0f);

        // Assert
        assertThat(components(withX)).containsExactly(9.0f, 2.0f, 3.0f, 4.0f);
        assertThat(components(withY)).containsExactly(1.0f, 9.0f, 3.0f, 4.0f);
        assertThat(components(withZ)).containsExactly(1.0f, 2.0f, 9.0f, 4.0f);
        assertThat(components(withW)).containsExactly(1.0f, 2.0f, 3.0f, 9.0f);
        assertThat(components(original)).containsExactly(1.0f, 2.0f, 3.0f, 4.0f);
    }

    @Test
    void given_vector_when_epsilonEqualsWithoutTolerance_then_everyComponentCounts()
    {
        // 1. Arrange
        final Vector4Df original = new Vector4Df(1.0f, 2.0f, 3.0f, 4.0f);

        // Action
        final boolean matchesItself = original.epsilonEquals(new Vector4Df(original));

        // Assert
        assertThat(matchesItself).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(original.withX(1.1f))).isFalse();
        assertThat(original.epsilonEquals(original.withY(2.1f))).isFalse();
        assertThat(original.epsilonEquals(original.withZ(3.1f))).isFalse();
        assertThat(original.epsilonEquals(original.withW(4.1f))).isFalse();
    }

    @Test
    void given_vector_when_length_then_theFourComponentsContribute()
    {
        // Action
        final float length = new Vector4Df(2.0f, -4.0f, 5.0f, 6.0f).length();

        // Assert
        // 4 + 16 + 25 + 36 = 81
        assertThat(length).isEqualTo(9.0f);
    }
}
