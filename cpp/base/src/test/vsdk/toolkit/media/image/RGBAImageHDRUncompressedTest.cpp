#include <gtest/gtest.h>
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"

static RGBAPixelHDR pixel(int r, int g, int b, int a)
{
    RGBAPixelHDR pixel((unsigned short)r, (unsigned short)g, (unsigned short)b, (unsigned short)a);
    return pixel;
}

TEST(RGBAImageHDRUncompressedTest, given_16BitPixels_when_stored_then_theirFullRangeIsKept) {
    // 1. Arrange
    RGBAImageHDRUncompressed image;
    image.allocate(3, 2);
    RGBAPixelHDR written = pixel(65535, 32768, 256, 1);

    // Action
    image.setPixel(2, 1, written);
    written.setR(0);

    // Assert
    EXPECT_EQ(image.getXSize(), 3);
    EXPECT_EQ(image.getYSize(), 2);
    for ( int y = 0; y < 2; y++ ) {
        for ( int x = 0; x < 3; x++ ) {
            RGBAPixelHDR read = pixel(7, 7, 7, 7);
            image.getPixel(x, y, &read);
            const RGBAPixelHDR expected = x == 2 && y == 1 ? pixel(65535, 32768, 256, 1) : pixel(0, 0, 0, 0);
            EXPECT_EQ(read.getR(), expected.getR());
            EXPECT_EQ(read.getG(), expected.getG());
            EXPECT_EQ(read.getB(), expected.getB());
            EXPECT_EQ(read.getA(), expected.getA());
        }
    }
}
