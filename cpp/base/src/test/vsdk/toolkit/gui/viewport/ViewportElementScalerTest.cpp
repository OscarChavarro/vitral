#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Exercises the scale of the elements drawn over a viewport, which depends on
the resolution of the screen compared with a reference one.

C++ counterpart of Java's `ViewportElementScalerTest`.
*/

TEST(ViewportElementScalerTest, given_anUnknownResolution_when_scaling_then_theSizesAreKept)
{
    // 1. Arrange
    ViewportElementScaler scaler;

    // Action / Assert
    EXPECT_EQ(scaler.getScreenWidthInPixels(), 0);
    EXPECT_EQ(scaler.getScreenHeightInPixels(), 0);
    EXPECT_EQ(scaler.getReferenceWidthInPixels(), 1024);
    EXPECT_EQ(scaler.getReferenceHeightInPixels(), 768);
    EXPECT_NEAR(scaler.getScale(), 1.0, 0.0);
    EXPECT_NEAR(scaler.scaleLength(2.5), 2.5, 0.0);
    EXPECT_EQ(scaler.scaleSize(12), 12);
}

TEST(ViewportElementScalerTest, given_screenResolutions_when_scaling_then_theSmallestRatioIsRoundedToTheStep)
{
    // 1. Arrange
    ViewportElementScaler scaler;
    // {width, height, scale}: the ratios are taken from 1024 x 768
    const double cases[][3] = {
        {1024, 768, 1.0},
        {2048, 1536, 2.0},
        {2048, 768, 1.0},
        {1024, 1536, 1.0},
        {1920, 1080, 1.5},
        {3840, 2160, 2.75},
        {640, 480, 1.0},
        {10240, 7680, 4.0}
    };

    for ( int i = 0; i < 8; i++ ) {
        // Action
        scaler.setScreenResolution((int)cases[i][0], (int)cases[i][1]);

        // Assert
        EXPECT_NEAR(scaler.getScale(), cases[i][2], 1.0e-12) << cases[i][0];
        EXPECT_EQ(scaler.getScreenWidthInPixels(), (int)cases[i][0]);
        EXPECT_EQ(scaler.getScreenHeightInPixels(), (int)cases[i][1]);
    }
}

TEST(ViewportElementScalerTest, given_anotherReferenceStepAndMaximum_when_scaling_then_theyAreUsed)
{
    // 1. Arrange
    ViewportElementScaler scaler;

    scaler.setReferenceResolution(1000, 500);
    scaler.setScreenResolution(3400, 1700);

    // Action
    scaler.setScaleStep(1.0);
    double scaleWithUnitStep = scaler.getScale();
    scaler.setScaleStep(0.5);
    double scaleWithHalfStep = scaler.getScale();
    scaler.setMaximumScale(2.0);
    double limitedScale = scaler.getScale();

    // Assert
    EXPECT_NEAR(scaleWithUnitStep, 3.0, 1.0e-12);
    EXPECT_NEAR(scaleWithHalfStep, 3.5, 1.0e-12);
    EXPECT_NEAR(limitedScale, 2.0, 1.0e-12);
    EXPECT_NEAR(scaler.scaleLength(1.5), 3.0, 1.0e-12);
    EXPECT_EQ(scaler.scaleSize(7), 14);
    EXPECT_NEAR(scaler.getScaleStep(), 0.5, 0.0);
    EXPECT_NEAR(scaler.getMaximumScale(), 2.0, 0.0);
}

TEST(ViewportElementScalerTest, given_invalidParameters_when_set_then_theyAreIgnored)
{
    // 1. Arrange
    ViewportElementScaler scaler;

    // Action
    scaler.setReferenceResolution(0, 500);
    scaler.setReferenceResolution(500, -1);
    scaler.setScaleStep(0.0);
    scaler.setScaleStep(-0.25);
    scaler.setMaximumScale(0.5);

    // Assert
    EXPECT_EQ(scaler.getReferenceWidthInPixels(), 1024);
    EXPECT_EQ(scaler.getReferenceHeightInPixels(), 768);
    EXPECT_NEAR(scaler.getScaleStep(), 0.25, 0.0);
    EXPECT_NEAR(scaler.getMaximumScale(), 4.0, 0.0);
}

TEST(ViewportElementScalerTest, given_verySmallSizes_when_scaling_then_theyKeepAtLeastOnePixel)
{
    // 1. Arrange
    ViewportElementScaler scaler;

    scaler.setScreenResolution(1920, 1080);

    // Action / Assert
    EXPECT_EQ(scaler.scaleSize(0), 1);
    EXPECT_EQ(scaler.scaleSize(1), 2);
    EXPECT_EQ(scaler.scaleSize(3), 5);
}
