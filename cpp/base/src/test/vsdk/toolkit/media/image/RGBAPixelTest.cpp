#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

TEST(RGBAPixelTest, given_components_when_set_then_theyAreReadAndWrittenAsUnsigned) {
    // 1. Arrange
    RGBAPixel pixel;

    // Action
    pixel.setR((char)1);
    pixel.setG((char)128);
    pixel.setB((char)255);
    pixel.setA((char)200);

    // Assert
    EXPECT_EQ(text(pixel), "<1, 128, 255 / (200)>");
    EXPECT_EQ((unsigned char)pixel.getR(), 1);
    EXPECT_EQ((unsigned char)pixel.getG(), 128);
    EXPECT_EQ((unsigned char)pixel.getB(), 255);
    EXPECT_EQ((unsigned char)pixel.getA(), 200);
}
