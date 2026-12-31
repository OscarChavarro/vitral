package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.common.VSDK;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class Vector3DdTest
{
    private static final double EPS = 1.0e-9;

    @ParameterizedTest
    @MethodSource("crossCases")
    void given_vectors_when_crossProduct_then_resultIsExpected(
        Vector3Dd a, Vector3Dd b, Vector3Dd expected)
    {
        // Action
        Vector3Dd cross = a.crossProduct(b);
        final double aDot = cross.dotProduct(a);
        final double bDot = cross.dotProduct(b);

        // Assert
        assertThat(cross.epsilonEquals(expected, 1.0e-9)).isTrue();
        assertThat(aDot).isCloseTo(0.0, org.assertj.core.data.Offset.offset(1.0e-9));
        assertThat(bDot).isCloseTo(0.0, org.assertj.core.data.Offset.offset(1.0e-9));
    }

    private static Stream<Arguments> crossCases()
    {
        return Stream.of(
            Arguments.of(new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0),
                new Vector3Dd(0.0, 0.0, 1.0)),
            Arguments.of(new Vector3Dd(0.0, 0.0, 0.0), new Vector3Dd(1.0, 2.0, 3.0),
                new Vector3Dd(0.0, 0.0, 0.0)),
            Arguments.of(new Vector3Dd(1.0e-12, 0.0, 0.0), new Vector3Dd(0.0, 1.0e-12, 0.0),
                new Vector3Dd(0.0, 0.0, 1.0e-24))
        );
    }

    @ParameterizedTest
    @MethodSource("normalizeCases")
    void given_vector_when_normalized_then_handlesZerosAndSmallValues(
        Vector3Dd input, Vector3Dd expected, double tolerance)
    {
        // Action
        Vector3Dd normalized = input.normalized();

        // Assert
        assertThat(normalized.epsilonEquals(expected, tolerance)).isTrue();
    }

    private static Stream<Arguments> normalizeCases()
    {
        return Stream.of(
            Arguments.of(new Vector3Dd(3.0, 4.0, 12.0), new Vector3Dd(3.0, 4.0, 12.0).multiply(1.0 / 13.0), 1.0e-12),
            Arguments.of(new Vector3Dd(0.0, 0.0, 0.0), new Vector3Dd(0.0, 0.0, 0.0), 0.0),
            Arguments.of(new Vector3Dd(VSDK.EPSILON / 2.0, 0.0, 0.0), new Vector3Dd(VSDK.EPSILON / 2.0, 0.0, 0.0), 0.0),
            Arguments.of(new Vector3Dd(0.0, 2.0 * VSDK.EPSILON, 0.0), new Vector3Dd(0.0, 1.0, 0.0), 1.0e-12)
        );
    }

    @Test
    void given_sphericalAngles_when_roundTripping_then_coordinatesMatch()
    {
        // 1. Arrange
        Vector3Dd original = new Vector3Dd(2.0, 2.0, 1.0);

        double r = original.length();

        // Action
        double theta = original.obtainSphericalThetaAngle();
        double phi = original.obtainSphericalPhiAngle();
        Vector3Dd rebuilt = Vector3Dd.fromSpherical(r, theta, phi);

        // Assert
        assertThat(rebuilt.epsilonEquals(original, 1.0e-6)).isTrue();
    }

    @Test
    void given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Vector3Dd a = new Vector3Dd(1.0, 2.0, 3.0);
        Vector3Dd b = new Vector3Dd(1.0 + 1.0e-7, 2.0, 3.0 - 1.0e-7);

        // Action
        final boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
        final boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0))
            .isInstanceOf(IllegalArgumentException.class);
    }
    @Test
    void given_vector_when_lengthsAndDistances_then_resultsAreExact()
    {
        // 1. Arrange
        final Vector3Dd a = new Vector3Dd(1.0, -2.0, 2.0);
        final Vector3Dd b = new Vector3Dd(4.0, 2.0, 2.0);

        // Action
        final double lengthSquared = a.lengthSquared();
        final double manhattanLength = a.manhattanLength();
        final double distanceSquared = a.distanceSquared(b);
        final Vector3Dd difference = b.subtract(a);

        // Assert
        assertThat(lengthSquared).isEqualTo(9.0);
        assertThat(manhattanLength).isEqualTo(5.0);
        assertThat(a.distance(b)).isEqualTo(5.0);
        assertThat(distanceSquared).isEqualTo(25.0);
        assertThat(a.distance(b)).isEqualTo(difference.length());
    }

    @Test
    void given_smallDivisor_when_multiplyByInverse_then_vectorIsKept()
    {
        // 1. Arrange
        final Vector3Dd v = new Vector3Dd(2.0, 4.0, -6.0);
        // The factor is computed once: x * (1 / s), not x / s
        final double s = 3.0;

        // Action
        final Vector3Dd scaled = v.multiplyByInverse(2.0, 1e-6);
        final Vector3Dd firstScaledByInverse = v.multiplyByInverse(1e-7, 1e-6);
        final Vector3Dd secondScaledByInverse = v.multiplyByInverse(-1e-7, 1e-6);
        final Vector3Dd thirdScaledByInverse =
            new Vector3Dd(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);

        // Assert
        assertThat(scaled.x()).isEqualTo(1.0);
        assertThat(scaled.y()).isEqualTo(2.0);
        assertThat(scaled.z()).isEqualTo(-3.0);
        assertThat(firstScaledByInverse).isEqualTo(v);
        assertThat(secondScaledByInverse).isEqualTo(v);
        assertThat(thirdScaledByInverse.x()).isEqualTo((1.0 / s) * 1.0);
    }

    @Test
    void given_epsilon_when_normalized_then_tinyVectorIsKept()
    {
        // 1. Arrange
        final double factor = 1.0 / 13.0;
        final Vector3Dd tiny = new Vector3Dd(1e-8, 0.0, 0.0);

        // Action
        final Vector3Dd n = new Vector3Dd(3.0, 4.0, 12.0).normalized(1e-6);
        final Vector3Dd unitVector = tiny.normalized(1e-6);

        // Assert
        assertThat(n.x()).isEqualTo(factor * 3.0);
        assertThat(n.y()).isEqualTo(factor * 4.0);
        assertThat(n.z()).isEqualTo(factor * 12.0);
        assertThat(unitVector).isEqualTo(tiny);
    }

    @Test
    void given_vectors_when_dominantAxis_then_tiesGoToFirstAxis()
    {
        // Action
        final int firstDominantAxis = new Vector3Dd(-5.0, 1.0, 2.0).dominantAxis();
        final int secondDominantAxis = new Vector3Dd(1.0, -5.0, 2.0).dominantAxis();
        final int thirdDominantAxis = new Vector3Dd(1.0, 2.0, -5.0).dominantAxis();
        final int fourthDominantAxis = new Vector3Dd(3.0, -3.0, 3.0).dominantAxis();
        final int fifthDominantAxis = new Vector3Dd(1.0, 3.0, -3.0).dominantAxis();

        // Assert
        assertThat(firstDominantAxis).isEqualTo(0);
        assertThat(secondDominantAxis).isEqualTo(1);
        assertThat(thirdDominantAxis).isEqualTo(2);
        assertThat(fourthDominantAxis).isEqualTo(0);
        assertThat(fifthDominantAxis).isEqualTo(1);
    }

    @Test
    void given_vector_when_component_then_matchesNamedAccessors()
    {
        // 1. Arrange
        final Vector3Dd value = new Vector3Dd(1.5, -2.0, 3.25);

        // Action
        final double firstComponent = value.component(0);
        final double secondComponent = value.component(1);
        final double thirdComponent = value.component(2);

        // Assert
        assertThat(firstComponent).isEqualTo(value.x());
        assertThat(secondComponent).isEqualTo(value.y());
        assertThat(thirdComponent).isEqualTo(value.z());
    }

    @Test
    void given_axis_when_replacingAComponent_then_theOthersStay()
    {
        // 1. Arrange
        final Vector3Dd v = new Vector3Dd(1.0, 2.0, 3.0);

        // Action & Assert
        assertThat(v.withComponent(0, 9.0)).isEqualTo(new Vector3Dd(9.0, 2.0, 3.0));
        assertThat(v.withComponent(1, 9.0)).isEqualTo(new Vector3Dd(1.0, 9.0, 3.0));
        assertThat(v.withComponent(2, 9.0)).isEqualTo(new Vector3Dd(1.0, 2.0, 9.0));
    }

    @ParameterizedTest
    @CsvSource({"30", "90", "120", "180", "225", "270", "330"})
    void given_directionsInEveryQuadrant_when_obtainSphericalThetaAngle_then_azimuthIsRecovered(
        double degrees)
    {
        // 1. Arrange
        final double theta = Math.toRadians(degrees);
        final Vector3Dd vector = Vector3Dd.fromSpherical(2.0, theta, Math.PI / 3.0);

        // Action
        final double recoveredTheta = vector.obtainSphericalThetaAngle();
        final double recoveredPhi = vector.obtainSphericalPhiAngle();

        // Assert
        assertThat(recoveredTheta).isCloseTo(theta, Offset.offset(1.0e-9));
        assertThat(recoveredPhi).isCloseTo(Math.PI / 3.0, Offset.offset(1.0e-9));
    }

    @Test
    void given_nullVector_when_obtainSphericalPhiAngle_then_itIsZero()
    {
        // Action
        final double phi = new Vector3Dd().obtainSphericalPhiAngle();

        // Assert
        assertThat(phi).isEqualTo(0.0);
    }

    @Test
    void given_vector_when_exportToFloatArrayVector_then_itIsAHomogeneousPoint()
    {
        // Action
        final float[] array = new Vector3Dd(0.1, -2.0, 3.5).exportToFloatArrayVector();

        // Assert
        assertThat(array).containsExactly(0.1f, -2.0f, 3.5f, 1.0f);
    }

    @Test
    void given_negativeDivisor_when_multiplyByInverse_then_vectorIsDivided()
    {
        // Action
        final Vector3Dd divided = new Vector3Dd(1.0, -2.0, 4.0).multiplyByInverse(-2.0, 1.0e-6);

        // Assert
        assertThat(divided).isEqualTo(new Vector3Dd(-0.5, 1.0, -2.0));
    }

    @Test
    void given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent()
    {
        // 1. Arrange
        final Vector3Dd original = new Vector3Dd(1.0, 2.0, 3.0);

        // Action
        final Vector3Dd copy = Vector3Dd.copyOf(original);

        // Assert
        assertThat(copy).isEqualTo(original).hasSameHashCodeAs(original);
        assertThat(original)
            .isEqualTo(original)
            .isNotEqualTo(new Vector3Dd(9.0, 2.0, 3.0))
            .isNotEqualTo(new Vector3Dd(1.0, 9.0, 3.0))
            .isNotEqualTo(new Vector3Dd(1.0, 2.0, 9.0))
            .isNotEqualTo(null)
            .isNotEqualTo("vector");
        assertThat(original.epsilonEquals(copy)).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(original.epsilonEquals(new Vector3Dd(1.0, 2.0, 3.1))).isFalse();
    }

    /// Only the direction counts, however near the vector is to the z axis
    @ParameterizedTest
    @CsvSource({
        "1.0e-7, 0, 0, 0",
        "-1.0e-7, 0, 5, 180",
        "0, 1.0e-9, 0, 90",
        "0, -1.0e-9, 0, 270",
        "1.0e-8, 1.0e-8, 1, 45",
        "0, 0, 3, 0"
    })
    void given_vectorNearTheAxis_when_obtainSphericalThetaAngle_then_azimuthIsExact(
        double x, double y, double z, double degrees)
    {
        // 1. Arrange
        final Vector3Dd vector = new Vector3Dd(x, y, z);

        // Action
        final double theta = vector.obtainSphericalThetaAngle();

        // Assert
        assertThat(Math.toDegrees(theta)).isCloseTo(degrees, Offset.offset(1.0e-9));
    }

    @Test
    void given_equalVectors_when_hashed_then_theyHaveTheSameCode()
    {
        // Action / Assert
        assertThat(new Vector3Dd(1, 2, 3).hashCode()).isEqualTo(new Vector3Dd(1, 2, 3).hashCode());
        assertThat(new Vector3Dd(1, 2, 3).hashCode()).isNotEqualTo(new Vector3Dd(3, 2, 1).hashCode());
    }
}
