#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"

const double EPS = 1.0e-12;

class WardToneMapTest : public ::testing::Test {
  protected:
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    WardToneMap toneMap = WardToneMap();
};

/**
The display observer is adapted to half the maximum luminance of the
screen: a world with that adaptation needs no change of contrast.
*/
TEST_F(WardToneMapTest, given_worldAdaptedAsTheDisplay_when_scaleForComputations_then_radianceIsKept) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);
    context.setRealWorldAdaptionLuminance(context.getMaximumDisplayLuminance() / 2.0);
    toneMap.init(context);

    // Action
    const ColorRgb scaled = toneMap.scaleForComputations(color);

    // Assert
    EXPECT_NEAR(scaled.distance(color), 0.0, EPS);
}

TEST_F(WardToneMapTest, given_color_when_scaledBothWays_then_displayIsTheFractionOfTheMaximumLuminance) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);
    context.setRealWorldAdaptionLuminance(2000.0);
    toneMap.init(context);

    // Action
    const ColorRgb computed = toneMap.scaleForComputations(color);
    const ColorRgb displayed = toneMap.scaleForDisplay(color);

    // Assert
    const double toDisplay = context.getColorSpace().getEfficacyInLumensPerWatt() /
        context.getMaximumDisplayLuminance();
    EXPECT_NEAR(displayed.distance(computed.multiply(toDisplay)), 0.0, EPS);
    // A brighter world has to be dimmed
    EXPECT_GT(computed.getG(), 0);
    EXPECT_LT(computed.getG(), color.getG());
}
