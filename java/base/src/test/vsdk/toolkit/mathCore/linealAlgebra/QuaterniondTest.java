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

    @Test
    void given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix()
    {
        // 1. Arrange
        final Vector3Dd vector = new Vector3Dd(0.3, -2.0, 1.5);
        final Vector3Dd[] axes = {
            new Vector3Dd(0.0, 0.0, 1.0),
            new Vector3Dd(1.0, -2.0, 0.5),
            new Vector3Dd(0.01, 0.02, 0.0)
        };
        final double[] angles = { 0.0, 0.7, -2.5, 6.0 };
        for ( final Vector3Dd axis : axes ) {
            for ( final double angle : angles ) {
                // Action
                final Quaterniond turn = Quaterniond.axisRotation(angle, axis);
                final Vector3Dd expected = new Matrix4x4d().axisRotation(angle, axis).multiply(vector);

                // Assert
                assertThat(turn.length()).isCloseTo(1.0, org.assertj.core.data.Offset.offset(1.0e-14));
                assertThat(turn.rotate(vector).epsilonEquals(expected, 1.0e-14)).isTrue();
            }
        }
    }

    @Test
    void given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns()
    {
        // Action
        final Quaterniond turn = Quaterniond.axisRotation(0.7, new Vector3Dd());

        // Assert
        assertThat(turn.direction()).isEqualTo(new Vector3Dd());
        assertThat(turn.magnitude()).isEqualTo(1.0);
    }

    @Test
    void given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix()
    {
        // 1. Arrange
        final double[] angles = { -3.0, -1.2, 0.0, 0.4, 2.0 };
        final Vector3Dd vector = new Vector3Dd(0.3, -2.0, 1.5);
        for ( final double yaw : angles ) {
            for ( final double pitch : angles ) {
                for ( final double roll : angles ) {
                    // Action
                    final Quaterniond turn = Quaterniond.eulerAnglesRotation(yaw, pitch, roll);
                    final Vector3Dd expected =
                        new Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll).multiply(vector);

                    // Assert
                    assertThat(turn.length()).isCloseTo(1.0, org.assertj.core.data.Offset.offset(1.0e-14));
                    assertThat(turn.rotate(vector).epsilonEquals(expected, 1.0e-14)).isTrue();
                }
            }
        }
    }

    @Test
    void given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles()
    {
        // 1. Arrange
        final Quaterniond yaw = Quaterniond.axisRotation(0.4, new Vector3Dd(0.0, 0.0, 1.0));
        final Quaterniond pitch = Quaterniond.axisRotation(-1.2, new Vector3Dd(0.0, -1.0, 0.0));
        final Quaterniond roll = Quaterniond.axisRotation(2.0, new Vector3Dd(1.0, 0.0, 0.0));

        // Action
        final Quaterniond product = yaw.multiply(pitch.multiply(roll));

        // Assert
        assertThat(product.epsilonEquals(Quaterniond.eulerAnglesRotation(0.4, -1.2, 2.0), 1.0e-14))
            .isTrue();
    }

    @Test
    void given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst()
    {
        // 1. Arrange
        final Quaterniond first = Quaterniond.axisRotation(0.7, new Vector3Dd(1.0, 2.0, 3.0));
        final Quaterniond second = Quaterniond.axisRotation(-1.1, new Vector3Dd(-2.0, 0.5, 1.0));
        final Quaterniond identity = new Quaterniond(new Vector3Dd(), 1.0);
        final Vector3Dd vector = new Vector3Dd(0.3, -2.0, 1.5);

        // Action
        final Vector3Dd turned = second.multiply(first).rotate(vector);

        // Assert
        assertThat(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-14)).isTrue();
        assertThat(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1)).isFalse();
        assertThat(first.multiply(first.conjugated()).epsilonEquals(identity, 1.0e-14)).isTrue();
    }

    @Test
    void given_quaternion_when_written_then_bothPartsAreShown()
    {
        // Action / Assert
        assertThat(new Quaterniond(new Vector3Dd(1.0, 2.5, -3.0), 4.0).toString())
            .isEqualTo("<1.00, 2.50, -3.00> / 4.00");
    }
}
