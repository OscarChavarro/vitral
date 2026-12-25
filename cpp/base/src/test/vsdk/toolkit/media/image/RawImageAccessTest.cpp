#include <algorithm>
#include <memory>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

/**
Exercises the raw pixel access of uncompressed images, whose memory order goes
from the bottom row to the top one, while pixel coordinates start on the top row.
*/

static char TWO_ROWS_RGBA[] = {
    1, 2, 3, 4,    // Bottom row
    5, 6, 7, 8     // Top row
};

static char TWO_ROWS_RGB[] = {
    1, 2, 3,       // Bottom row
    5, 6, 7        // Top row
};

template <class I>
static std::vector<char> rawBytes(const I &image, int size)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    return std::vector<char>(raw.get(), raw.get() + size);
}

TEST(RawImageAccessTest, given_rawRgbaPixels_when_set_then_theFirstRowIsTheBottomOne) {
    // 1. Arrange
    RGBAImageUncompressed image;

    // Action
    image.setRawImage(1, 2, TWO_ROWS_RGBA);

    // Assert
    EXPECT_EQ(image.getXSize(), 1);
    EXPECT_EQ(image.getYSize(), 2);
    EXPECT_EQ(take(image.getPixel(0, 0)).getR(), 5);
    EXPECT_EQ(take(image.getPixel(0, 1)).getR(), 1);
}

TEST(RawImageAccessTest, given_rgbaImage_when_rawImageIsAsked_then_getsAnIndependentCopy) {
    // 1. Arrange
    RGBAImageUncompressed image;
    image.setRawImage(1, 2, TWO_ROWS_RGBA);

    // Action
    const std::unique_ptr<char[]> copy(image.getRawImage());
    copy[0] = 99;

    // Assert
    EXPECT_EQ(rawBytes(image, 8), std::vector<char>(TWO_ROWS_RGBA, TWO_ROWS_RGBA + 8));
}

TEST(RawImageAccessTest, given_rawRgbPixels_when_set_then_theFirstRowIsTheBottomOne) {
    // 1. Arrange
    RGBImageUncompressed image;

    // Action
    image.setRawImage(1, 2, TWO_ROWS_RGB);

    // Assert
    EXPECT_EQ(take(image.getPixel(0, 0)).getR(), 5);
    EXPECT_EQ(take(image.getPixel(0, 1)).getR(), 1);
    EXPECT_EQ(rawBytes(image, 6), std::vector<char>(TWO_ROWS_RGB, TWO_ROWS_RGB + 6));
    EXPECT_TRUE(std::equal(TWO_ROWS_RGB, TWO_ROWS_RGB + 6, image.getRawImageDirectBuffer()));
}

/// The images have no data: there is nothing to copy
TEST(RawImageAccessTest, given_noRawPixels_when_set_then_thereIsNoData) {
    // 1. Arrange
    RGBAImageUncompressed withAlpha;
    RGBImageUncompressed opaque;
    withAlpha.setRawImage(1, 2, TWO_ROWS_RGBA);
    opaque.setRawImage(1, 2, TWO_ROWS_RGB);

    // Action
    withAlpha.setRawImage(1, 2, nullptr);
    opaque.setRawImage(1, 2, nullptr);

    // Assert
    EXPECT_EQ(withAlpha.getRawImage(), nullptr);
    EXPECT_EQ(opaque.getRawImage(), nullptr);
    EXPECT_EQ(opaque.getRawImageDirectBuffer(), nullptr);
}

TEST(RawImageAccessTest, given_rawIndices_when_set_then_theyAreCopied) {
    // 1. Arrange
    char indices[] = {1, 2, 3, 4, 5, 6};
    IndexedColorImageUncompressed image;
    const std::unique_ptr<char[]> before(image.getRawImage());

    // Action
    image.setRawImage(3, 2, indices);
    indices[4] = 0;
    const std::unique_ptr<char[]> raw(image.getRawImage());

    // Assert
    EXPECT_EQ(before.get(), nullptr);
    EXPECT_EQ(image.getXSize(), 3);
    EXPECT_EQ(image.getYSize(), 2);
    EXPECT_EQ(image.getPixel(1, 1), 5);
    EXPECT_EQ(std::vector<char>(raw.get(), raw.get() + 6), std::vector<char>({1, 2, 3, 4, 5, 6}));

    // Action
    image.setRawImage(3, 2, nullptr);

    // Assert
    EXPECT_EQ(image.getRawImage(), nullptr);
}
