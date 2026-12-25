#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Expected values from the thresholds of [FERW1996] evaluated at adaptations
where Equations (4) and (5) have a closed form.
*/

/// Java's `isCloseTo` with 1.0e-9 %
static void expectClose(double actual, double expected)
{
    EXPECT_NEAR(actual, expected, 1.0e-11 * std::fabs(expected));
}

class FerwerdaToneMapTest : public ::testing::Test {
  protected:
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    FerwerdaToneMap toneMap = FerwerdaToneMap();
};

TEST_F(FerwerdaToneMapTest, given_photopicWorldAdaptedAsTheDisplay_when_scaled_then_luminanceIsNotChanged) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);
    context.setRealWorldAdaptionLuminance(context.getMaximumDisplayLuminance() / 2.0);
    toneMap.init(context);
    const double efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();

    // Action
    const ColorRgb luminance = toneMap.scaleForComputations(color);
    const ColorRgb display = toneMap.scaleForDisplay(color);

    // Assert
    expectClose(luminance.getR(), 0.1 * efficacy);
    expectClose(luminance.getG(), 0.2 * efficacy);
    expectClose(luminance.getB(), 0.3 * efficacy);
    expectClose(display.getG(), luminance.getG() / context.getMaximumDisplayLuminance());
}

/**
A display of L_dmax = 200 is adapted to 100 cd/m^2, where the cone
threshold is 10^(2 - 1.255). A red color has only the scotopic part in its
green channel: k L_ws t_p(L_da) / t_s(L_wa), with 0.062 as the weight of red.
*/
TEST_F(FerwerdaToneMapTest, given_worldAdaptation_when_scaled_then_scotopicPartFollowsItsThresholdAndWeight) {
    struct Case {
        double logAdaptation;
        double logRodThreshold;
        double mesopicFactor;
    };
    const Case cases[] = {
        {-5.0, -2.86, 1.0},
        {-3.0, -2.735174190736708, 1.0},
        {-1.4814814814814814, -1.86, 0.6913580246913580},
        {-0.85, -1.245, 0.5},
        {0.0, -0.395, 0.24242424242424243},
        {1.0, 0.605, 0.0}};
    for ( const Case &testCase : cases ) {
        const double logAdaptation = testCase.logAdaptation;
        const double logRodThreshold = testCase.logRodThreshold;
        const double mesopicFactor = testCase.mesopicFactor;
        // 1. Arrange
        context.setMaximumDisplayLuminance(200.0);
        context.setRealWorldAdaptionLuminance(std::pow(10.0, logAdaptation));
        toneMap.init(context);
        const double radiance = 0.01;
        const double scotopicLuminance =
            0.062 * radiance * context.getColorSpace().getEfficacyInLumensPerWatt();

        // Action
        const ColorRgb luminance = toneMap.scaleForComputations(ColorRgb(radiance, 0.0, 0.0));

        // Assert
        const double expected = mesopicFactor * scotopicLuminance *
            std::pow(10.0, 2.0 - 1.255 - logRodThreshold);
        EXPECT_NEAR(luminance.getG(), expected, std::fabs(expected) * (1.0e-3) / 100.0);
        EXPECT_EQ(luminance.getB(), luminance.getG());
    }
}
