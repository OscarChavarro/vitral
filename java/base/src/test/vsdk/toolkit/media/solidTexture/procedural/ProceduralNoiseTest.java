package vsdk.toolkit.media.solidTexture.procedural;

import java.util.Random;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.SolidTextureStatistics;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Gradient noise over a lattice of unit cells. Its values are pseudo random, so
the tests use its properties: range, repeatability, continuity, periodicity and
the relations between the functions.
*/
class ProceduralNoiseTest
{
    private static final int SAMPLES = 500;

    private ProceduralNoise noise;

    @BeforeEach
    void createNoise()
    {
        noise = new ProceduralNoise();
    }

    private static Vector3Dd randomPoint(Random random)
    {
        return new Vector3Dd(40 * random.nextDouble() - 20, 40 * random.nextDouble() - 20,
            40 * random.nextDouble() - 20);
    }

    @Test
    void given_points_when_noise_then_itVariesInsideTheUnitInterval()
    {
        // 1. Arrange
        final Random random = new Random(1L);
        double minimum = 1;
        double maximum = 0;
        double sum = 0;

        // Action
        for ( int i = 0; i < SAMPLES; i++ ) {
            final Vector3Dd p = randomPoint(random);
            final double value = noise.noise(p.x(), p.y(), p.z());
            minimum = Math.min(minimum, value);
            maximum = Math.max(maximum, value);
            sum += value;
        }

        // Assert
        assertThat(minimum).isBetween(0.0, 0.3);
        assertThat(maximum).isBetween(0.7, 1.0);
        assertThat(sum / SAMPLES).isCloseTo(0.5, within(0.1));
    }

    @Test
    void given_twoInstances_when_evaluated_then_theyAreTheSameFunction()
    {
        // 1. Arrange
        final ProceduralNoise other = new ProceduralNoise();
        other.initialize();
        final Vector3Dd[] differential = new Vector3Dd[1];

        // Action
        other.differentialNoise(differential, 1.2, -3.4, 5.6);

        // Assert
        assertThat(other.noise(1.2, -3.4, 5.6)).isEqualTo(noise.noise(1.2, -3.4, 5.6));
        assertThat(differential[0]).isEqualTo(noise.differentialNoise(1.2, -3.4, 5.6));
    }

    /// Also through the faces of the cells, where the lattice points change
    @Test
    void given_closePoints_when_evaluated_then_valuesAreClose()
    {
        // 1. Arrange
        final Random random = new Random(2L);
        final double step = 1.0e-6;

        for ( int i = 0; i < SAMPLES; i++ ) {
            final Vector3Dd p = randomPoint(random);
            final double x = i % 2 == 0 ? Math.rint(p.x()) : p.x();

            // Action
            final double before = noise.noise(x - step, p.y(), p.z());
            final double after = noise.noise(x + step, p.y(), p.z());
            final Vector3Dd difference = noise.differentialNoise(x - step, p.y(), p.z())
                .subtract(noise.differentialNoise(x + step, p.y(), p.z()));

            // Assert
            assertThat(after).isCloseTo(before, within(20 * step));
            assertThat(difference.length()).isLessThan(40 * step);
        }
    }

    /// The hash of the lattice uses the 12 low bits of the cell
    @Test
    void given_pointsAtThePeriodOfTheLattice_when_noise_then_itIsTheSame()
    {
        // 1. Arrange
        final double period = 4096;

        // Action
        final double value = noise.noise(0.25, 0.5, 0.75);
        final double farValue = noise.noise(0.25 + period, 0.5 - period, 0.75 + 2 * period);

        // Assert
        assertThat(farValue).isCloseTo(value, within(1.0e-9));
    }

    /// The first component uses the same gradients as the scalar noise
    @Test
    void given_points_when_differentialNoise_then_firstComponentIsTheCenteredNoise()
    {
        // 1. Arrange
        final Random random = new Random(3L);

        for ( int i = 0; i < SAMPLES; i++ ) {
            final Vector3Dd p = randomPoint(random);

            // Action
            final Vector3Dd differential = noise.differentialNoise(p.x(), p.y(), p.z());
            final double value = noise.noise(p.x(), p.y(), p.z());

            // Assert
            assertThat(Math.max(0, Math.min(1, differential.x() + 0.5)))
                .isCloseTo(value, within(1.0e-12));
        }
    }

    /// Each octave has twice the frequency and half the amplitude of the previous one
    @Test
    void given_octaves_when_turbulence_then_noisesAreAdded()
    {
        // 1. Arrange
        final double x = 0.3;
        final double y = -1.7;
        final double z = 2.9;
        final double expected = noise.noise(x, y, z) + noise.noise(2 * x, 2 * y, 2 * z) / 2 +
            noise.noise(4 * x, 4 * y, 4 * z) / 4;
        final Vector3Dd expectedVector = noise.differentialNoise(x, y, z)
            .add(noise.differentialNoise(2 * x, 2 * y, 2 * z).multiply(0.5))
            .add(noise.differentialNoise(4 * x, 4 * y, 4 * z).multiply(0.25));
        final Vector3Dd[] result = new Vector3Dd[1];

        // Action
        final double turbulence = noise.turbulence(x, y, z, 3);
        final Vector3Dd differential = noise.differentialTurbulence(x, y, z, 3);
        noise.differentialTurbulence(result, x, y, z, 3);

        // Assert
        assertThat(turbulence).isCloseTo(expected, within(1.0e-12));
        assertThat(differential.subtract(expectedVector).length()).isLessThan(1.0e-12);
        assertThat(result[0]).isEqualTo(differential);
        assertThat(noise.turbulence(x, y, z, 0)).isZero();
        assertThat(noise.differentialTurbulence(x, y, z, 0)).isEqualTo(new Vector3Dd());
    }

    @Test
    void given_statistics_when_evaluated_then_callsAreCounted()
    {
        // 1. Arrange
        final SolidTextureStatistics statistics = new SolidTextureStatistics();
        final ProceduralNoise counted = new ProceduralNoise(statistics);

        // Action
        counted.noise(1, 2, 3);
        counted.turbulence(1, 2, 3, 4);
        counted.differentialNoise(1, 2, 3);
        counted.differentialTurbulence(1, 2, 3, 2);

        // Assert
        assertThat(statistics.getCallsToNoise()).isEqualTo(5L);
        assertThat(statistics.getCallsToDNoise()).isEqualTo(3L);
    }

    @Test
    void given_initializedNoise_when_hashTable_then_itIsAPermutation()
    {
        // 1. Arrange
        final short[] before = noise.hashTable();

        // Action
        noise.initialize();

        // Assert
        final boolean[] isUsed = new boolean[4096];
        for ( short value : noise.hashTable() ) {
            assertThat(isUsed[value]).isFalse();
            isUsed[value] = true;
        }
        assertThat(before).isNull();
        assertThat(noise.hashTable()).hasSize(4096);
        assertThat(noise.checksumTable()).isNotNull();
    }

    @ParameterizedTest
    @CsvSource({"0.0, 0.0", "0.25, 0.15625", "0.5, 0.5", "0.75, 0.84375", "1.0, 1.0"})
    void given_parameter_when_sCurve_then_itIsTheCubicStep(double value, double expected)
    {
        // Action / Assert
        assertThat(noise.sCurve(value)).isEqualTo(expected);
    }

    /// A sine of period 1, from a table of 1000 steps
    @ParameterizedTest
    @ValueSource(doubles = {0.0, 0.125, 0.25, 0.9, 1.6, 7.75, -0.1, -0.25, -0.8, -3.3})
    void given_value_when_cycloidal_then_itIsThePeriodicSine(double value)
    {
        // Action / Assert
        assertThat(noise.cycloidal(value))
            .isCloseTo(Math.sin(2 * Math.PI * value), within(2 * Math.PI / 1000));
    }

    @ParameterizedTest
    @CsvSource({
        "0.0, 0.0", "0.25, 0.5", "0.5, 1.0", "0.75, 0.5", "3.125, 0.25",
        "-0.25, 0.5", "-0.5, 1.0", "-1.0, 0.0", "-2.875, 0.25"
    })
    void given_value_when_triangleWave_then_itIsPeriodicAndEven(double value, double expected)
    {
        // Action / Assert
        assertThat(noise.triangleWave(value)).isCloseTo(expected, within(1.0e-12));
    }
}
