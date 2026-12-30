package vsdk.toolkit.media.solidTexture;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.SolidTextureStatistics;
import vsdk.toolkit.media.palette.RGBAColorPalette;
import vsdk.toolkit.media.solidTexture.procedural.ProceduralNoise;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class TextureUtilsTest
{
    @ParameterizedTest
    @ValueSource(doubles = {0.0, 0.25, 3.0, 3.75, -0.25, -7.5, -1.0, -2.0, 1.0e9})
    void given_number_when_floorAndAbsoluteValue_then_theyAreTheOnesOfMath(double value)
    {
        // Action / Assert
        assertThat(TextureUtils.floorInline(value)).isEqualTo(Math.floor(value));
        assertThat(TextureUtils.fabsInline(value)).isEqualTo(Math.abs(value));
    }

    @Test
    void given_palette_when_computeColor_then_itIsItsLinearInterpolation()
    {
        // 1. Arrange
        final RGBAColorPalette palette = new RGBAColorPalette();
        palette.addColor(0, 0, 1, 0);
        palette.addColor(1, 0, 0, 0.5);
        final ColorRgba color = new ColorRgba(9, 9, 9, 9);

        // Action
        TextureUtils.computeColor(color, palette, 0.25);

        // Assert
        assertThat(color).usingRecursiveComparison().isEqualTo(new ColorRgba(0.25, 0, 0.75, 0.125));
    }

    @Test
    void given_numberOfWaves_when_initializeNoise_then_eachOneHasDirectionAndFrequency()
    {
        // 1. Arrange
        final TextureUtils utils = new TextureUtils();
        final int wavesBefore = utils.waveSources().length + utils.waveFrequency().length;

        // Action
        utils.initializeNoise(10);

        // Assert
        assertThat(wavesBefore).isZero();
        assertThat(utils.waveSources()).hasSize(10).doesNotHaveDuplicates();
        assertThat(utils.waveFrequency()).hasSize(10).doesNotHaveDuplicates();
        for ( int i = 0; i < 10; i++ ) {
            assertThat(utils.waveSources()[i].length()).isCloseTo(1.0, within(1.0e-12));
            // The frequency is a random number from 0 to 1, plus 0.01
            assertThat(utils.waveFrequency()[i]).isBetween(0.01, 1.01);
        }
    }

    @Test
    void given_twoInstances_when_initializeNoise_then_theyHaveTheSameWaves()
    {
        // 1. Arrange
        final TextureUtils first = new TextureUtils();
        final TextureUtils second = new TextureUtils();

        // Action
        first.initializeNoise(4);
        second.initializeNoise(6);

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            final Vector3Dd source = first.waveSources()[i];
            assertThat(second.waveSources()[i]).isEqualTo(source);
            assertThat(second.waveFrequency()[i]).isEqualTo(first.waveFrequency()[i]);
        }
    }

    @Test
    void given_statistics_when_noiseIsUsed_then_callsAreCountedThere()
    {
        // 1. Arrange
        final SolidTextureStatistics first = new SolidTextureStatistics();
        final SolidTextureStatistics second = new SolidTextureStatistics();
        final TextureUtils utils = new TextureUtils(first);
        utils.initializeNoise(5);

        // Action
        utils.initialize(second);
        utils.getProceduralNoise().noise(1, 2, 3);

        // Assert
        assertThat(first.getCallsToDNoise()).isEqualTo(5L);
        assertThat(first.getCallsToNoise()).isZero();
        assertThat(second.getCallsToNoise()).isEqualTo(1L);
    }

    @Test
    void given_noNoise_when_getProceduralNoise_then_itIsCreatedOnce()
    {
        // 1. Arrange
        final TextureUtils utils = new TextureUtils();

        // Action
        final ProceduralNoise noise = utils.getProceduralNoise();

        // Assert
        assertThat(noise).isNotNull().isSameAs(utils.getProceduralNoise());
    }
}
