package vsdk.toolkit.media.solidTexture.procedural;

import java.util.Random;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.palette.RGBAColorPalette;
import vsdk.toolkit.media.solidTexture.TextureUtils;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
With the palette `valueMap` the red component of the color is the value of the
texture function, from 0 to 1.
*/
class ColorTextureFixtureTest
{
    private static final double EPSILON = 1.0e-9;
    private static final int OCTAVES = 4;
    private static final int SAMPLES = 200;

    private ProceduralNoise noise;
    private ColorTextureFixture textures;
    private RGBAColorPalette valueMap;
    private ColorRgba color;

    @BeforeEach
    void createTextures()
    {
        final TextureUtils utils = new TextureUtils();
        noise = utils.getProceduralNoise();
        textures = new ColorTextureFixture(noise, utils);
        valueMap = new RGBAColorPalette();
        valueMap.addColor(0, 0, 0, 0);
        valueMap.addColor(1, 0, 0, 1);
        color = new ColorRgba(0, 0, 0, 0);
    }

    private void expectColor(double r, double g, double b, double a, double tolerance)
    {
        assertThat(new double[] {color.getR(), color.getG(), color.getB(), color.getA()})
            .containsExactly(new double[] {r, g, b, a}, within(tolerance));
    }

    private double takeValue()
    {
        final double value = color.getR();
        assertThat(color.getA()).isCloseTo(value, within(EPSILON));
        color.set(new ColorRgba(0, 0, 0, 0));
        return value;
    }

    @ParameterizedTest
    @CsvSource({
        "0.5, 0.5, 0.5, false",
        "0.05, 0.5, 0.5, true",
        "0.5, 3.05, 0.5, true",
        "0.5, 0.5, 7.05, true",
        "0.15, 0.95, 0.5, false",
        "-2.05, 0.5, 0.5, true"
    })
    void given_point_when_brick_then_mortarSurroundsEachCell(
        double x, double y, double z, boolean isMortar)
    {
        // 1. Arrange
        final ColorRgba mortarColor = new ColorRgba(0.5, 0.5, 0.5, 0);
        final ColorRgba brickColor = new ColorRgba(0.8, 0.2, 0.1, 0);
        color.set(new ColorRgba(9, 9, 9, 9));

        // Action
        textures.brick(x, y, z, color, mortarColor, brickColor, 0.1);

        // Assert
        assertThat(color).usingRecursiveComparison().isEqualTo(isMortar ? mortarColor : brickColor);
    }

    /// The parity of the cell decides; the tolerance keeps a face in one cell
    @ParameterizedTest
    @CsvSource({
        "0.5, 0.5, 0.5, true",
        "1.5, 0.5, 0.5, false",
        "1.5, 1.5, 0.5, true",
        "1.5, 1.5, 1.5, false",
        "-0.5, 0.5, 0.5, false",
        "-0.5, -0.5, 0.5, true",
        "-1.5, 0.5, 0.5, true",
        "0.99999999999, 0.5, 0.5, false",
        "1.0, 0.5, 0.5, false"
    })
    void given_point_when_checker_then_neighborCellsAlternate(
        double x, double y, double z, boolean isEven)
    {
        // 1. Arrange
        final ColorRgba oddColor = new ColorRgba(1, 0, 0, 0.25);
        final ColorRgba evenColor = new ColorRgba(0, 0, 1, 0.5);

        // Action
        textures.checker(x, y, z, color, oddColor, evenColor, 1.0e-6);

        // Assert
        assertThat(color).usingRecursiveComparison().isEqualTo(isEven ? evenColor : oddColor);
    }

    @ParameterizedTest
    @CsvSource({
        "1, 0, 0, 0.25",
        "0, 1, 0, 0.5",
        "0, 0, 1, 0.125",
        "1, 1, 0, 0.75",
        "0, 0, 0, 0.0"
    })
    void given_direction_when_gradient_then_valueGrowsAlongIt(
        double gradientX, double gradientY, double gradientZ, double expected)
    {
        // Action
        textures.gradient(-3.25, 2.5, 1.125, 0, valueMap,
            new Vector3Dd(gradientX, gradientY, gradientZ), OCTAVES, color);

        // Assert
        assertThat(takeValue()).isCloseTo(expected, within(EPSILON));
    }

    @Test
    void given_sumGreaterThanOne_when_gradient_then_itStartsAgain()
    {
        // Action
        textures.gradient(0.75, 0.5, 0, 0, valueMap, new Vector3Dd(1, 1, 0), OCTAVES, color);

        // Assert
        assertThat(takeValue()).isCloseTo(0.25, within(EPSILON));
    }

    @Test
    void given_noPalette_when_gradient_then_colorIsNotChanged()
    {
        // Action
        textures.gradient(0.75, 0.5, 0, 0.5, null, new Vector3Dd(1, 0, 0), OCTAVES, color);

        // Assert
        expectColor(0, 0, 0, 0, 0.0);
    }

    @Test
    void given_point_when_onionAndLeopard_then_valuesAreTheirFunctions()
    {
        // Action
        // Distance 7 / 2 to the origin
        textures.onion(1.0, -1.5, 3.0, 0, OCTAVES, valueMap, color);
        final double onion = takeValue();
        textures.leopard(Math.PI / 2, Math.PI / 2, 0, 0, OCTAVES, valueMap, color);
        final double leopard = takeValue();
        textures.leopard(0, Math.PI, 0, 0, OCTAVES, null, color);

        // Assert
        assertThat(onion).isCloseTo(0.5, within(EPSILON));
        assertThat(leopard).isCloseTo(4.0 / 9.0, within(EPSILON));
        expectColor(0, 0, 0, 0, EPSILON);
    }

    /// Without palette, these textures are gray levels that are added to the color
    @Test
    void given_noPalette_when_grayTextures_then_valueIsAddedToEachComponent()
    {
        // 1. Arrange
        final double spot = noise.noise(0.3, 0.4, 0.5);
        textures.granite(0.3, 0.4, 0.5, valueMap, color);
        final double granite = takeValue();
        final double leopard = Math.pow(Math.sin(0.3) + Math.sin(0.4) + Math.sin(0.5), 2) / 9;
        final double onion = Math.sqrt(0.5);
        final double sum = 0.1 + spot + granite + leopard + onion;
        color.set(new ColorRgba(0.1, 0.1, 0.1, 0.1));

        // Action
        textures.spotted(0.3, 0.4, 0.5, null, color);
        textures.granite(0.3, 0.4, 0.5, null, color);
        textures.leopard(0.3, 0.4, 0.5, 0, OCTAVES, null, color);
        textures.onion(0.3, 0.4, 0.5, 0, OCTAVES, null, color);

        // Assert
        expectColor(sum, sum, sum, 0.1, EPSILON);
        // Six octaves of at most 1/2, each one with half the amplitude
        assertThat(granite).isBetween(0.0, 1.0);
    }

    @Test
    void given_palette_when_spottedAndBozo_then_valueIsTheNoise()
    {
        // Action
        textures.spotted(0.3, 0.4, 0.5, valueMap, color);
        final double spotted = takeValue();
        textures.bozo(0.3, 0.4, 0.5, 0, OCTAVES, valueMap, color);
        final double bozo = takeValue();

        // Assert
        assertThat(spotted).isCloseTo(noise.noise(0.3, 0.4, 0.5), within(EPSILON));
        assertThat(bozo).isEqualTo(spotted);
    }

    /// The turbulence evaluates the texture at a point moved by the vector turbulence
    @Test
    void given_turbulence_when_textured_then_itIsTheTextureOfTheMovedPoint()
    {
        // 1. Arrange
        final double amount = 0.6;
        final Vector3Dd p = new Vector3Dd(1.3, 0.4, 2.5);
        final Vector3Dd m = p.add(
            noise.differentialTurbulence(p.x(), p.y(), p.z(), OCTAVES).multiply(amount));
        final Vector3Dd direction = new Vector3Dd(1, 1, 1);

        // Action
        textures.bozo(p.x(), p.y(), p.z(), amount, OCTAVES, valueMap, color);
        final double bozo = takeValue();
        textures.gradient(p.x(), p.y(), p.z(), amount, valueMap, direction, OCTAVES, color);
        final double gradient = takeValue();
        textures.leopard(p.x(), p.y(), p.z(), amount, OCTAVES, valueMap, color);
        final double leopard = takeValue();
        textures.onion(p.x(), p.y(), p.z(), amount, OCTAVES, valueMap, color);
        final double onion = takeValue();

        // Assert
        textures.bozo(m.x(), m.y(), m.z(), 0, OCTAVES, valueMap, color);
        assertThat(bozo).isCloseTo(takeValue(), within(EPSILON));
        textures.gradient(m.x(), m.y(), m.z(), 0, valueMap, direction, OCTAVES, color);
        assertThat(gradient).isCloseTo(takeValue(), within(EPSILON));
        textures.leopard(m.x(), m.y(), m.z(), 0, OCTAVES, valueMap, color);
        assertThat(leopard).isCloseTo(takeValue(), within(EPSILON));
        textures.onion(m.x(), m.y(), m.z(), 0, OCTAVES, valueMap, color);
        assertThat(onion).isCloseTo(takeValue(), within(EPSILON));
        assertThat(m.subtract(p).length()).isGreaterThan(1.0e-3);
    }

    /// White, green, blue and red for noises under 0.4, 0.6, 0.8 and 1
    @Test
    void given_noPalette_when_bozo_then_colorDependsOnTheNoiseLevel()
    {
        // 1. Arrange
        final Random random = new Random(5L);
        final int[] used = new int[4];

        for ( int i = 0; i < SAMPLES; i++ ) {
            final double x = 30 * random.nextDouble();
            final double level = noise.noise(x, 0.5, 0.5);
            color.set(new ColorRgba(0, 0, 0, 0));

            // Action
            textures.bozo(x, 0.5, 0.5, 0, OCTAVES, null, color);

            // Assert
            if ( level < 0.4 ) {
                used[0]++;
                expectColor(1, 1, 1, 0, 0.0);
            }
            else if ( level < 0.6 ) {
                used[1]++;
                expectColor(0, 1, 0, 0, 0.0);
            }
            else if ( level < 0.8 ) {
                used[2]++;
                expectColor(0, 0, 1, 0, 0.0);
            }
            else {
                used[3]++;
                expectColor(1, 0, 0, 0, 0.0);
            }
        }
        assertThat(used).doesNotContain(0);
    }

    /// Veins perpendicular to x, as a triangle wave of period 1
    @ParameterizedTest
    @CsvSource({"0.0, 0.0", "0.25, 0.5", "0.5, 1.0", "1.75, 0.5", "-0.125, 0.25"})
    void given_noTurbulence_when_marble_then_valueIsATriangleWaveOfX(double x, double expected)
    {
        // Action
        textures.marble(x, 0.3, 0.7, 0, OCTAVES, valueMap, color);

        // Assert
        assertThat(takeValue()).isCloseTo(expected, within(EPSILON));
    }

    @Test
    void given_noPalette_when_marble_then_redIsConstantAndTheRestFollowsTheWave()
    {
        // Action
        textures.marble(0.25, 0.3, 0.7, 0, OCTAVES, null, color);

        // Assert
        expectColor(0.9, 0.4, 0.4, 0, EPSILON);
    }

    @Test
    void given_turbulence_when_marble_then_xIsMovedByTheScalarTurbulence()
    {
        // 1. Arrange
        final double moved = 0.1 + 0.8 * noise.turbulence(0.1, 0.3, 0.7, OCTAVES);

        // Action
        textures.marble(0.1, 0.3, 0.7, 0.8, OCTAVES, valueMap, color);
        final double value = takeValue();
        textures.marble(moved, 0, 0, 0, OCTAVES, valueMap, color);

        // Assert
        assertThat(value).isCloseTo(takeValue(), within(EPSILON));
    }

    /// Rings around the z axis, as a triangle wave of the distance to it
    @ParameterizedTest
    @CsvSource({
        "0.15, 0.2, 0.5, 0.666, 0.312, 0.2",
        "0.3, 0.4, 1.0, 0.4, 0.133, 0.066",
        "3.0, 4.0, 0.0, 0.666, 0.312, 0.2",
        "-0.42, 0.56, 0.6, 0.666, 0.312, 0.2"
    })
    void given_noTurbulence_when_wood_then_ringsSurroundTheAxis(
        double x, double y, double expected, double r, double g, double b)
    {
        // Action
        textures.wood(x, y, 9.3, 0, OCTAVES, valueMap, color);
        final double value = takeValue();

        // Assert
        assertThat(value).isCloseTo(expected, within(EPSILON));
        if ( Math.abs(expected - 0.6) > EPSILON ) {
            textures.wood(x, y, 9.3, 0, OCTAVES, null, color);
            expectColor(r, g, b, 0, 0.0);
        }
    }

    /**
    Without octaves the bands only depend on z, with 1.1 of them per unit:
    ((1 + sin(2 pi 1.1 z)) / 2) ^ 0.77.
    */
    @ParameterizedTest
    @CsvSource({"0.0", "0.1", "0.3", "0.45", "0.8", "2.2", "-0.3"})
    void given_noOctaves_when_agate_then_bandsArePerpendicularToZ(double z)
    {
        // 1. Arrange
        final double expected = Math.pow((1 + Math.sin(2 * Math.PI * 1.1 * z)) / 2, 0.77);

        // Action
        textures.agate(5.0, -3.0, z, 0, valueMap, color);

        // Assert
        assertThat(takeValue()).isCloseTo(expected, within(0.01));
    }

    @Test
    void given_noPalette_when_agate_then_colorDependsOnTheBand()
    {
        // 1. Arrange
        final int[] used = new int[3];

        for ( int i = 0; i < SAMPLES; i++ ) {
            final double z = i / 100.0;
            textures.agate(0, 0, z, 0, valueMap, color);
            final double band = takeValue();

            // Action
            textures.agate(0, 0, z, 0, null, color);

            // Assert
            if ( band < 0.5 ) {
                used[0]++;
                expectColor(1 - band / 10, 1 - band / 5, 1 - band, 0, EPSILON);
            }
            else if ( band < 0.6 ) {
                used[1]++;
                expectColor(0.9, 0.7, 1 - band, 0, EPSILON);
            }
            else {
                used[2]++;
                expectColor(1.6 - band, 1.3 - band, 1 - band, 0, EPSILON);
            }
            color.set(new ColorRgba(0, 0, 0, 0));
        }
        assertThat(used).doesNotContain(0);
    }
}
