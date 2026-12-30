package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.common.VSDK;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.*;

class Vector3DfTest
{
    private static final float EPS = 1.0e-5f;

    @ParameterizedTest
    @MethodSource("crossCases")
    void given_vectors_when_crossProduct_then_resultIsExpected(
        Vector3Df a, Vector3Df b, Vector3Df expected)
    {
        // Action
        Vector3Df cross = a.crossProduct(b);
        final float aDot = cross.dotProduct(a);
        final float bDot = cross.dotProduct(b);

        // Assert
        assertThat(cross.epsilonEquals(expected, 1.0e-5f)).isTrue();
        assertThat(aDot).isCloseTo(0.0f, org.assertj.core.data.Offset.offset(1.0e-5f));
        assertThat(bDot).isCloseTo(0.0f, org.assertj.core.data.Offset.offset(1.0e-5f));
    }

    private static Stream<Arguments> crossCases()
    {
        return Stream.of(
            Arguments.of(new Vector3Df(1.0f, 0.0f, 0.0f), new Vector3Df(0.0f, 1.0f, 0.0f),
                new Vector3Df(0.0f, 0.0f, 1.0f)),
            Arguments.of(new Vector3Df(0.0f, 0.0f, 0.0f), new Vector3Df(1.0f, 2.0f, 3.0f),
                new Vector3Df(0.0f, 0.0f, 0.0f)),
            Arguments.of(new Vector3Df(1.0e-5f, 0.0f, 0.0f), new Vector3Df(0.0f, 1.0e-5f, 0.0f),
                new Vector3Df(0.0f, 0.0f, 1.0e-10f))
        );
    }

    @ParameterizedTest
    @MethodSource("normalizeCases")
    void given_vector_when_normalized_then_handlesZerosAndSmallValues(
        Vector3Df input, Vector3Df expected, float tolerance)
    {
        // Action
        Vector3Df normalized = input.normalized();

        // Assert
        assertThat(normalized.epsilonEquals(expected, tolerance)).isTrue();
    }

    private static Stream<Arguments> normalizeCases()
    {
        return Stream.of(
            Arguments.of(new Vector3Df(3.0f, 4.0f, 12.0f), new Vector3Df(3.0f, 4.0f, 12.0f).multiply(1.0f / 13.0f), 1.0e-5f),
            Arguments.of(new Vector3Df(0.0f, 0.0f, 0.0f), new Vector3Df(0.0f, 0.0f, 0.0f), 0.0f),
            Arguments.of(new Vector3Df((float) VSDK.EPSILON / 2.0f, 0.0f, 0.0f), new Vector3Df((float) VSDK.EPSILON / 2.0f, 0.0f, 0.0f), 0.0f)
        );
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector3Df a = new Vector3Df(1.0f, 2.0f, 3.0f);
        Vector3Df b = new Vector3Df(1.0f + 1.0e-4f, 2.0f, 3.0f - 1.0e-4f);

        // Action
        final boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
        final boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0f))
            .isInstanceOf(IllegalArgumentException.class);
    }

    // Cases of
    // `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector3DfTest.cpp`,
    // with the same names.

    @Test
    void LengthsAndDistances()
    {
        // 1. Arrange
        final Vector3Df a = new Vector3Df(1.0f, -2.0f, 2.0f);
        final Vector3Df b = new Vector3Df(4.0f, 2.0f, 2.0f);

        // Action
        final float lengthSquared = a.lengthSquared();
        final float manhattanLength = a.manhattanLength();
        final float distanceSquared = a.distanceSquared(b);
        final Vector3Df difference = b.subtract(a);

        // Assert
        expectEq(lengthSquared, 9.0f);
        expectEq(manhattanLength, 5.0f);
        expectEq(a.distance(b), 5.0f);
        expectEq(distanceSquared, 25.0f);
        expectEq(a.distance(b), difference.length());
    }

    @Test
    void MultiplyByInverseKeepsSmallDivisors()
    {
        // 1. Arrange
        final Vector3Df v = new Vector3Df(2.0f, 4.0f, -6.0f);
        // The factor is computed once: x * (1 / s), not x / s
        final float s = 3.0f;

        // Action
        final Vector3Df scaled = v.multiplyByInverse(2.0f, 1e-6f);
        final Vector3Df firstScaledByInverse = v.multiplyByInverse(1e-7f, 1e-6f);
        final Vector3Df secondScaledByInverse = v.multiplyByInverse(-1e-7f, 1e-6f);
        final Vector3Df thirdScaledByInverse =
            new Vector3Df(1.0f, 0.0f, 0.0f).multiplyByInverse(s, 1e-6f);

        // Assert
        expectEq(scaled.x(), 1.0f);
        expectEq(scaled.y(), 2.0f);
        expectEq(scaled.z(), -3.0f);
        expectTrue(firstScaledByInverse.equals(v));
        expectTrue(secondScaledByInverse.equals(v));
        expectEq(thirdScaledByInverse.x(), (1.0f / s) * 1.0f);
    }

    @Test
    void NormalizedWithEpsilon()
    {
        // 1. Arrange
        final float factor = 1.0f / 13.0f;
        final Vector3Df tiny = new Vector3Df(1e-8f, 0.0f, 0.0f);

        // Action
        final Vector3Df n = new Vector3Df(3.0f, 4.0f, 12.0f).normalized(1e-6f);
        final Vector3Df unitVector = tiny.normalized(1e-6f);

        // Assert
        expectEq(n.x(), factor * 3.0f);
        expectEq(n.y(), factor * 4.0f);
        expectEq(n.z(), factor * 12.0f);
        expectTrue(unitVector.equals(tiny));
    }

    @Test
    void DominantAxis()
    {
        // Action
        final int firstDominantAxis = new Vector3Df(-5.0f, 1.0f, 2.0f).dominantAxis();
        final int secondDominantAxis = new Vector3Df(1.0f, -5.0f, 2.0f).dominantAxis();
        final int thirdDominantAxis = new Vector3Df(1.0f, 2.0f, -5.0f).dominantAxis();
        final int fourthDominantAxis = new Vector3Df(3.0f, -3.0f, 3.0f).dominantAxis();
        final int fifthDominantAxis = new Vector3Df(1.0f, 3.0f, -3.0f).dominantAxis();

        // Assert
        expectEq(firstDominantAxis, 0);
        expectEq(secondDominantAxis, 1);
        expectEq(thirdDominantAxis, 2);
        expectEq(fourthDominantAxis, 0);
        expectEq(fifthDominantAxis, 1);
    }

    @Test
    void AssignmentReplacesValue()
    {
        // 1. Arrange
        Vector3Df v = new Vector3Df(1.0f, 2.0f, 3.0f);

        // Action
        v = v.withY(5.0f);

        // Assert
        expectTrue(v.equals(new Vector3Df(1.0f, 5.0f, 3.0f)));
    }
    @Test
    void indexedComponentsMatchNamedAccessors()
    {
        // 1. Arrange
        Vector3Df vector = new Vector3Df(1.5f, -2.0f, 3.25f);

        // Action
        final float firstComponent = vector.component(0);
        final float secondComponent = vector.component(1);
        final float thirdComponent = vector.component(2);

        // Assert
        expectEq(firstComponent, vector.x());
        expectEq(secondComponent, vector.y());
        expectEq(thirdComponent, vector.z());
    }

    @Test
    void given_vector_when_constructedOrChanged_then_onlyTheChosenComponentDiffers()
    {
        // 1. Arrange
        final Vector3Df original = new Vector3Df(new Vector3Dd(0.1, -2.0, 3.5));

        // Action
        final Vector3Df zero = new Vector3Df();
        final Vector3Df withX = original.withX(9.0f);
        final Vector3Df withZ = original.withZ(9.0f);

        // Assert
        assertThat(zero).isEqualTo(new Vector3Df(0.0f, 0.0f, 0.0f));
        assertThat(original).isEqualTo(new Vector3Df(0.1f, -2.0f, 3.5f));
        assertThat(withX).isEqualTo(new Vector3Df(9.0f, -2.0f, 3.5f));
        assertThat(withZ).isEqualTo(new Vector3Df(0.1f, -2.0f, 9.0f));
    }

    @Test
    void given_negativeDivisor_when_multiplyByInverse_then_vectorIsDivided()
    {
        // Action
        final Vector3Df divided = new Vector3Df(1.0f, -2.0f, 4.0f).multiplyByInverse(-2.0f, 1.0e-6f);

        // Assert
        assertThat(divided).isEqualTo(new Vector3Df(-0.5f, 1.0f, -2.0f));
    }

    @Test
    void given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent()
    {
        // 1. Arrange
        final Vector3Df original = new Vector3Df(1.0f, 2.0f, 3.0f);

        // Action
        final Vector3Df same = new Vector3Df(1.0f, 2.0f, 3.0f);

        // Assert
        assertThat(same).isEqualTo(original).hasSameHashCodeAs(original);
        assertThat(original)
            .isEqualTo(original)
            .isNotEqualTo(new Vector3Df(9.0f, 2.0f, 3.0f))
            .isNotEqualTo(new Vector3Df(1.0f, 9.0f, 3.0f))
            .isNotEqualTo(new Vector3Df(1.0f, 2.0f, 9.0f))
            .isNotEqualTo(null)
            .isNotEqualTo("vector");
        assertThat(original.epsilonEquals(same)).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(new Vector3Df(1.0f, 2.0f, 3.1f))).isFalse();
    }
}
