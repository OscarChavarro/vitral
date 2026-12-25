package vsdk.toolkit.common.color.toneMapping;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/common/color/toneMapping/ToneMapTest.cpp`;
each test method has the name of its cpp test, and the `given_` ones only exist
in Java.
*/
class ToneMapTest
{
    private static ColorRgb displayValueOf(ToneMap toneMap, double worldAdaptationLuminance, ColorRgb radiance)
    {
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        context.setRealWorldAdaptionLuminance(worldAdaptationLuminance);
        toneMap.init(context);
        return toneMap.scaleForDisplay(radiance);
    }

    @Test
    void WardMatchesTheGemScalefactor()
    {
        // 1. Arrange
        // [WARD1994] p. 418: sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        final WardToneMap ward = new WardToneMap();
        ward.init(context);
        final double ldMax = context.getMaximumDisplayLuminance();
        final double lwa = context.getRealWorldAdaptionLuminance();
        final double sf = Math.pow((1.219 + Math.pow(ldMax / 2.0, 0.4)) /
                                   (1.219 + Math.pow(lwa, 0.4)), 2.5) / ldMax;
        final double expected = 0.01 * context.getColorSpace().getEfficacyInLumensPerWatt() * sf;

        // Action
        final ColorRgb display = ward.scaleForDisplay(new ColorRgb(0.01, 0.01, 0.01));

        // Assert
        expectNear(display.getR(), expected, 1.0e-12);
        expectNear(display.getG(), expected, 1.0e-12);
        expectNear(display.getB(), expected, 1.0e-12);
    }

    @Test
    void RevisedTumblinRushmeierDependsOnWorldAdaptation()
    {
        // 1. Arrange
        final RevisedTumblinRushmeierToneMap toneMap = new RevisedTumblinRushmeierToneMap();
        final ColorRgb radiance = new ColorRgb(0.05, 0.05, 0.05);

        // Action
        final ColorRgb dim = displayValueOf(toneMap, 1.0, radiance);
        final ColorRgb bright = displayValueOf(toneMap, 1000.0, radiance);

        // Assert
        expectGt(dim.getG(), 0.0);
        expectGt(dim.getG(), bright.getG());
    }

    @Test
    void FerwerdaIsNotBlack()
    {
        // 1. Arrange
        final FerwerdaToneMap toneMap = new FerwerdaToneMap();

        // Action
        final ColorRgb display = displayValueOf(toneMap, 10.0, new ColorRgb(0.01, 0.02, 0.03));

        // Assert
        expectGt(display.getR(), 0.0);
        expectGt(display.getG(), 0.0);
        expectGt(display.getB(), 0.0);
    }

    @Test
    void FerwerdaScotopicShiftIsAchromatic()
    {
        // 1. Arrange
        // [FERW1996] Equation (6): above the mesopic range k = 0 and only the
        // photopic colour remains; below it the scotopic part is added to every
        // channel alike
        final FerwerdaToneMap toneMap = new FerwerdaToneMap();
        final ColorRgb red = new ColorRgb(0.01, 0.0, 0.0);

        // Action
        final ColorRgb photopic = displayValueOf(toneMap, 1000.0, red);

        final ColorRgb scotopic = displayValueOf(toneMap, 0.001, red);

        // Assert
        expectGt(photopic.getR(), 0.0);
        expectEq(photopic.getG(), 0.0);
        expectEq(photopic.getB(), 0.0);
        expectGt(scotopic.getG(), 0.0);
        expectEq(scotopic.getG(), scotopic.getB());
        expectGt(scotopic.getR(), scotopic.getG());
    }

    /**
    Operator that multiplies the radiance by two.
    */
    private static final class DoublingToneMap extends ToneMap
    {
        @Override
        protected void initParameters(ToneMappingContext toneMapOptions)
        {
        }

        @Override
        public ColorRgb scaleForComputations(ColorRgb radiance)
        {
            return scaleForDisplay(radiance);
        }

        @Override
        public ColorRgb scaleForDisplay(ColorRgb radiance)
        {
            return radiance.multiply(2.0);
        }

        private Cie usedColorSpace()
        {
            return getColorSpace();
        }
    }

    @AfterEach
    void removeActiveToneMap()
    {
        ToneMap.setActiveToneMap(null);
    }

    @Test
    void given_contextWithOtherPrimaries_when_init_then_theirColorSpaceIsUsed()
    {
        // 1. Arrange
        final Cie ntsc = new Cie(0.670, 0.330, 0.210, 0.710, 0.140, 0.080, 0.3333333333, 0.3333333333);
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        final DoublingToneMap toneMap = new DoublingToneMap();
        context.setColorSpace(ntsc);

        // Action
        toneMap.init(context);

        // Assert
        assertThat(toneMap.usedColorSpace()).isSameAs(ntsc);
    }

    @Test
    void given_noActiveToneMap_when_radianceToRgb_then_fatalErrorIsRaised()
    {
        // 1. Arrange
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);

        // Action / Assert
        assertThatThrownBy(() -> ToneMap.radianceToRgb(new ColorRgb(), context))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("No active tone map");
    }

    @Test
    void given_activeToneMap_when_radianceToRgb_then_resultIsClippedToTheUnitCube()
    {
        // 1. Arrange
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        ToneMap.setActiveToneMap(new DoublingToneMap());

        // Action
        final ColorRgb inside = ToneMap.radianceToRgb(new ColorRgb(0.1, 0.2, 0.3), context);
        final ColorRgb above = ToneMap.radianceToRgb(new ColorRgb(0.6, 0.7, 0.8), context);
        final ColorRgb below = ToneMap.radianceToRgb(new ColorRgb(-0.1, -0.2, -0.3), context);

        // Assert
        assertThat(inside).isEqualTo(new ColorRgb(0.2, 0.4, 0.6));
        assertThat(above).isEqualTo(new ColorRgb(1.0, 1.0, 1.0));
        assertThat(below).isEqualTo(new ColorRgb(0.0, 0.0, 0.0));
    }

    @Test
    void given_brightnessAdjustment_when_radianceToRgb_then_itScalesBeforeTheOperator()
    {
        // 1. Arrange
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        context.setPowBrightnessAdjust(0.25);
        ToneMap.setActiveToneMap(new DoublingToneMap());

        // Action
        final ColorRgb adjusted = ToneMap.radianceToRgb(new ColorRgb(1.0, 0.5, 0.25), context);

        // Assert
        assertThat(adjusted).isEqualTo(new ColorRgb(0.5, 0.25, 0.125));
    }

    /**
    Each channel is raised to 1 / gamma; a null gamma means no correction. The
    values are multiples of 1 / 4096, so they are exact entries of the tables.
    */
    @ParameterizedTest
    @CsvSource({
        "0.0, 0.0, 0.0, 0.0",
        "0.25, 0.5, 0.25, 0.0625",
        "0.5625, 0.75, 0.5625, 0.31640625",
        "1.0, 1.0, 1.0, 1.0"
    })
    void given_gammaPerChannel_when_toneMappingGammaCorrection_then_eachOneIsCorrected(
        double value, double expectedR, double expectedG, double expectedB)
    {
        // 1. Arrange
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        ToneMap.recomputeGammaTables(context, new ColorRgb(2.0, 0.0, 0.5), 1.0e-6);

        // Action
        final ColorRgb corrected =
            ToneMap.toneMappingGammaCorrection(new ColorRgb(value, value, value), context);

        // Assert
        assertThat(corrected.getR()).isCloseTo(expectedR, Offset.offset(1.0e-12));
        assertThat(corrected.getG()).isCloseTo(expectedG, Offset.offset(1.0e-12));
        assertThat(corrected.getB()).isCloseTo(expectedB, Offset.offset(1.0e-12));
    }
}
