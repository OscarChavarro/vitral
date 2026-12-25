#include <gtest/gtest.h>
#include "vsdk/toolkit/media/image/IndexedColorImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"

TEST(IndexedColorImageHDRUncompressedTest, given_allocatedImage_when_indicesAreStored_then_theyAreUnsignedBytes) {
    // 1. Arrange
    IndexedColorImageHDRUncompressed image;
    image.allocate(3, 2);

    // Action
    image.setPixel(2, 0, 255);
    image.setPixel(0, 1, 128);

    // Assert
    EXPECT_EQ(image.getXSize(), 3);
    EXPECT_EQ(image.getYSize(), 2);
    EXPECT_EQ(image.getPixel(2, 0), 255);
    EXPECT_EQ(image.getPixel(0, 1), 128);
    EXPECT_EQ(image.getPixel(1, 1), 0);
}

TEST(IndexedColorImageHDRUncompressedTest, given_colorMap_when_set_then_itIsIndependentOfThePixels) {
    // 1. Arrange
    IndexedColorImageHDRUncompressed image;
    // The image deletes it
    RGBAPixelHDR *colors = new RGBAPixelHDR[2];

    // Action
    image.setXSize(5);
    image.setYSize(4);
    image.setColorTable(colors);
    image.setColorMapSize(2);

    // Assert
    EXPECT_EQ(image.getXSize() * image.getYSize(), 20);
    EXPECT_EQ(image.getColorTable(), colors);
    EXPECT_EQ(image.getColorMapSize(), 2);
}
