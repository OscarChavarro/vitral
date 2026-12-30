package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class CoordinateSystemTest
{
    private static final double EPSILON = 1.0e-6;
    private static final Offset<Double> TOLERANCE = Offset.offset(1.0e-12);
    /// Samples per axis of the midpoint quadratures over the unit square
    private static final int GRID = 200;

    private static CoordinateSystem frame(Vector3Dd z)
    {
        final CoordinateSystem system = new CoordinateSystem();
        system.setFromZAxis(z, EPSILON);
        return system;
    }

    private static Stream<Vector3Dd> zAxes()
    {
        return Stream.of(
            new Vector3Dd(0.0, 0.0, 1.0),
            new Vector3Dd(0.0, 0.0, -1.0),
            new Vector3Dd(1.0, 0.0, 0.0),
            new Vector3Dd(0.0, -1.0, 0.0),
            new Vector3Dd(2.0 / 7.0, 3.0 / 7.0, -6.0 / 7.0));
    }

    @ParameterizedTest
    @MethodSource("zAxes")
    void given_unitDirection_when_setFromZAxis_then_frameIsOrthonormalAndRightHanded(Vector3Dd z)
    {
        // Action
        final CoordinateSystem system = frame(z);
        final Vector3Dd x = system.getXAxis();
        final Vector3Dd y = system.getYAxis();

        // Assert
        assertThat(system.getZAxis()).isEqualTo(z);
        assertThat(x.length()).isCloseTo(1.0, TOLERANCE);
        assertThat(y.length()).isCloseTo(1.0, TOLERANCE);
        assertThat(x.dotProduct(z)).isCloseTo(0.0, TOLERANCE);
        assertThat(y.dotProduct(z)).isCloseTo(0.0, TOLERANCE);
        assertThat(x.crossProduct(y).epsilonEquals(z, 1.0e-12)).isTrue();
    }

    @Test
    void given_explicitAxes_when_set_then_theyAreUsedAsTheFrame()
    {
        // 1. Arrange
        final CoordinateSystem system = new CoordinateSystem();
        system.setXAxis(new Vector3Dd(0.0, 1.0, 0.0));
        system.setYAxis(new Vector3Dd(0.0, 0.0, 1.0));
        system.setZAxis(new Vector3Dd(1.0, 0.0, 0.0));
        final double[] phi = new double[1];
        final double[] theta = new double[1];

        // Action
        system.rectangularToSphericalCoord(new Vector3Dd(0.0, 0.0, 1.0), phi, theta, EPSILON);

        // Assert
        assertThat(theta[0]).isCloseTo(Math.PI / 2.0, TOLERANCE);
        assertThat(phi[0]).isCloseTo(Math.PI / 2.0, TOLERANCE);
    }

    @ParameterizedTest
    @MethodSource("zAxes")
    void given_sphericalCoordinates_when_convertedFromTheirDirection_then_theyAreRecovered(Vector3Dd z)
    {
        // 1. Arrange
        final CoordinateSystem system = frame(z);
        final double[] phi = new double[1];
        final double[] theta = new double[1];

        for ( int i = 1; i < 6; i++ ) {
            for ( int j = 0; j < 8; j++ ) {
                final double expectedTheta = i * Math.PI / 6.0;
                final double expectedPhi = (j + 0.5) * Math.PI / 4.0;
                final Vector3Dd direction = system.getXAxis()
                    .multiply(Math.sin(expectedTheta) * Math.cos(expectedPhi))
                    .add(system.getYAxis()
                        .multiply(Math.sin(expectedTheta) * Math.sin(expectedPhi)))
                    .add(system.getZAxis().multiply(Math.cos(expectedTheta)));

                // Action
                system.rectangularToSphericalCoord(direction, phi, theta, EPSILON);

                // Assert
                assertThat(theta[0]).isCloseTo(expectedTheta, Offset.offset(1.0e-9));
                assertThat(phi[0]).isCloseTo(expectedPhi, Offset.offset(1.0e-9));
            }
        }
    }

    /**
    The projections on the axes can leave [-1, 1] by rounding: they are
    clamped, so the angles are never NaN.
    */
    @ParameterizedTest
    @ValueSource(doubles = {1.0 + 1.0e-9, -1.0 - 1.0e-9})
    void given_directionSlightlyLongerThanUnit_when_converted_then_anglesAreClamped(double length)
    {
        // 1. Arrange
        final CoordinateSystem system = frame(new Vector3Dd(0.0, 0.0, 1.0));
        final double[] phi = new double[1];
        final double[] theta = new double[1];

        // Action
        system.rectangularToSphericalCoord(
            new Vector3Dd(0.0, 0.0, length), phi, theta, EPSILON);

        // Assert
        assertThat(theta[0]).isCloseTo(length > 0.0 ? 0.0 : Math.PI, TOLERANCE);
        assertThat(phi[0]).isNotNaN();
    }

    @Test
    void given_frameWithLongXAxis_when_converted_then_phiIsClamped()
    {
        // 1. Arrange
        final CoordinateSystem system = frame(new Vector3Dd(0.0, 0.0, 1.0));
        system.setXAxis(new Vector3Dd(1.0 + 1.0e-9, 0.0, 0.0));
        final double[] phiAhead = new double[1];
        final double[] phiBehind = new double[1];
        final double[] theta = new double[1];

        // Action
        system.rectangularToSphericalCoord(
            new Vector3Dd(1.0, 0.0, 0.0), phiAhead, theta, EPSILON);
        system.rectangularToSphericalCoord(
            new Vector3Dd(-1.0, 0.0, 0.0), phiBehind, theta, EPSILON);

        // Assert
        assertThat(phiAhead[0]).isCloseTo(0.0, TOLERANCE);
        assertThat(phiBehind[0]).isCloseTo(Math.PI, TOLERANCE);
    }

    @Test
    void given_missingOutputHolders_when_converted_then_argumentsAreRejected()
    {
        // 1. Arrange
        final CoordinateSystem system = frame(new Vector3Dd(0.0, 0.0, 1.0));
        final Vector3Dd direction = new Vector3Dd(1.0, 0.0, 0.0);
        final double[] holder = new double[1];
        final double[] empty = new double[0];

        // Action / Assert
        assertThatThrownBy(() -> system.rectangularToSphericalCoord(direction, null, holder, EPSILON))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> system.rectangularToSphericalCoord(direction, empty, holder, EPSILON))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> system.rectangularToSphericalCoord(direction, holder, null, EPSILON))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> system.rectangularToSphericalCoord(direction, holder, empty, EPSILON))
            .isInstanceOf(IllegalArgumentException.class);
    }

    /**
    For an estimator with density p, the mean of f / p over uniform (xi1, xi2)
    is the integral of f. With f = cos(theta)^m over the hemisphere it is
    2 * PI / (m + 1).
    */
    @Test
    void given_cosineSampling_when_integratingPowersOfTheCosine_then_analyticValuesAreObtained()
    {
        // 1. Arrange
        final Vector3Dd z = new Vector3Dd(2.0 / 7.0, 3.0 / 7.0, -6.0 / 7.0);
        final CoordinateSystem system = frame(z);
        final double[] density = new double[1];
        double cosineIntegral = 0.0;
        double squaredCosineIntegral = 0.0;
        Vector3Dd mean = new Vector3Dd();

        // Action
        for ( int i = 0; i < GRID; i++ ) {
            for ( int j = 0; j < GRID; j++ ) {
                final Vector3Dd direction = system.sampleHemisphereCosTheta(
                    (i + 0.5) / GRID, (j + 0.5) / GRID, density);
                final double cosine = direction.dotProduct(z);
                cosineIntegral += cosine / density[0];
                squaredCosineIntegral += cosine * cosine / density[0];
                mean = mean.add(direction);
            }
        }
        final double samples = (double)GRID * GRID;

        // Assert
        assertThat(cosineIntegral / samples).isCloseTo(Math.PI, Offset.offset(1.0e-9));
        assertThat(squaredCosineIntegral / samples)
            .isCloseTo(2.0 * Math.PI / 3.0, Offset.offset(1.0e-3));
        // E[cos(theta)] = 2 / 3 and the azimuth is uniform
        assertThat(mean.multiply(1.0 / samples).epsilonEquals(z.multiply(2.0 / 3.0), 1.0e-3))
            .isTrue();
    }

    @ParameterizedTest
    @ValueSource(doubles = {1.0, 5.0, 20.0})
    void given_cosinePowerSampling_when_integratingThatPower_then_analyticValueIsObtained(double n)
    {
        // 1. Arrange
        final Vector3Dd z = new Vector3Dd(0.0, 1.0, 0.0);
        final CoordinateSystem system = frame(z);
        final double[] density = new double[1];
        double powerIntegral = 0.0;
        double meanCosine = 0.0;

        // Action
        for ( int i = 0; i < GRID; i++ ) {
            for ( int j = 0; j < GRID; j++ ) {
                final Vector3Dd direction = system.sampleHemisphereCosNTheta(
                    n, (i + 0.5) / GRID, (j + 0.5) / GRID, density);
                final double cosine = direction.dotProduct(z);
                powerIntegral += Math.pow(cosine, n) / density[0];
                meanCosine += cosine;
            }
        }
        final double samples = (double)GRID * GRID;

        // Assert
        assertThat(powerIntegral / samples)
            .isCloseTo(2.0 * Math.PI / (n + 1.0), Offset.offset(1.0e-9));
        assertThat(meanCosine / samples).isCloseTo((n + 1.0) / (n + 2.0), Offset.offset(1.0e-3));
    }

    @Test
    void given_noDensityHolder_when_sampled_then_theDirectionIsTheSame()
    {
        // 1. Arrange
        final CoordinateSystem system = frame(new Vector3Dd(0.0, 0.0, 1.0));
        final double[] density = new double[1];

        // Action
        final Vector3Dd cosine = system.sampleHemisphereCosTheta(0.3, 0.6, density);
        final Vector3Dd cosineWithoutHolder = system.sampleHemisphereCosTheta(0.3, 0.6, null);
        final Vector3Dd power = system.sampleHemisphereCosNTheta(3.0, 0.3, 0.6, density);
        final Vector3Dd powerWithoutHolder =
            system.sampleHemisphereCosNTheta(3.0, 0.3, 0.6, new double[0]);

        // Assert
        assertThat(cosineWithoutHolder).isEqualTo(cosine);
        assertThat(powerWithoutHolder).isEqualTo(power);
    }
}
