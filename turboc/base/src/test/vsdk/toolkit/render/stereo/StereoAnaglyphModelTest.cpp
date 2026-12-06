#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/render/stereo/StereoAnaglyphModel.h"

TEST(StereoAnaglyphModelTest, given_defaultModel_when_queried_then_redLeftBlueRightBlended)
{
    // 1. Arrange
    StereoAnaglyphModel model;

    // Action
    ColorRgb leftBlend = model.calculateBlendColor(TRUE);

    // Assert
    EXPECT_TRUE(model.isColorBlendMethod());
    EXPECT_EQ(model.getEyeColor(TRUE).distance(
        StereoAnaglyphModel::DEFAULT_LEFT_COLOR), 0.0);
    EXPECT_EQ(model.getEyeColor(FALSE).distance(
        StereoAnaglyphModel::DEFAULT_RIGHT_COLOR), 0.0);
    EXPECT_NEAR(leftBlend.r(), 0, 1e-12);
    EXPECT_NEAR(leftBlend.g(), 1, 1e-12);
    EXPECT_NEAR(leftBlend.b(), 1, 1e-12);
}

TEST(StereoAnaglyphModelTest, given_maskMethod_when_masksComputed_then_channelsAboveOneHalf)
{
    // 1. Arrange
    StereoAnaglyphModel model;
    model.setBlendingMethod(FALSE, ColorRgb(0.9, 0.5, 0.1),
        ColorRgb(0.2, 0.6, 0.7));
    BOOLEAN left[3];
    BOOLEAN right[3];

    // Action
    model.calculateColorMask(TRUE, left);
    model.calculateColorMask(FALSE, right);

    // Assert
    EXPECT_FALSE(model.isColorBlendMethod());
    EXPECT_TRUE(left[0]);
    EXPECT_FALSE(left[1]);
    EXPECT_FALSE(left[2]);
    EXPECT_FALSE(right[0]);
    EXPECT_TRUE(right[1]);
    EXPECT_TRUE(right[2]);
}

VITRAL_TEST_MAIN()
