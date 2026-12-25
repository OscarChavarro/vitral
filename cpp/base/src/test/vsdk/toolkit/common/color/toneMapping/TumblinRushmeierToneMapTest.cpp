#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"

/**
The operator joins two observers back to back: the displayed luminance has to
give to the observer of the screen the brightness that the real world gives to
its own observer. The expected values come from that equality, with the
brightness of [TUMB1993] Equations (8a), (9) and (10) written here.
*/

const double LAMBERTS_PER_NIT = M_PI * 1.0e-4;

/// Logarithm of the brightness of a luminance (cd/m^2) for an adapted eye
static double logBrightness(double luminance, double adaptationLuminance)
{
    const double l = std::log10(adaptationLuminance * LAMBERTS_PER_NIT);
    const double alpha = 0.4 * l + 2.92;
    const double beta = -0.4 * l * l - 2.584 * l + 2.0208;
    return alpha * std::log10(luminance * LAMBERTS_PER_NIT) + beta;
}

class TumblinRushmeierToneMapTest : public ::testing::Test {
  protected:
    ToneMappingContext context = ToneMappingContext(1.0e-6);

    TumblinRushmeierToneMap toneMap;

    double efficacy;

    void SetUp() override
    {
        context.setRealWorldAdaptionLuminance(500.0);
        toneMap.init(context);
        efficacy = context.getColorSpace().getEfficacyInLumensPerWatt();
    }

    double displayAdaptation()
    {
        return context.getMaximumDisplayLuminance() / std::sqrt(context.getMaximumDisplayContrast());
    }
};

TEST_F(TumblinRushmeierToneMapTest, given_grayRadiance_when_scaleForComputations_then_bothObserversSeeTheSameBrightness) {
    for ( const double radiance : {0.1, 1.0, 5.0} ) {
        // 1. Arrange
        const double worldLuminance = efficacy * radiance;

        // Action
        const ColorRgb scaled =
            toneMap.scaleForComputations(ColorRgb(radiance, radiance, radiance));

        // Assert
        const double displayLuminance = efficacy * scaled.getG();
        EXPECT_NEAR(logBrightness(displayLuminance, displayAdaptation()), logBrightness(worldLuminance,
            context.getRealWorldAdaptionLuminance()), 1.0e-9);
    }
}

/**
[TUMB1993] Equation (15): the display input is L_d / L_dmax - 1 / C_max.
*/
TEST_F(TumblinRushmeierToneMapTest, given_grayRadiance_when_scaleForDisplay_then_bothObserversSeeTheSameBrightness) {
    // 1. Arrange
    const double radiance = 1.0;
    const double worldLuminance = M_PI * efficacy * radiance;

    // Action
    const ColorRgb display =
        toneMap.scaleForDisplay(ColorRgb(radiance, radiance, radiance));

    // Assert
    const double displayLuminance = context.getMaximumDisplayLuminance() *
        (display.getG() + 1.0 / context.getMaximumDisplayContrast());
    EXPECT_GT(display.getG(), 0);
    EXPECT_NEAR(logBrightness(displayLuminance, displayAdaptation()), logBrightness(worldLuminance,
        context.getRealWorldAdaptionLuminance()), 1.0e-9);
}

TEST_F(TumblinRushmeierToneMapTest, given_worldAdaptationEqualToTheDisplayOne_when_scaleForComputations_then_colorIsKept) {
    // 1. Arrange
    const ColorRgb color = ColorRgb(0.1, 0.2, 0.3);
    context.setRealWorldAdaptionLuminance(displayAdaptation());
    toneMap.init(context);

    // Action
    const ColorRgb scaled = toneMap.scaleForComputations(color);

    // Assert
    EXPECT_NEAR(scaled.distance(color), 0.0, 1.0e-12);
}

TEST_F(TumblinRushmeierToneMapTest, given_blackOrAlmostBlack_when_scaled_then_displayIsBlack) {
    // Action
    const ColorRgb blackForComputations = toneMap.scaleForComputations(ColorRgb());
    const ColorRgb blackForDisplay = toneMap.scaleForDisplay(ColorRgb());
    // Below the smallest luminance of the screen, L_dmax / C_max
    const ColorRgb darkForDisplay =
        toneMap.scaleForDisplay(ColorRgb(1.0e-6, 1.0e-6, 1.0e-6));

    // Assert
    EXPECT_EQ(blackForComputations, ColorRgb());
    EXPECT_EQ(blackForDisplay, ColorRgb());
    EXPECT_EQ(darkForDisplay, ColorRgb());
}
