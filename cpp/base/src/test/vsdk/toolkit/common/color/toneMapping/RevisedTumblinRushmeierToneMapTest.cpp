#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Properties of [TUMB1999b] Equation (17),
L_d = m(L_wa) L_da (L_w / L_wa)^(gamma_w / gamma_d).
*/

class RevisedTumblinRushmeierToneMapTest : public ::testing::Test {
  protected:
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    RevisedTumblinRushmeierToneMap toneMap = RevisedTumblinRushmeierToneMap();

    double displayAdaptation()
    {
        return context.getMaximumDisplayLuminance() / std::sqrt(context.getMaximumDisplayContrast());
    }

    ColorRgb grayOfLuminance(double luminance)
    {
        const double radiance = luminance / context.getColorSpace().getEfficacyInLumensPerWatt();
        return ColorRgb(radiance, radiance, radiance);
    }
};

/**
With both observers in the same state of adaptation m = 1 and both
gammas are equal: luminances are not changed.
*/
TEST_F(RevisedTumblinRushmeierToneMapTest, given_worldAdaptationEqualToTheDisplayOne_when_scaled_then_luminanceIsKept) {
    for ( const double luminance : {1.0, 14.0, 90.0} ) {
        // 1. Arrange
        context.setRealWorldAdaptionLuminance(displayAdaptation());
        toneMap.init(context);
        const ColorRgb color = grayOfLuminance(luminance);

        // Action
        const double computed = toneMap.scaleForComputations(color).getG() *
            context.getColorSpace().getEfficacyInLumensPerWatt();
        // scaleForDisplay takes PI times the luminance as that of the world
        const double displayed = toneMap.scaleForDisplay(color.multiply(1.0 / M_PI)).getG() *
            context.getMaximumDisplayLuminance();

        // Assert
        EXPECT_NEAR(computed, luminance, std::fabs(luminance) * (0.001) / 100.0);
        EXPECT_NEAR(displayed, luminance, std::fabs(luminance) * (0.001) / 100.0);
    }
}

/**
Equation (18): gamma(L_a) = 1.855 + 0.4 log10(L_a), and 2.655 above
100 cd/m^2.
*/
TEST_F(RevisedTumblinRushmeierToneMapTest, given_luminanceRatio_when_scaled_then_itIsRaisedToTheRatioOfGammas) {
    for ( const double worldAdaptation : {1.0, 100.0, 5000.0} ) {
        // 1. Arrange
        context.setRealWorldAdaptionLuminance(worldAdaptation);
        toneMap.init(context);
        const double worldGamma =
            worldAdaptation > 100.0 ? 2.655 : 1.855 + 0.4 * std::log10(worldAdaptation);
        const double displayGamma = 1.855 + 0.4 * std::log10(displayAdaptation());

        // Action
        const double ratio = toneMap.scaleForComputations(grayOfLuminance(30.0)).getG() /
            toneMap.scaleForComputations(grayOfLuminance(10.0)).getG();

        // Assert
        EXPECT_NEAR(ratio, std::pow(3.0, worldGamma / displayGamma), 1.0e-4);
    }
}

TEST_F(RevisedTumblinRushmeierToneMapTest, given_black_when_scaled_then_resultIsBlack) {
    // 1. Arrange
    toneMap.init(context);

    // Action
    const ColorRgb computed = toneMap.scaleForComputations(ColorRgb());
    const ColorRgb displayed = toneMap.scaleForDisplay(ColorRgb());

    // Assert
    EXPECT_EQ(computed, ColorRgb());
    EXPECT_EQ(displayed, ColorRgb());
}
