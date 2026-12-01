package vsdk.toolkit.common.color.toneMapping;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of `cpp/base/src/test/tone_mapping_tests.cpp`; each test method is
named `<cpp suite>_<cpp test>`.
*/
class ToneMappingTest
{
    private static ColorRgb displayValueOf(ToneMap toneMap, double worldAdaptationLuminance, ColorRgb radiance)
    {
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        context.realWorldAdaptionLuminance = worldAdaptationLuminance;
        toneMap.init(context);
        return toneMap.scaleForDisplay(radiance);
    }

    @Test
    void ToneMappingTest_WardMatchesTheGemScalefactor()
    {
        // [WARD1994] p. 418: sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
        final ToneMappingContext context = new ToneMappingContext(1.0e-6);
        final WardToneMap ward = new WardToneMap();
        ward.init(context);
        final double ldMax = context.maximumDisplayLuminance;
        final double lwa = context.realWorldAdaptionLuminance;
        final double sf = Math.pow((1.219 + Math.pow(ldMax / 2.0, 0.4)) /
                                   (1.219 + Math.pow(lwa, 0.4)), 2.5) / ldMax;
        final double expected = 0.01 * context.getColorSpace().getLuminousEfficacy() * sf;
        final ColorRgb display = ward.scaleForDisplay(new ColorRgb(0.01, 0.01, 0.01));
        expectNear(display.getR(), expected, 1.0e-12);
        expectNear(display.getG(), expected, 1.0e-12);
        expectNear(display.getB(), expected, 1.0e-12);
    }

    @Test
    void ToneMappingTest_RevisedTumblinRushmeierDependsOnWorldAdaptation()
    {
        final RevisedTumblinRushmeierToneMap toneMap = new RevisedTumblinRushmeierToneMap();
        final ColorRgb radiance = new ColorRgb(0.05, 0.05, 0.05);
        final ColorRgb dim = displayValueOf(toneMap, 1.0, radiance);
        final ColorRgb bright = displayValueOf(toneMap, 1000.0, radiance);
        expectGt(dim.getG(), 0.0);
        expectGt(dim.getG(), bright.getG());
    }

    @Test
    void ToneMappingTest_FerwerdaIsNotBlack()
    {
        final FerwerdaToneMap toneMap = new FerwerdaToneMap();
        final ColorRgb display = displayValueOf(toneMap, 10.0, new ColorRgb(0.01, 0.02, 0.03));
        expectGt(display.getR(), 0.0);
        expectGt(display.getG(), 0.0);
        expectGt(display.getB(), 0.0);
    }

    @Test
    void ToneMappingTest_FerwerdaScotopicShiftIsAchromatic()
    {
        // [FERW1996] Equation (6): above the mesopic range k = 0 and only the
        // photopic colour remains; below it the scotopic part is added to every
        // channel alike
        final FerwerdaToneMap toneMap = new FerwerdaToneMap();
        final ColorRgb red = new ColorRgb(0.01, 0.0, 0.0);
        final ColorRgb photopic = displayValueOf(toneMap, 1000.0, red);
        expectGt(photopic.getR(), 0.0);
        expectEq(photopic.getG(), 0.0);
        expectEq(photopic.getB(), 0.0);

        final ColorRgb scotopic = displayValueOf(toneMap, 0.001, red);
        expectGt(scotopic.getG(), 0.0);
        expectEq(scotopic.getG(), scotopic.getB());
        expectGt(scotopic.getR(), scotopic.getG());
    }
}
