#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

const double EPS = 1.0e-12;

class LightnessToneMapTest : public ::testing::Test {
  protected:
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    LightnessToneMap toneMap;

    /// Radiance of a channel whose luminance is that of the reference white
    double whiteRadiance;

    void SetUp() override
    {
        context.setReferenceLuminance(200.0);
        toneMap.init(context);
        whiteRadiance = 200.0 / context.getColorSpace().getEfficacyInLumensPerWatt();
    }
};

TEST_F(LightnessToneMapTest, given_referenceWhite_when_scaleForDisplay_then_lightnessIsOneHundredPercent) {
    // Action
    const ColorRgb display = toneMap.scaleForDisplay(
        ColorRgb(whiteRadiance, whiteRadiance, whiteRadiance));

    // Assert
    EXPECT_NEAR(display.getR(), 1.0, EPS);
    EXPECT_NEAR(display.getG(), 1.0, EPS);
    EXPECT_NEAR(display.getB(), 1.0, EPS);
}

/**
Documented in the operator: the reference luminance is 5.42 times the one
of the surface that maps to the mid gray, L* = 50.
*/
TEST_F(LightnessToneMapTest, given_midGraySurface_when_scaleForDisplay_then_lightnessIsHalf) {
    // Action
    const ColorRgb display = toneMap.scaleForDisplay(
        ColorRgb(0.0, whiteRadiance / 5.42, 0.0));

    // Assert
    EXPECT_NEAR(display.getG(), 0.5, 0.01);
}

/**
[CIE1976]: L* = 903.3 Y / Y_n below 0.008856.
*/
TEST_F(LightnessToneMapTest, given_veryDarkColor_when_scaleForDisplay_then_lightnessIsLinear) {
    // Action
    const ColorRgb display = toneMap.scaleForDisplay(
        ColorRgb(0.0, 0.0, 0.001 * whiteRadiance));

    // Assert
    EXPECT_NEAR(display.getB(), 0.009033, EPS);
}

TEST_F(LightnessToneMapTest, given_color_when_scaleForDisplay_then_chromaticityIsKeptWhateverTheLargestChannel) {
    // 1. Arrange
    const double w = whiteRadiance;

    // Action
    const ColorRgb reddish = toneMap.scaleForDisplay(ColorRgb(w, w / 2.0, w / 4.0));
    const ColorRgb greenish = toneMap.scaleForDisplay(ColorRgb(w / 2.0, w, w / 4.0));
    const ColorRgb bluish = toneMap.scaleForDisplay(ColorRgb(w / 2.0, w / 4.0, w));

    // Assert
    EXPECT_NEAR(reddish.distance(ColorRgb(1.0, 0.5, 0.25)), 0.0, EPS);
    EXPECT_NEAR(greenish.distance(ColorRgb(0.5, 1.0, 0.25)), 0.0, EPS);
    EXPECT_NEAR(bluish.distance(ColorRgb(0.5, 0.25, 1.0)), 0.0, EPS);
}

TEST_F(LightnessToneMapTest, given_nothingToScale_when_scaleForDisplay_then_radianceIsReturned) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);
    const LightnessToneMap withoutContext = LightnessToneMap();

    // Action
    const ColorRgb black = toneMap.scaleForDisplay(ColorRgb());
    const ColorRgb notInitialized = withoutContext.scaleForDisplay(color);
    context.setReferenceLuminance(0.0);
    const ColorRgb withoutReference = toneMap.scaleForDisplay(color);

    // Assert
    EXPECT_EQ(black, ColorRgb());
    EXPECT_EQ(notInitialized, color);
    EXPECT_EQ(withoutReference, color);
}

TEST_F(LightnessToneMapTest, given_operatorWithoutWorldMapping_when_scaleForComputations_then_radianceIsNotChanged) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);

    // Action
    const ColorRgb scaled = toneMap.scaleForComputations(color);

    // Assert
    EXPECT_EQ(scaled, color);
}
