package vsdk.toolkit.media.solidTexture.procedural;

import java.util.Arrays;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.solidTexture.TextureUtils;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class BumpTextureFixtureTest
{
    private static final Vector3Dd NORMAL = new Vector3Dd(0, 0.6, 0.8);
    private static final Vector3Dd POINT = new Vector3Dd(1.3, -2.6, 0.7);
    /// Error of the table of sines
    private static final double SINE_ERROR = 2 * Math.PI / 1000;

    private ProceduralNoise noise;
    private TextureUtils utils;
    private BumpTextureFixture bumps;

    @BeforeEach
    void createTextures()
    {
        utils = new TextureUtils();
        utils.initializeNoise(3);
        noise = utils.getProceduralNoise();
        bumps = new BumpTextureFixture(noise, utils);
    }

    private static void expectVector(Vector3Dd actual, Vector3Dd expected, double tolerance)
    {
        assertThat(actual.subtract(expected).length()).isLessThan(tolerance);
    }

    /// Direction from the source of the wave to the point
    private Vector3Dd directionFromSource(int wave)
    {
        return POINT.subtract(utils.waveSources()[wave]).normalized();
    }

    @Test
    void given_noAmount_when_anyBump_then_normalIsKept()
    {
        // Action / Assert
        expectVector(bumps.ripples(1, 2, 3, 0, 5, 0.3, 3, NORMAL), NORMAL, 1.0e-12);
        expectVector(bumps.waves(1, 2, 3, 0, 5, 0.3, 3, NORMAL), NORMAL, 1.0e-12);
        assertThat(bumps.bumps(1, 2, 3, 0, NORMAL)).isEqualTo(NORMAL);
        assertThat(bumps.dents(1, 2, 3, 0, NORMAL)).isEqualTo(NORMAL);
        assertThat(bumps.wrinkles(1, 2, 3, 0, NORMAL)).isEqualTo(NORMAL);
    }

    /**
    Without frequency all the points have the phase of the wave: a quarter of
    period is its maximum, where the normal moves away from each source.
    */
    @Test
    void given_phaseOfTheMaximum_when_ripplesAndWaves_then_normalMovesAwayFromTheSources()
    {
        // 1. Arrange
        final double amount = 0.4;
        Vector3Dd ripple = NORMAL;
        Vector3Dd wave = NORMAL;
        for ( int i = 0; i < 3; i++ ) {
            ripple = ripple.add(directionFromSource(i).multiply(amount / 3));
            wave = wave.add(
                directionFromSource(i).multiply(amount / 3 / utils.waveFrequency()[i]));
        }

        // Action
        final Vector3Dd rippled = bumps.ripples(
            POINT.x(), POINT.y(), POINT.z(), amount, 0, 0.25, 3, NORMAL);
        final Vector3Dd waved = bumps.waves(
            POINT.x(), POINT.y(), POINT.z(), amount, 0, 0.25, 3, NORMAL);

        // Assert
        expectVector(rippled, ripple.normalized(), SINE_ERROR);
        expectVector(waved, wave.normalized(), SINE_ERROR);
    }

    /// With one source, the phase is the distance to it by the frequency
    @Test
    void given_frequency_when_ripplesAndWaves_then_phaseGrowsWithTheDistance()
    {
        // 1. Arrange
        final double frequency = 0.35;
        final double distance = POINT.subtract(utils.waveSources()[0]).length();
        final double waveFrequency = utils.waveFrequency()[0];
        final double rippleHeight = 0.2 * Math.sin(2 * Math.PI * frequency * distance);
        final double waveHeight = 0.2 / waveFrequency *
            Math.sin(2 * Math.PI * frequency * waveFrequency * distance);

        // Action
        final Vector3Dd rippled = bumps.ripples(
            POINT.x(), POINT.y(), POINT.z(), 0.2, frequency, 0, 1, NORMAL);
        final Vector3Dd waved = bumps.waves(
            POINT.x(), POINT.y(), POINT.z(), 0.2, frequency, 0, 1, NORMAL);

        // Assert
        expectVector(rippled, NORMAL.add(directionFromSource(0).multiply(rippleHeight))
            .normalized(), SINE_ERROR);
        expectVector(waved, NORMAL.add(directionFromSource(0).multiply(waveHeight))
            .normalized(), SINE_ERROR / waveFrequency);
    }

    @Test
    void given_pointOnTheSource_when_ripplesAndWaves_then_normalIsKept()
    {
        // 1. Arrange
        final Vector3Dd source = utils.waveSources()[0];

        // Action
        final Vector3Dd rippled = bumps.ripples(
            source.x(), source.y(), source.z(), 0.5, 1, 0.1, 1, NORMAL);
        final Vector3Dd waved = bumps.waves(
            source.x(), source.y(), source.z(), 0.5, 1, 0.1, 1, NORMAL);

        // Assert
        expectVector(rippled, NORMAL, 1.0e-12);
        expectVector(waved, NORMAL, 1.0e-12);
    }

    /// Dents scale the same vector noise by the cube of the scalar one
    @Test
    void given_point_when_bumpsAndDents_then_vectorNoiseIsAdded()
    {
        // 1. Arrange
        final Vector3Dd difference = noise.differentialNoise(POINT.x(), POINT.y(), POINT.z());
        final double depth = Math.pow(noise.noise(POINT.x(), POINT.y(), POINT.z()), 3);

        // Action
        final Vector3Dd bumped = bumps.bumps(POINT.x(), POINT.y(), POINT.z(), 0.9, NORMAL);
        final Vector3Dd dented = bumps.dents(POINT.x(), POINT.y(), POINT.z(), 0.9, NORMAL);

        // Assert
        expectVector(bumped, NORMAL.add(difference.multiply(0.9)).normalized(), 1.0e-12);
        expectVector(dented, NORMAL.add(difference.multiply(0.9 * depth)).normalized(), 1.0e-12);
        assertThat(depth).isBetween(1.0e-6, 1.0);
    }

    /**
    The added vector is a sum of absolute values, of at most 2 in each
    component as the amplitude of the octaves is halved.
    */
    @ParameterizedTest
    @ValueSource(doubles = {0.1, 0.5, 2.0})
    void given_amount_when_wrinkles_then_addedVectorIsPositiveAndProportional(double amount)
    {
        // 1. Arrange
        final Vector3Dd vertical = new Vector3Dd(0, 0, 1);

        // Action
        final Vector3Dd unitary = bumps.wrinkles(1.3, -2.6, 0.7, 1.0, vertical);
        final Vector3Dd wrinkled = bumps.wrinkles(1.3, -2.6, 0.7, amount, vertical);

        // Assert
        assertThat(wrinkled.length()).isCloseTo(1.0, within(1.0e-12));
        assertThat(wrinkled.x()).isPositive();
        assertThat(wrinkled.y()).isPositive();
        // Both normals are in the plane of the vertical and the added vector
        assertThat(wrinkled.x() * unitary.y()).isCloseTo(
            wrinkled.y() * unitary.x(), within(1.0e-12));
        // (a w) / (1 + a h), where w and h are the added vector for the amount 1
        final double slope = unitary.x() / unitary.z();
        final double scaledSlope = wrinkled.x() / wrinkled.z();
        assertThat(Math.signum(scaledSlope - slope)).isEqualTo(Math.signum(amount - 1.0));
    }

    @Test
    void given_normalInAnArray_when_anyBump_then_itIsReplacedByTheResult()
    {
        // 1. Arrange
        final Vector3Dd[][] normals = {{NORMAL}, {NORMAL}, {NORMAL}, {NORMAL}, {NORMAL}};

        // Action
        bumps.ripples(1.1, 2.2, 3.3, 0.5, 2, 0.1, 3, normals[0]);
        bumps.waves(1.1, 2.2, 3.3, 0.5, 2, 0.1, 3, normals[1]);
        bumps.bumps(1.1, 2.2, 3.3, 0.5, normals[2]);
        bumps.dents(1.1, 2.2, 3.3, 0.5, normals[3]);
        bumps.wrinkles(1.1, 2.2, 3.3, 0.5, normals[4]);

        // Assert
        assertThat(normals[0][0]).isEqualTo(bumps.ripples(1.1, 2.2, 3.3, 0.5, 2, 0.1, 3, NORMAL));
        assertThat(normals[1][0]).isEqualTo(bumps.waves(1.1, 2.2, 3.3, 0.5, 2, 0.1, 3, NORMAL));
        assertThat(normals[2][0]).isEqualTo(bumps.bumps(1.1, 2.2, 3.3, 0.5, NORMAL));
        assertThat(normals[3][0]).isEqualTo(bumps.dents(1.1, 2.2, 3.3, 0.5, NORMAL));
        assertThat(normals[4][0]).isEqualTo(bumps.wrinkles(1.1, 2.2, 3.3, 0.5, NORMAL));
        assertThat(Arrays.stream(normals).map(normal -> normal[0])).doesNotHaveDuplicates();
    }
}
