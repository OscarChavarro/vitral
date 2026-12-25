package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Percentage;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

/**
Expected values from the thresholds of [FERW1996] evaluated at adaptations
where Equations (4) and (5) have a closed form.
*/
class FerwerdaToneMapTest
{
    private static final Percentage RELATIVE = Percentage.withPercentage(1.0e-9);

    private final ToneMappingContext context = new ToneMappingContext(1.0e-6);
    private final FerwerdaToneMap toneMap = new FerwerdaToneMap();

    @Test
    void given_photopicWorldAdaptedAsTheDisplay_when_scaled_then_luminanceIsNotChanged()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);
        context.setRealWorldAdaptionLuminance(context.getMaximumDisplayLuminance() / 2.0);
        toneMap.init(context);
        final double efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();

        // Action
        final ColorRgb luminance = toneMap.scaleForComputations(color);
        final ColorRgb display = toneMap.scaleForDisplay(color);

        // Assert
        assertThat(luminance.getR()).isCloseTo(0.1 * efficacy, RELATIVE);
        assertThat(luminance.getG()).isCloseTo(0.2 * efficacy, RELATIVE);
        assertThat(luminance.getB()).isCloseTo(0.3 * efficacy, RELATIVE);
        assertThat(display.getG()).isCloseTo(
            luminance.getG() / context.getMaximumDisplayLuminance(), RELATIVE);
    }

    /**
    A display of L_dmax = 200 is adapted to 100 cd/m^2, where the cone
    threshold is 10^(2 - 1.255). A red color has only the scotopic part in its
    green channel: k L_ws t_p(L_da) / t_s(L_wa), with 0.062 as the weight of red.
    */
    @ParameterizedTest
    @CsvSource({
        // log10(L_wa), log10(t_s(L_wa)), k(L_wa); in the third row
        // 0.405 log10(L_wa) + 1.6 = 1
        "-5.0, -2.86, 1.0",
        "-3.0, -2.735174190736708, 1.0",
        "-1.4814814814814814, -1.86, 0.6913580246913580",
        "-0.85, -1.245, 0.5",
        "0.0, -0.395, 0.24242424242424243",
        "1.0, 0.605, 0.0"
    })
    void given_worldAdaptation_when_scaled_then_scotopicPartFollowsItsThresholdAndWeight(
        double logAdaptation, double logRodThreshold, double mesopicFactor)
    {
        // 1. Arrange
        context.setMaximumDisplayLuminance(200.0);
        context.setRealWorldAdaptionLuminance(Math.pow(10.0, logAdaptation));
        toneMap.init(context);
        final double radiance = 0.01;
        final double scotopicLuminance =
            0.062 * radiance * context.getColorSpace().getEfficacyInLumensPerWatt();

        // Action
        final ColorRgb luminance = toneMap.scaleForComputations(new ColorRgb(radiance, 0.0, 0.0));

        // Assert
        final double expected = mesopicFactor * scotopicLuminance *
            Math.pow(10.0, 2.0 - 1.255 - logRodThreshold);
        assertThat(luminance.getG()).isCloseTo(expected, Percentage.withPercentage(1.0e-3));
        assertThat(luminance.getB()).isEqualTo(luminance.getG());
    }
}
