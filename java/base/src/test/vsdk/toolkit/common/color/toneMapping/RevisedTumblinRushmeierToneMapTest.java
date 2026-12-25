package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Offset;
import org.assertj.core.data.Percentage;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

/**
Properties of [TUMB1999b] Equation (17),
L_d = m(L_wa) L_da (L_w / L_wa)^(gamma_w / gamma_d).
*/
class RevisedTumblinRushmeierToneMapTest
{
    private final ToneMappingContext context = new ToneMappingContext(1.0e-6);
    private final RevisedTumblinRushmeierToneMap toneMap = new RevisedTumblinRushmeierToneMap();

    private double displayAdaptation()
    {
        return context.getMaximumDisplayLuminance() / Math.sqrt(context.getMaximumDisplayContrast());
    }

    private ColorRgb grayOfLuminance(double luminance)
    {
        final double radiance = luminance / context.getColorSpace().getEfficacyInLumensPerWatt();
        return new ColorRgb(radiance, radiance, radiance);
    }

    /**
    With both observers in the same state of adaptation m = 1 and both
    gammas are equal: luminances are not changed.
    */
    @ParameterizedTest
    @ValueSource(doubles = {1.0, 14.0, 90.0})
    void given_worldAdaptationEqualToTheDisplayOne_when_scaled_then_luminanceIsKept(double luminance)
    {
        // 1. Arrange
        context.setRealWorldAdaptionLuminance(displayAdaptation());
        toneMap.init(context);
        final ColorRgb color = grayOfLuminance(luminance);

        // Action
        final double computed = toneMap.scaleForComputations(color).getG() *
            context.getColorSpace().getEfficacyInLumensPerWatt();
        // scaleForDisplay takes PI times the luminance as that of the world
        final double displayed = toneMap.scaleForDisplay(color.multiply(1.0 / Math.PI)).getG() *
            context.getMaximumDisplayLuminance();

        // Assert
        assertThat(computed).isCloseTo(luminance, Percentage.withPercentage(0.001));
        assertThat(displayed).isCloseTo(luminance, Percentage.withPercentage(0.001));
    }

    /**
    Equation (18): gamma(L_a) = 1.855 + 0.4 log10(L_a), and 2.655 above
    100 cd/m^2.
    */
    @ParameterizedTest
    @ValueSource(doubles = {1.0, 100.0, 5000.0})
    void given_luminanceRatio_when_scaled_then_itIsRaisedToTheRatioOfGammas(double worldAdaptation)
    {
        // 1. Arrange
        context.setRealWorldAdaptionLuminance(worldAdaptation);
        toneMap.init(context);
        final double worldGamma =
            worldAdaptation > 100.0 ? 2.655 : 1.855 + 0.4 * Math.log10(worldAdaptation);
        final double displayGamma = 1.855 + 0.4 * Math.log10(displayAdaptation());

        // Action
        final double ratio = toneMap.scaleForComputations(grayOfLuminance(30.0)).getG() /
            toneMap.scaleForComputations(grayOfLuminance(10.0)).getG();

        // Assert
        assertThat(ratio).isCloseTo(
            Math.pow(3.0, worldGamma / displayGamma), Offset.offset(1.0e-4));
    }

    @Test
    void given_black_when_scaled_then_resultIsBlack()
    {
        // 1. Arrange
        toneMap.init(context);

        // Action
        final ColorRgb computed = toneMap.scaleForComputations(new ColorRgb());
        final ColorRgb displayed = toneMap.scaleForDisplay(new ColorRgb());

        // Assert
        assertThat(computed).isEqualTo(new ColorRgb());
        assertThat(displayed).isEqualTo(new ColorRgb());
    }
}
