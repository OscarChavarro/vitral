#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/logging/FatalErrorsAsExceptions.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"

namespace {

class DoublingToneMap : public ToneMap {
  protected:
    void initParameters(const ToneMappingContext & /*toneMapOptions*/) override {}

  public:
    ColorRgb scaleForComputations(const ColorRgb &radiance) const override {
        return scaleForDisplay(radiance);
    }
    ColorRgb scaleForDisplay(const ColorRgb &radiance) const override {
        return radiance.multiply(2.0);
    }
    const Cie &usedColorSpace() const { return getColorSpace(); }
};

}

class ToneMapTest : public ::testing::Test {
  protected:
    void TearDown() override { ToneMap::setActiveToneMap(nullptr); }
};

TEST_F(ToneMapTest, LightnessMapsReferenceWhiteAndKeepsChannelRatios) {
    ToneMappingContext context(1e-6);
    context.setReferenceLuminance(context.getColorSpace().getEfficacyInLumensPerWatt());
    LightnessToneMap toneMap;
    toneMap.init(context);
    for (const ColorRgb& input : {ColorRgb(1, 0.5, 0.25), ColorRgb(0.25, 1, 0.5),
                                  ColorRgb(0.5, 0.25, 1)}) {
        ColorRgb result = toneMap.scaleForDisplay(input);
        EXPECT_NEAR(input.r(), result.r(), 1e-12);
        EXPECT_NEAR(input.g(), result.g(), 1e-12);
        EXPECT_NEAR(input.b(), result.b(), 1e-12);
    }
}

TEST_F(ToneMapTest, LightnessUsesLinearToeAndReadsUpdatedReferenceLuminance) {
    ToneMappingContext context(1e-6);
    const double efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();
    context.setReferenceLuminance(efficacy);
    LightnessToneMap toneMap;
    toneMap.init(context);
    ColorRgb dim = toneMap.scaleForDisplay(ColorRgb(0.001, 0.0005, 0));
    EXPECT_NEAR(0.009033, dim.r(), 1e-12);
    EXPECT_NEAR(0.0045165, dim.g(), 1e-12);
    context.setReferenceLuminance(2 * efficacy);
    EXPECT_NEAR(0.0045165, toneMap.scaleForDisplay(ColorRgb(0.001, 0, 0)).r(), 1e-12);
    context.setReferenceLuminance(0);
    EXPECT_DOUBLE_EQ(0.001, toneMap.scaleForDisplay(ColorRgb(0.001, 0, 0)).r());
    EXPECT_DOUBLE_EQ(0, toneMap.scaleForDisplay(ColorRgb()).r());
}

TEST_F(ToneMapTest, TumblinRushmeierIsIdentityForEqualObserverAdaptation) {
    ToneMappingContext context(1e-6);
    context.setMaximumDisplayLuminance(100);
    context.setMaximumDisplayContrast(100);
    context.setRealWorldAdaptionLuminance(10); // Lmax / sqrt(contrast).
    TumblinRushmeierToneMap toneMap;
    toneMap.init(context);
    const ColorRgb input(0.1, 0.2, 0.4);
    ColorRgb result = toneMap.scaleForComputations(input);
    EXPECT_NEAR(input.r(), result.r(), 1e-12);
    EXPECT_NEAR(input.g(), result.g(), 1e-12);
    EXPECT_NEAR(input.b(), result.b(), 1e-12);
    result = toneMap.scaleForDisplay(input);
    ASSERT_GT(result.r(), 0);
    EXPECT_NEAR(2, result.g() / result.r(), 1e-12);
    EXPECT_NEAR(4, result.b() / result.r(), 1e-12);
}

TEST_F(ToneMapTest, TumblinRushmeierClampsBlackAndBelowDisplayThreshold) {
    ToneMappingContext context(1e-6);
    TumblinRushmeierToneMap toneMap;
    toneMap.init(context);
    for (double value : {0.0, -0.1}) {
        ColorRgb result = toneMap.scaleForComputations(ColorRgb(value, value, value));
        EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
        result = toneMap.scaleForDisplay(ColorRgb(value, value, value));
        EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
    }
    ColorRgb result = toneMap.scaleForDisplay(ColorRgb(1e-30, 1e-30, 1e-30));
    EXPECT_DOUBLE_EQ(0, result.r()); EXPECT_DOUBLE_EQ(0, result.g()); EXPECT_DOUBLE_EQ(0, result.b());
}

namespace {

ColorRgb
displayValueOf(ToneMap &toneMap, double worldAdaptationLuminance, const ColorRgb &radiance) {
    ToneMappingContext context(1.0e-6);
    context.setRealWorldAdaptionLuminance(worldAdaptationLuminance);
    toneMap.init(context);
    return toneMap.scaleForDisplay(radiance);
}

}

TEST_F(ToneMapTest, WardMatchesTheGemScalefactor) {
    // 1. Arrange
    // [WARD1994] p. 418: sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
    ToneMappingContext context(1.0e-6);
    WardToneMap ward;
    ward.init(context);
    const double ldMax = context.getMaximumDisplayLuminance();
    const double lwa = context.getRealWorldAdaptionLuminance();
    const double sf = java::Math::pow((1.219 + java::Math::pow(ldMax / 2.0, 0.4)) /
                                      (1.219 + java::Math::pow(lwa, 0.4)), 2.5) / ldMax;
    const double expected = 0.01 * context.getColorSpace().getEfficacyInLumensPerWatt() * sf;

    // Action
    const ColorRgb display = ward.scaleForDisplay(ColorRgb(0.01, 0.01, 0.01));

    // Assert
    EXPECT_NEAR(display.getR(), expected, 1.0e-12);
    EXPECT_NEAR(display.getG(), expected, 1.0e-12);
    EXPECT_NEAR(display.getB(), expected, 1.0e-12);
}

TEST_F(ToneMapTest, RevisedTumblinRushmeierDependsOnWorldAdaptation) {
    // 1. Arrange
    RevisedTumblinRushmeierToneMap toneMap;
    const ColorRgb radiance(0.05, 0.05, 0.05);

    // Action
    const ColorRgb dim = displayValueOf(toneMap, 1.0, radiance);
    const ColorRgb bright = displayValueOf(toneMap, 1000.0, radiance);

    // Assert
    EXPECT_GT(dim.getG(), 0.0);
    EXPECT_GT(dim.getG(), bright.getG());
}

TEST_F(ToneMapTest, FerwerdaIsNotBlack) {
    // 1. Arrange
    FerwerdaToneMap toneMap;

    // Action
    const ColorRgb display = displayValueOf(toneMap, 10.0, ColorRgb(0.01, 0.02, 0.03));

    // Assert
    EXPECT_GT(display.getR(), 0.0);
    EXPECT_GT(display.getG(), 0.0);
    EXPECT_GT(display.getB(), 0.0);
}

TEST_F(ToneMapTest, FerwerdaScotopicShiftIsAchromatic) {
    // 1. Arrange
    // [FERW1996] Equation (6): above the mesopic range k = 0 and only the
    // photopic colour remains; below it the scotopic part is added to every
    // channel alike
    FerwerdaToneMap toneMap;
    const ColorRgb red(0.01, 0.0, 0.0);

    // Action
    const ColorRgb photopic = displayValueOf(toneMap, 1000.0, red);
    const ColorRgb scotopic = displayValueOf(toneMap, 0.001, red);

    // Assert
    EXPECT_GT(photopic.getR(), 0.0);
    EXPECT_EQ(photopic.getG(), 0.0);
    EXPECT_EQ(photopic.getB(), 0.0);
    EXPECT_GT(scotopic.getG(), 0.0);
    EXPECT_EQ(scotopic.getG(), scotopic.getB());
    EXPECT_GT(scotopic.getR(), scotopic.getG());
}

TEST_F(ToneMapTest, given_contextWithOtherPrimaries_when_init_then_theirColorSpaceIsUsed) {
    // 1. Arrange
    const Cie ntsc = Cie(0.670, 0.330, 0.210, 0.710, 0.140, 0.080, 0.3333333333, 0.3333333333);
    ToneMappingContext context = ToneMappingContext(1.0e-6);
    DoublingToneMap toneMap;
    context.setColorSpace(ntsc);

    // Action
    toneMap.init(context);

    // Assert
    // C++ keeps a copy of the color space
    EXPECT_EQ(toneMap.usedColorSpace().getRedX(), ntsc.getRedX());
    EXPECT_EQ(toneMap.usedColorSpace().getGreenY(), ntsc.getGreenY());
    EXPECT_EQ(toneMap.usedColorSpace().getBlueX(), ntsc.getBlueX());
}

TEST_F(ToneMapTest, given_noActiveToneMap_when_radianceToRgb_then_fatalErrorIsRaised) {
    // 1. Arrange
    const FatalErrorsAsExceptions fatalErrors;
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    // Action / Assert
    EXPECT_THROW(ToneMap::radianceToRgb(ColorRgb(), context), VSDKFatalException);
}

TEST_F(ToneMapTest, given_activeToneMap_when_radianceToRgb_then_resultIsClippedToTheUnitCube) {
    // 1. Arrange
    ToneMappingContext context = ToneMappingContext(1.0e-6);
    DoublingToneMap doubling;
    ToneMap::setActiveToneMap(&doubling);

    // Action
    const ColorRgb inside = ToneMap::radianceToRgb(ColorRgb(0.1, 0.2, 0.3), context);
    const ColorRgb above = ToneMap::radianceToRgb(ColorRgb(0.6, 0.7, 0.8), context);
    const ColorRgb below = ToneMap::radianceToRgb(ColorRgb(-0.1, -0.2, -0.3), context);

    // Assert
    EXPECT_EQ(inside, ColorRgb(0.2, 0.4, 0.6));
    EXPECT_EQ(above, ColorRgb(1.0, 1.0, 1.0));
    EXPECT_EQ(below, ColorRgb(0.0, 0.0, 0.0));
}

TEST_F(ToneMapTest, given_brightnessAdjustment_when_radianceToRgb_then_itScalesBeforeTheOperator) {
    // 1. Arrange
    ToneMappingContext context = ToneMappingContext(1.0e-6);
    context.setPowBrightnessAdjust(0.25);
    DoublingToneMap doubling;
    ToneMap::setActiveToneMap(&doubling);

    // Action
    const ColorRgb adjusted = ToneMap::radianceToRgb(ColorRgb(1.0, 0.5, 0.25), context);

    // Assert
    EXPECT_EQ(adjusted, ColorRgb(0.5, 0.25, 0.125));
}

/**
Each channel is raised to 1 / gamma; a null gamma means no correction. The
values are multiples of 1 / 4096, so they are exact entries of the tables.
*/
TEST_F(ToneMapTest, given_gammaPerChannel_when_toneMappingGammaCorrection_then_eachOneIsCorrected) {
    struct Case {
        double value;
        double expectedR;
        double expectedG;
        double expectedB;
    };
    const Case cases[] = {
        {0.0, 0.0, 0.0, 0.0},
        {0.25, 0.5, 0.25, 0.0625},
        {0.5625, 0.75, 0.5625, 0.31640625},
        {1.0, 1.0, 1.0, 1.0}};
    for ( const Case &testCase : cases ) {
        const double value = testCase.value;
        const double expectedR = testCase.expectedR;
        const double expectedG = testCase.expectedG;
        const double expectedB = testCase.expectedB;
        // 1. Arrange
        ToneMappingContext context = ToneMappingContext(1.0e-6);
        ToneMap::recomputeGammaTables(context, ColorRgb(2.0, 0.0, 0.5), 1.0e-6);

        // Action
        const ColorRgb corrected =
            ToneMap::toneMappingGammaCorrection(ColorRgb(value, value, value), context);

        // Assert
        EXPECT_NEAR(corrected.getR(), expectedR, 1.0e-12);
        EXPECT_NEAR(corrected.getG(), expectedG, 1.0e-12);
        EXPECT_NEAR(corrected.getB(), expectedB, 1.0e-12);
    }
}
