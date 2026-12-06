#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/stereo/StereoChannel.h"

TEST(StereoChannelTest, given_channels_when_swappedOrNot_then_eyeFollows)
{
    // 1. Arrange
    BOOLEAN swapped = TRUE;

    // Action
    BOOLEAN leftOfLeft = StereoChannel::isLeftEye(TRUE, !swapped);
    BOOLEAN leftOfSwappedLeft = StereoChannel::isLeftEye(TRUE, swapped);
    BOOLEAN leftOfSwappedRight = StereoChannel::isLeftEye(FALSE, swapped);

    // Assert
    EXPECT_TRUE(leftOfLeft);
    EXPECT_FALSE(leftOfSwappedLeft);
    EXPECT_TRUE(leftOfSwappedRight);
}

TEST(StereoChannelTest, given_viewport_when_sideBySideComputed_then_halvesForEachEye)
{
    // 1. Arrange
    int viewport[4] = { 10, 20, 301, 200 };
    int left[4];
    int right[4];

    // Action
    StereoChannel::calculateSideBySideViewport(viewport, TRUE, left);
    StereoChannel::calculateSideBySideViewport(viewport, FALSE, right);

    // Assert
    int expectedLeft[4] = { 10, 20, 150, 200 };
    int expectedRight[4] = { 160, 20, 150, 200 };
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(left[i], expectedLeft[i]);
        EXPECT_EQ(right[i], expectedRight[i]);
    }
}

TEST(StereoChannelTest, given_oddHeight_when_interlaceRowsComputed_then_everyOtherRowFromZero)
{
    // 1. Arrange
    int height = 5;

    // Action
    ArrayList<int> rows = StereoChannel::calculateInterlaceMarkedRows(
        height);

    // Assert
    ASSERT_EQ(rows.size(), 3);
    EXPECT_EQ(rows.get(0), 0);
    EXPECT_EQ(rows.get(1), 2);
    EXPECT_EQ(rows.get(2), 4);
    EXPECT_EQ(StereoChannel::calculateInterlaceMarkedRows(0).size(), 0);
    EXPECT_TRUE(StereoChannel::isDrawnOnMarkedRows(FALSE));
    EXPECT_FALSE(StereoChannel::isDrawnOnMarkedRows(TRUE));
}

VITRAL_TEST_MAIN()
