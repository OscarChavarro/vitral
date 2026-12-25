package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

class WardToneMapTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-12);

    private final ToneMappingContext context = new ToneMappingContext(1.0e-6);
    private final WardToneMap toneMap = new WardToneMap();

    /**
    The display observer is adapted to half the maximum luminance of the
    screen: a world with that adaptation needs no change of contrast.
    */
    @Test
    void given_worldAdaptedAsTheDisplay_when_scaleForComputations_then_radianceIsKept()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);
        context.setRealWorldAdaptionLuminance(context.getMaximumDisplayLuminance() / 2.0);
        toneMap.init(context);

        // Action
        final ColorRgb scaled = toneMap.scaleForComputations(color);

        // Assert
        assertThat(scaled.distance(color)).isCloseTo(0.0, EPS);
    }

    @Test
    void given_color_when_scaledBothWays_then_displayIsTheFractionOfTheMaximumLuminance()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);
        context.setRealWorldAdaptionLuminance(2000.0);
        toneMap.init(context);

        // Action
        final ColorRgb computed = toneMap.scaleForComputations(color);
        final ColorRgb displayed = toneMap.scaleForDisplay(color);

        // Assert
        final double toDisplay = context.getColorSpace().getEfficacyInLumensPerWatt() /
            context.getMaximumDisplayLuminance();
        assertThat(displayed.distance(computed.multiply(toDisplay))).isCloseTo(0.0, EPS);
        // A brighter world has to be dimmed
        assertThat(computed.getG()).isPositive().isLessThan(color.getG());
    }
}
