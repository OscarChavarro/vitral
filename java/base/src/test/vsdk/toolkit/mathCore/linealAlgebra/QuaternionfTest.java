package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class QuaternionfTest
{
    private static final float EPS = 1.0e-5f;

    @Test
    void given_copyFactory_when_copyingQuaternion_then_itKeepsValues()
    {
        // 1. Arrange
        Quaternionf source = new Quaternionf(new Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

        // Action
        Quaternionf copy = Quaternionf.copyOf(source);
        Vector3Df copyDirection = copy.direction();
        Vector3Df sourceDirection = source.direction();
        float copyMagnitude = copy.magnitude();
        float sourceMagnitude = source.magnitude();

        // Assert
        assertThat(copy).isNotSameAs(source);
        assertThat(copyDirection.epsilonEquals(sourceDirection, EPS)).isTrue();
        assertThat(copyMagnitude).isEqualTo(sourceMagnitude);
    }

    @ParameterizedTest
    @MethodSource("rotationCases")
    void given_unitQuaternions_when_rotatingVector_then_matchesExpected(
        Quaternionf q, Vector3Df input, Vector3Df expected)
    {
        // Action
        Vector3Df rotated = q.rotate(input);

        // Assert
        assertThat(rotated.epsilonEquals(expected, 1.0e-4f)).isTrue();
    }

    private static Stream<Arguments> rotationCases()
    {
        float half90 = (float) (Math.PI / 4.0);
        Quaternionf rotZ90 = new Quaternionf(new Vector3Df(0.0f, 0.0f, (float) Math.sin(half90)), (float) Math.cos(half90));
        Quaternionf identity = new Quaternionf(new Vector3Df(0.0f, 0.0f, 0.0f), 1.0f);

        return Stream.of(
            Arguments.of(rotZ90, new Vector3Df(1.0f, 0.0f, 0.0f), new Vector3Df(0.0f, 1.0f, 0.0f)),
            Arguments.of(identity, new Vector3Df(2.0f, -1.0f, 0.5f), new Vector3Df(2.0f, -1.0f, 0.5f))
        );
    }

    @Test
    void given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent()
    {
        // 1. Arrange
        Quaternionf q = new Quaternionf(new Vector3Df(0.0f, 3.0f, 4.0f), 12.0f);

        // Action
        Quaternionf normalized = q.normalized();
        Quaternionf conjugated = q.conjugated();
        Vector3Df conjugatedDirection = conjugated.direction();
        Vector3Df qDirection = q.direction();
        float conjugatedMagnitude = conjugated.magnitude();
        float qMagnitude = q.magnitude();

        // Assert
        assertThat(normalized.length()).isCloseTo(1.0f, org.assertj.core.data.Offset.offset(EPS));
        assertThat(conjugatedDirection.epsilonEquals(qDirection.multiply(-1.0f), EPS)).isTrue();
        assertThat(conjugatedMagnitude).isEqualTo(qMagnitude);
    }

    @Test
    void given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState()
    {
        // 1. Arrange
        Quaternionf q = new Quaternionf(new Vector3Df(0.0f, 0.0f, 0.0f), 0.0f);

        // Action
        Quaternionf normalized = q.normalized();

        // Assert
        assertThat(normalized.epsilonEquals(q, 0.0f)).isTrue();
    }

    @Test
    void given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Quaternionf a = new Quaternionf(new Vector3Df(0.0f, 0.5f, 0.0f), 0.8660254f);
        Quaternionf b = new Quaternionf(new Vector3Df(0.0f, 0.5001f, 0.0f), 0.8660254f);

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

    @Test
    void given_quaternion_when_partsAreReplaced_then_theOriginalIsKept()
    {
        // 1. Arrange
        final Quaternionf zero = new Quaternionf();

        // Action
        final Quaternionf identity = zero.withMagnitude(1.0f);
        final Quaternionf pure = zero.withDirection(new Vector3Df(1.0f, 2.0f, 3.0f));

        // Assert
        assertThat(zero.length()).isEqualTo(0.0f);
        assertThat(identity.rotate(new Vector3Df(4.0f, 5.0f, 6.0f)))
            .isEqualTo(new Vector3Df(4.0f, 5.0f, 6.0f));
        assertThat(pure.direction()).isEqualTo(new Vector3Df(1.0f, 2.0f, 3.0f));
        assertThat(pure.magnitude()).isEqualTo(0.0f);
    }

    @Test
    void given_doubleQuaternion_when_narrowed_then_bothPartsAreRoundedToFloat()
    {
        // Action
        final Quaternionf narrowed =
            new Quaternionf(new Quaterniond(new Vector3Dd(0.1, 0.2, 0.3), 0.4));

        // Assert
        assertThat(narrowed.direction()).isEqualTo(new Vector3Df(0.1f, 0.2f, 0.3f));
        assertThat(narrowed.magnitude()).isEqualTo(0.4f);
    }

    @Test
    void given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount()
    {
        // 1. Arrange
        final Quaternionf original = new Quaternionf(new Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

        // Action
        final boolean matchesItself = original.epsilonEquals(Quaternionf.copyOf(original));

        // Assert
        assertThat(matchesItself).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(original.withMagnitude(4.1f))).isFalse();
        assertThat(original.epsilonEquals(original.withDirection(new Vector3Df(1.0f, 2.0f, 3.1f))))
            .isFalse();
    }

    @Test
    void given_quaternion_when_written_then_bothPartsAreShown()
    {
        // Action / Assert
        assertThat(new Quaternionf(new Vector3Df(1.0f, 2.5f, -3.0f), 4.0f).toString())
            .isEqualTo("<1.00, 2.50, -3.00> / 4.00");
    }
}
