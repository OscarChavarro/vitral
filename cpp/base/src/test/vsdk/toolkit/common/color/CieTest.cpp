#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/Cie.h"

/**
Java-side coverage of `Cie` (the C++ port has no dedicated test for it),
checking the properties of [WARD1996] Sec. 6.1.2 and [MART1991] that the
C++ implementation documents: both transforms are inverse of each other,
RGB white maps to the white point chromaticity with Y = 1, and the gray
factors are the classic 0.299 / 0.587 / 0.114 only for the NTSC primaries
with the Illuminant C white point.
*/

const double EPS = 1e-9;

TEST(CieTest, given_defaultPrimaries_when_constructed_then_nominalCrtPrimariesAreKept) {
    // Action
    Cie cie = Cie();

    // Assert
    EXPECT_EQ(cie.getRedX(), 0.640);
    EXPECT_EQ(cie.getRedY(), 0.330);
    EXPECT_EQ(cie.getGreenX(), 0.290);
    EXPECT_EQ(cie.getGreenY(), 0.600);
    EXPECT_EQ(cie.getBlueX(), 0.150);
    EXPECT_EQ(cie.getBlueY(), 0.060);
    EXPECT_EQ(cie.getWhiteX(), 0.3333333333);
    EXPECT_EQ(cie.getWhiteY(), 0.3333333333);
    EXPECT_EQ(cie.getEfficacyInLumensPerWatt(), 183.07);
}

TEST(CieTest, given_rgb_when_transformedToXyzAndBack_then_isRecovered) {
    // 1. Arrange
    Cie cie = Cie();
    const double rgb[] = {0.2, 0.7, 0.4};
    double xyz[3] = {};
    double back[3] = {};

    // Action
    cie.transformColorFromRGB2XYZ(rgb, xyz);
    cie.transformColorFromXYZ2RGB(xyz, back);
    double spectrumGray = cie.spectrumGray(0.2, 0.7, 0.4);

    // Assert
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(back[i], rgb[i], EPS);
    }
    // The Y of the color is its gray value
    EXPECT_NEAR(xyz[1], spectrumGray, EPS);
}

TEST(CieTest, given_white_when_transformed_then_hasWhitePointChromaticityAndUnitLuminance) {
    // 1. Arrange
    Cie cie = Cie(0.670, 0.330, 0.210, 0.710, 0.140, 0.080,
        0.3101, 0.3162);
    const double white[] = {1.0, 1.0, 1.0};
    double xyz[3] = {};

    // Action
    cie.transformColorFromRGB2XYZ(white, xyz);
    double sum = xyz[0] + xyz[1] + xyz[2];
    double spectrumGray = cie.spectrumGray(1.0, 1.0, 1.0);
    double spectrumLuminance = cie.spectrumLuminance(1.0, 1.0, 1.0);

    // Assert
    EXPECT_NEAR(xyz[1], 1.0, EPS);
    EXPECT_NEAR(xyz[0] / sum, 0.3101, EPS);
    EXPECT_NEAR(xyz[1] / sum, 0.3162, EPS);
    EXPECT_NEAR(spectrumGray, 1.0, EPS);
    EXPECT_NEAR(spectrumLuminance, 183.07, 1e-7);
}

TEST(CieTest, given_ntscPrimariesWithIlluminantC_when_grayFactorsComputed_then_areTheClassicWeights) {
    // 1. Arrange
    Cie ntsc = Cie(0.670, 0.330, 0.210, 0.710, 0.140, 0.080,
        0.3101, 0.3162);

    // Action
    double firstSpectrumGray = ntsc.spectrumGray(1, 0, 0);
    double secondSpectrumGray = ntsc.spectrumGray(0, 1, 0);
    double thirdSpectrumGray = ntsc.spectrumGray(0, 0, 1);

    // Assert
    EXPECT_NEAR(firstSpectrumGray, 0.299, 1e-3);
    EXPECT_NEAR(secondSpectrumGray, 0.587, 1e-3);
    EXPECT_NEAR(thirdSpectrumGray, 0.114, 1e-3);
}
