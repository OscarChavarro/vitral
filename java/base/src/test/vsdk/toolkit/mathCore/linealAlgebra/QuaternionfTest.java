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

    @Test
    void given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix()
    {
        // 1. Arrange
        final Vector3Df vector = new Vector3Df(0.3f, -2.0f, 1.5f);
        final Vector3Df[] axes = {
            new Vector3Df(0.0f, 0.0f, 1.0f),
            new Vector3Df(1.0f, -2.0f, 0.5f),
            new Vector3Df(0.01f, 0.02f, 0.0f)
        };
        final float[] angles = { 0.0f, 0.7f, -2.5f, 6.0f };
        for ( final Vector3Df axis : axes ) {
            for ( final float angle : angles ) {
                // Action
                final Quaternionf turn = Quaternionf.axisRotation(angle, axis);
                final Vector3Df expected = new Matrix4x4f().axisRotation(angle, axis).multiply(vector);

                // Assert
                assertThat(turn.length()).isCloseTo(1.0f, org.assertj.core.data.Offset.offset(1.0e-5f));
                assertThat(turn.rotate(vector).epsilonEquals(expected, 1.0e-5f)).isTrue();
            }
        }
    }

    @Test
    void given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns()
    {
        // Action
        final Quaternionf turn = Quaternionf.axisRotation(0.7f, new Vector3Df());

        // Assert
        assertThat(turn.direction()).isEqualTo(new Vector3Df());
        assertThat(turn.magnitude()).isEqualTo(1.0f);
    }

    @Test
    void given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix()
    {
        // 1. Arrange
        final float[] angles = { -3.0f, -1.2f, 0.0f, 0.4f, 2.0f };
        final Vector3Df vector = new Vector3Df(0.3f, -2.0f, 1.5f);
        for ( final float yaw : angles ) {
            for ( final float pitch : angles ) {
                for ( final float roll : angles ) {
                    // Action
                    final Quaternionf turn = Quaternionf.eulerAnglesRotation(yaw, pitch, roll);
                    final Vector3Df expected =
                        new Matrix4x4f().eulerAnglesRotation(yaw, pitch, roll).multiply(vector);

                    // Assert
                    assertThat(turn.length()).isCloseTo(1.0f, org.assertj.core.data.Offset.offset(1.0e-5f));
                    assertThat(turn.rotate(vector).epsilonEquals(expected, 1.0e-5f)).isTrue();
                }
            }
        }
    }

    @Test
    void given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles()
    {
        // 1. Arrange
        final Quaternionf yaw = Quaternionf.axisRotation(0.4f, new Vector3Df(0.0f, 0.0f, 1.0f));
        final Quaternionf pitch = Quaternionf.axisRotation(-1.2f, new Vector3Df(0.0f, -1.0f, 0.0f));
        final Quaternionf roll = Quaternionf.axisRotation(2.0f, new Vector3Df(1.0f, 0.0f, 0.0f));

        // Action
        final Quaternionf product = yaw.multiply(pitch.multiply(roll));

        // Assert
        assertThat(product.epsilonEquals(Quaternionf.eulerAnglesRotation(0.4f, -1.2f, 2.0f), 1.0e-5f))
            .isTrue();
    }

    @Test
    void given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst()
    {
        // 1. Arrange
        final Quaternionf first = Quaternionf.axisRotation(0.7f, new Vector3Df(1.0f, 2.0f, 3.0f));
        final Quaternionf second = Quaternionf.axisRotation(-1.1f, new Vector3Df(-2.0f, 0.5f, 1.0f));
        final Quaternionf identity = new Quaternionf(new Vector3Df(), 1.0f);
        final Vector3Df vector = new Vector3Df(0.3f, -2.0f, 1.5f);

        // Action
        final Vector3Df turned = second.multiply(first).rotate(vector);

        // Assert
        assertThat(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-5f)).isTrue();
        assertThat(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1f)).isFalse();
        assertThat(first.multiply(first.conjugated()).epsilonEquals(identity, 1.0e-5f)).isTrue();
    }
}
