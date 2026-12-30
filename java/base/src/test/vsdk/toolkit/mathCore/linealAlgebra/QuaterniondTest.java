package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class QuaterniondTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_copyFactory_when_copyingQuaternion_then_itKeepsValues()
    {
        // 1. Arrange
        Quaterniond source = new Quaterniond(new Vector3Dd(1.0, 2.0, 3.0), 4.0);

        // Action
        Quaterniond copy = Quaterniond.copyOf(source);
        Vector3Dd copyDirection = copy.direction();
        Vector3Dd sourceDirection = source.direction();
        double copyMagnitude = copy.magnitude();
        double sourceMagnitude = source.magnitude();

        // Assert
        assertThat(copy).isNotSameAs(source);
        assertThat(copyDirection.epsilonEquals(sourceDirection, EPS)).isTrue();
        assertThat(copyMagnitude).isEqualTo(sourceMagnitude);
    }

    @ParameterizedTest
    @MethodSource("rotationCases")
    void given_unitQuaternions_when_rotatingVector_then_matchesExpected(
        Quaterniond q, Vector3Dd input, Vector3Dd expected)
    {
        // Action
        Vector3Dd rotated = q.rotate(input);

        // Assert
        assertThat(rotated.epsilonEquals(expected, 1.0e-8)).isTrue();
    }

    private static Stream<Arguments> rotationCases()
    {
        double half90 = Math.PI / 4.0;
        Quaterniond rotZ90 = new Quaterniond(new Vector3Dd(0.0, 0.0, Math.sin(half90)), Math.cos(half90));
        Quaterniond identity = new Quaterniond(new Vector3Dd(0.0, 0.0, 0.0), 1.0);

        return Stream.of(
            Arguments.of(rotZ90, new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0)),
            Arguments.of(identity, new Vector3Dd(2.0, -1.0, 0.5), new Vector3Dd(2.0, -1.0, 0.5))
        );
    }

    @Test
    void given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent()
    {
        // 1. Arrange
        Quaterniond q = new Quaterniond(new Vector3Dd(0.0, 3.0, 4.0), 12.0);

        // Action
        Quaterniond normalized = q.normalized();
        Quaterniond conjugated = q.conjugated();
        Vector3Dd conjugatedDirection = conjugated.direction();
        Vector3Dd qDirection = q.direction();
        double conjugatedMagnitude = conjugated.magnitude();
        double qMagnitude = q.magnitude();

        // Assert
        assertThat(normalized.length()).isCloseTo(1.0, org.assertj.core.data.Offset.offset(EPS));
        assertThat(conjugatedDirection.epsilonEquals(qDirection.multiply(-1.0), EPS)).isTrue();
        assertThat(conjugatedMagnitude).isEqualTo(qMagnitude);
    }

    @Test
    void given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState()
    {
        // 1. Arrange
        Quaterniond q = new Quaterniond(new Vector3Dd(0.0, 0.0, 0.0), 0.0);

        // Action
        Quaterniond normalized = q.normalized();

        // Assert
        assertThat(normalized.epsilonEquals(q, 0.0)).isTrue();
    }

    @Test
    void given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Quaterniond a = new Quaterniond(new Vector3Dd(0.0, 0.5, 0.0), 0.86602540378);
        Quaterniond b = new Quaterniond(new Vector3Dd(0.0, 0.5000001, 0.0), 0.86602540378);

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
    void given_quaternion_when_partsAreReplaced_then_theOriginalIsKept()
    {
        // 1. Arrange
        final Quaterniond zero = new Quaterniond();

        // Action
        final Quaterniond identity = zero.withMagnitude(1.0);
        final Quaterniond pure = zero.withDirection(new Vector3Dd(1.0, 2.0, 3.0));

        // Assert
        assertThat(zero.length()).isEqualTo(0.0);
        assertThat(identity.rotate(new Vector3Dd(4.0, 5.0, 6.0))).isEqualTo(new Vector3Dd(4.0, 5.0, 6.0));
        assertThat(pure.direction()).isEqualTo(new Vector3Dd(1.0, 2.0, 3.0));
        assertThat(pure.magnitude()).isEqualTo(0.0);
    }

    @Test
    void given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount()
    {
        // 1. Arrange
        final Quaterniond original = new Quaterniond(new Vector3Dd(1.0, 2.0, 3.0), 4.0);

        // Action
        final boolean matchesItself = original.epsilonEquals(new Quaterniond(original));

        // Assert
        assertThat(matchesItself).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(original.withMagnitude(4.1))).isFalse();
        assertThat(original.epsilonEquals(original.withDirection(new Vector3Dd(1.0, 2.0, 3.1))))
            .isFalse();
    }
}
