package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

class LightnessToneMapTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-12);

    private ToneMappingContext context;
    private LightnessToneMap toneMap;
    /// Radiance of a channel whose luminance is that of the reference white
    private double whiteRadiance;

    @BeforeEach
    void createOperator()
    {
        context = new ToneMappingContext(1.0e-6);
        context.setReferenceLuminance(200.0);
        toneMap = new LightnessToneMap();
        toneMap.init(context);
        whiteRadiance = 200.0 / context.getColorSpace().getEfficacyInLumensPerWatt();
    }

    @Test
    void given_referenceWhite_when_scaleForDisplay_then_lightnessIsOneHundredPercent()
    {
        // Action
        final ColorRgb display = toneMap.scaleForDisplay(
            new ColorRgb(whiteRadiance, whiteRadiance, whiteRadiance));

        // Assert
        assertThat(display.getR()).isCloseTo(1.0, EPS);
        assertThat(display.getG()).isCloseTo(1.0, EPS);
        assertThat(display.getB()).isCloseTo(1.0, EPS);
    }

    /**
    Documented in the operator: the reference luminance is 5.42 times the one
    of the surface that maps to the mid gray, L* = 50.
    */
    @Test
    void given_midGraySurface_when_scaleForDisplay_then_lightnessIsHalf()
    {
        // Action
        final ColorRgb display = toneMap.scaleForDisplay(
            new ColorRgb(0.0, whiteRadiance / 5.42, 0.0));

        // Assert
        assertThat(display.getG()).isCloseTo(0.5, Offset.offset(0.01));
    }

    /**
    [CIE1976]: L* = 903.3 Y / Y_n below 0.008856.
    */
    @Test
    void given_veryDarkColor_when_scaleForDisplay_then_lightnessIsLinear()
    {
        // Action
        final ColorRgb display = toneMap.scaleForDisplay(
            new ColorRgb(0.0, 0.0, 0.001 * whiteRadiance));

        // Assert
        assertThat(display.getB()).isCloseTo(0.009033, EPS);
    }

    @Test
    void given_color_when_scaleForDisplay_then_chromaticityIsKeptWhateverTheLargestChannel()
    {
        // 1. Arrange
        final double w = whiteRadiance;

        // Action
        final ColorRgb reddish = toneMap.scaleForDisplay(new ColorRgb(w, w / 2.0, w / 4.0));
        final ColorRgb greenish = toneMap.scaleForDisplay(new ColorRgb(w / 2.0, w, w / 4.0));
        final ColorRgb bluish = toneMap.scaleForDisplay(new ColorRgb(w / 2.0, w / 4.0, w));

        // Assert
        assertThat(reddish.distance(new ColorRgb(1.0, 0.5, 0.25))).isCloseTo(0.0, EPS);
        assertThat(greenish.distance(new ColorRgb(0.5, 1.0, 0.25))).isCloseTo(0.0, EPS);
        assertThat(bluish.distance(new ColorRgb(0.5, 0.25, 1.0))).isCloseTo(0.0, EPS);
    }

    @Test
    void given_nothingToScale_when_scaleForDisplay_then_radianceIsReturned()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);
        final LightnessToneMap withoutContext = new LightnessToneMap();

        // Action
        final ColorRgb black = toneMap.scaleForDisplay(new ColorRgb());
        final ColorRgb notInitialized = withoutContext.scaleForDisplay(color);
        context.setReferenceLuminance(0.0);
        final ColorRgb withoutReference = toneMap.scaleForDisplay(color);

        // Assert
        assertThat(black).isEqualTo(new ColorRgb());
        assertThat(notInitialized).isEqualTo(color);
        assertThat(withoutReference).isEqualTo(color);
    }

    @Test
    void given_operatorWithoutWorldMapping_when_scaleForComputations_then_radianceIsNotChanged()
    {
        // 1. Arrange
        final ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);

        // Action
        final ColorRgb scaled = toneMap.scaleForComputations(color);

        // Assert
        assertThat(scaled).isEqualTo(color);
    }
}
