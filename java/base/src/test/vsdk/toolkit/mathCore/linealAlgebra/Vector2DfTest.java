package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.*;

class Vector2DfTest
{
    private static final float EPS = 1.0e-6f;

    @ParameterizedTest
    @MethodSource("addCases")
    void given_twoVectors_when_adding_then_componentsMatch(
        Vector2Df a, Vector2Df b, Vector2Df expected)
    {
        // Action
        Vector2Df c = a.add(b);

        // Assert
        assertThat(c.epsilonEquals(expected, EPS)).isTrue();
    }

    private static Stream<Arguments> addCases()
    {
        return Stream.of(
            Arguments.of(new Vector2Df(1.5f, -2.0f), new Vector2Df(-0.5f, 3.0f),
                new Vector2Df(1.0f, 1.0f)),
            Arguments.of(new Vector2Df(0.0f, 0.0f), new Vector2Df(0.0f, 0.0f),
                new Vector2Df(0.0f, 0.0f)),
            Arguments.of(new Vector2Df(1.0e-6f, -1.0e-6f), new Vector2Df(-1.0e-6f, 1.0e-6f),
                new Vector2Df(0.0f, 0.0f))
        );
    }

    @ParameterizedTest
    @MethodSource("scaleCases")
    void given_vector_when_scaling_then_componentsAndLengthScale(
        Vector2Df v, float scalar, Vector2Df expected)
    {
        // Action
        Vector2Df scaled = v.multiply(scalar);

        // Assert
        assertThat(scaled.epsilonEquals(expected, 1.0e-5f)).isTrue();
        assertThat(scaled.length()).isCloseTo(
            Math.abs(scalar) * v.length(),
            org.assertj.core.data.Offset.offset(1.0e-5f));
    }

    private static Stream<Arguments> scaleCases()
    {
        return Stream.of(
            Arguments.of(new Vector2Df(2.0f, -3.0f), 2.5f, new Vector2Df(5.0f, -7.5f)),
            Arguments.of(new Vector2Df(0.0f, 0.0f), 9.0f, new Vector2Df(0.0f, 0.0f)),
            Arguments.of(new Vector2Df(4.0f, -8.0f), 0.0f, new Vector2Df(0.0f, 0.0f))
        );
    }

    @Test
    void given_vector_when_usingWithMethods_then_originalRemainsImmutable()
    {
        // 1. Arrange
        Vector2Df v = new Vector2Df(3.0f, 4.0f);

        // Action
        Vector2Df withX = v.withX(10.0f);
        Vector2Df withY = v.withY(-1.0f);

        // Assert
        assertThat(withX.epsilonEquals(new Vector2Df(10.0f, 4.0f), EPS)).isTrue();
        assertThat(withY.epsilonEquals(new Vector2Df(3.0f, -1.0f), EPS)).isTrue();
        assertThat(v.epsilonEquals(new Vector2Df(3.0f, 4.0f), EPS)).isTrue();
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector2Df a = new Vector2Df(1.0f, 2.0f);
        Vector2Df b = new Vector2Df(1.0f + 1.0e-4f, 2.0f - 1.0e-4f);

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

    // Cases of
    // `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector2DfTest.cpp`,
    // with the same names.

    @Test
    void SubtractAndLengthSquared()
    {
        // Action
        final Vector2Df d = new Vector2Df(4.0f, -1.0f).subtract(new Vector2Df(1.0f, 3.0f));
        final float lengthSquared = d.lengthSquared();

        // Assert
        expectEq(d.x(), 3.0f);
        expectEq(d.y(), -4.0f);
        expectEq(lengthSquared, 25.0f);
    }

    @Test
    void given_vector_when_constructedFromOthers_then_componentsAreKept()
    {
        // Action
        final Vector2Df zero = new Vector2Df();
        final Vector2Df narrowed = new Vector2Df(new Vector2Dd(0.1, -2.0));
        final Vector2Df copy = new Vector2Df(narrowed);

        // Assert
        assertThat(zero.x()).isZero();
        assertThat(zero.y()).isZero();
        assertThat(narrowed.x()).isEqualTo(0.1f);
        assertThat(narrowed.y()).isEqualTo(-2.0f);
        assertThat(copy.epsilonEquals(narrowed, 0.0f)).isTrue();
    }

    @Test
    void given_vector_when_epsilonEqualsWithoutTolerance_then_everyComponentCounts()
    {
        // 1. Arrange
        final Vector2Df vector = new Vector2Df(1.0f, 2.0f);

        // Action
        final boolean matchesItself = vector.epsilonEquals(new Vector2Df(1.0f, 2.0f));
        final boolean matchesOtherX = vector.epsilonEquals(new Vector2Df(1.1f, 2.0f));
        final boolean matchesOtherY = vector.epsilonEquals(new Vector2Df(1.0f, 2.1f));
        final boolean matchesNothing = vector.epsilonEquals(null);

        // Assert
        assertThat(matchesItself).isTrue();
        assertThat(matchesOtherX).isFalse();
        assertThat(matchesOtherY).isFalse();
        assertThat(matchesNothing).isFalse();
    }
}
