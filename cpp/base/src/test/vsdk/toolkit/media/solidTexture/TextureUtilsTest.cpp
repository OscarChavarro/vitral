#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"

TEST(TextureUtilsTest, FloorOfAnyNumberIsTheOneOfTheStandardLibrary) {
    // 1. Arrange
    const double values[] = {0.0, 0.25, 3.0, 3.75, -0.25, -7.5, -1.0, -2.0, 1.0e9};
    int i;

    for ( i = 0; i < 9; i++ ) {
        // Action
        const double result = TextureUtils::floorInline(values[i]);

        // Assert
        EXPECT_EQ(result, floor(values[i]));
    }
}


// Cases of `java/base/src/test/vsdk/toolkit/media/solidTexture/TextureUtilsTest.java`

TEST(TextureUtilsTest, given_number_when_floorAndAbsoluteValue_then_theyAreTheOnesOfMath) {
    for ( const double value : {0.0, 0.25, 3.0, 3.75, -0.25, -7.5, -1.0, -2.0, 1.0e9} ) {
        // Action / Assert
        EXPECT_EQ(TextureUtils::floorInline(value), std::floor(value));
        EXPECT_EQ(TextureUtils::fabsInline(value), std::fabs(value));
    }
}

TEST(TextureUtilsTest, given_palette_when_computeColor_then_itIsItsLinearInterpolation) {
    // 1. Arrange
    RGBAColorPalette palette;
    palette.addColor(0, 0, 1, 0);
    palette.addColor(1, 0, 0, 0.5);
    ColorRgba color(9, 9, 9, 9);

    // Action
    TextureUtils::computeColor(&color, &palette, 0.25);

    // Assert
    EXPECT_EQ(color.getR(), 0.25);
    EXPECT_EQ(color.getG(), 0.0);
    EXPECT_EQ(color.getB(), 0.75);
    EXPECT_EQ(color.getA(), 0.125);
}

TEST(TextureUtilsTest, given_numberOfWaves_when_initializeNoise_then_eachOneHasDirectionAndFrequency) {
    // 1. Arrange
    TextureUtils utils;

    // Action
    utils.initializeNoise(10);

    // Assert
    for ( int i = 0; i < 10; i++ ) {
        EXPECT_NEAR(utils.waveSources()[i].length(), 1.0, 1.0e-12);
        // The frequency is a random number from 0 to 1, plus 0.01
        EXPECT_GE(utils.waveFrequency()[i], 0.01);
        EXPECT_LE(utils.waveFrequency()[i], 1.01);
        for ( int j = 0; j < i; j++ ) {
            EXPECT_FALSE(utils.waveSources()[i] == utils.waveSources()[j]);
            EXPECT_NE(utils.waveFrequency()[i], utils.waveFrequency()[j]);
        }
    }
}

TEST(TextureUtilsTest, given_twoInstances_when_initializeNoise_then_theyHaveTheSameWaves) {
    // 1. Arrange
    TextureUtils first;
    TextureUtils second;

    // Action
    first.initializeNoise(4);
    second.initializeNoise(6);

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_TRUE(second.waveSources()[i] == first.waveSources()[i]);
        EXPECT_EQ(second.waveFrequency()[i], first.waveFrequency()[i]);
    }
}

TEST(TextureUtilsTest, given_statistics_when_noiseIsUsed_then_callsAreCountedThere) {
    // 1. Arrange
    SolidTextureStatistics first;
    SolidTextureStatistics second;
    TextureUtils utils;
    utils.initialize(&first);
    utils.initializeNoise(5);

    // Action
    utils.initialize(&second);
    // In C++ the tables are built by the caller, not by the first evaluation
    utils.getProceduralNoise().initialize();
    utils.getProceduralNoise().noise(1, 2, 3);

    // Assert
    EXPECT_EQ(first.getCallsToDNoise(), 5L);
    EXPECT_EQ(first.getCallsToNoise(), 0L);
    EXPECT_EQ(second.getCallsToNoise(), 1L);
}

TEST(TextureUtilsTest, given_noNoise_when_getProceduralNoise_then_itIsCreatedOnce) {
    // 1. Arrange
    TextureUtils utils;

    // Action
    const ProceduralNoise *noise = &utils.getProceduralNoise();

    // Assert
    EXPECT_EQ(noise, &utils.getProceduralNoise());
}
