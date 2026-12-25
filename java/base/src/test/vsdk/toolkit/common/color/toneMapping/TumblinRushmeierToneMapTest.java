package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

/**
The operator joins two observers back to back: the displayed luminance has to
give to the observer of the screen the brightness that the real world gives to
its own observer. The expected values come from that equality, with the
brightness of [TUMB1993] Equations (8a), (9) and (10) written here.
*/
class TumblinRushmeierToneMapTest
{
    private static final double LAMBERTS_PER_NIT = Math.PI * 1.0e-4;

    private ToneMappingContext context;
    private TumblinRushmeierToneMap toneMap;
    private double efficacy;

    @BeforeEach
    void createOperator()
    {
        context = new ToneMappingContext(1.0e-6);
        context.setRealWorldAdaptionLuminance(500.0);
        toneMap = new TumblinRushmeierToneMap();
        toneMap.init(context);
        efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();
    }

    /// Logarithm of the brightness of a luminance (cd/m^2) for an adapted eye
    private static double logBrightness(double luminance, double adaptationLuminance)
    {
        final double l = Math.log10(adaptationLuminance * LAMBERTS_PER_NIT);
        final double alpha = 0.4 * l + 2.92;
        final double beta = -0.4 * l * l - 2.584 * l + 2.0208;
        return alpha * Math.log10(luminance * LAMBERTS_PER_NIT) + beta;
    }

    private double displayAdaptation()
    {
        return context.getMaximumDisplayLuminance() / Math.sqrt(context.getMaximumDisplayContrast());
    }

    @ParameterizedTest
    @ValueSource(doubles = {0.1, 1.0, 5.0})
    void given_grayRadiance_when_scaleForComputations_then_bothObserversSeeTheSameBrightness(
        double radiance)
    {
        // 1. Arrange
        final double worldLuminance = efficacy * radiance;

        // Action
        final ColorRgb scaled =
            toneMap.scaleForComputations(new ColorRgb(radiance, radiance, radiance));

        // Assert
        final double displayLuminance = efficacy * scaled.getG();
        assertThat(logBrightness(displayLuminance, displayAdaptation())).isCloseTo(
            logBrightness(worldLuminance, context.getRealWorldAdaptionLuminance()), Offset.offset(1.0e-9));
    }

    /**
    [TUMB1993] Equation (15): the display input is L_d / L_dmax - 1 / C_max.
    */
    @Test
    void given_grayRadiance_when_scaleForDisplay_then_bothObserversSeeTheSameBrightness()
    {
        // 1. Arrange
        final double radiance = 1.0;
        final double worldLuminance = Math.PI * efficacy * radiance;

        // Action
        final ColorRgb display =
            toneMap.scaleForDisplay(new ColorRgb(radiance, radiance, radiance));

        // Assert
        final double displayLuminance = context.getMaximumDisplayLuminance() *
            (display.getG() + 1.0 / context.getMaximumDisplayContrast());
        assertThat(display.getG()).isPositive();
        assertThat(logBrightness(displayLuminance, displayAdaptation())).isCloseTo(
            logBrightness(worldLuminance, context.getRealWorldAdaptionLuminance()), Offset.offset(1.0e-9));
    }

    @Test
    void given_worldAdaptationEqualToTheDisplayOne_when_scaleForComputations_then_colorIsKept()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);
        context.setRealWorldAdaptionLuminance(displayAdaptation());
        toneMap.init(context);

        // Action
        final ColorRgb scaled = toneMap.scaleForComputations(color);

        // Assert
        assertThat(scaled.distance(color)).isCloseTo(0.0, Offset.offset(1.0e-12));
    }

    @Test
    void given_blackOrAlmostBlack_when_scaled_then_displayIsBlack()
    {
        // Action
        final ColorRgb blackForComputations = toneMap.scaleForComputations(new ColorRgb());
        final ColorRgb blackForDisplay = toneMap.scaleForDisplay(new ColorRgb());
        // Below the smallest luminance of the screen, L_dmax / C_max
        final ColorRgb darkForDisplay =
            toneMap.scaleForDisplay(new ColorRgb(1.0e-6, 1.0e-6, 1.0e-6));

        // Assert
        assertThat(blackForComputations).isEqualTo(new ColorRgb());
        assertThat(blackForDisplay).isEqualTo(new ColorRgb());
        assertThat(darkForDisplay).isEqualTo(new ColorRgb());
    }
}
