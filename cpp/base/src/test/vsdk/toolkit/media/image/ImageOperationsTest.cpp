#include <memory>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/image/GrayAlphaImageUncompressed.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

/**
The images of any number of bytes by pixel, and the reductions that make the
levels of a mipmap.
*/

/// An image whose bytes in memory are the given ones
static std::unique_ptr<Image> createImage(int bytesPerPixel, int width, int height, const std::vector<int> &bytes)
{
    std::unique_ptr<Image> image(ImageOperations::createImage(bytesPerPixel, width, height));
    for ( size_t i = 0; i < bytes.size(); i++ ) {
        image->getRawImageDirectBuffer()[i] = static_cast<char>(bytes[i]);
    }
    return image;
}

static std::vector<int> bytesOf(const Image &image)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(image.getRawImageDirectBuffer());
    return std::vector<int>(bytes, bytes + image.getXSize() * image.getYSize() * image.getBytesPerPixel());
}

TEST(ImageOperationsTest, given_eachNumberOfBytes_when_createImage_then_itsKindHasThatNumberAndZeros) {
    for ( int bytesPerPixel = 1; bytesPerPixel <= 4; bytesPerPixel++ ) {
        // Action
        const std::unique_ptr<Image> image(ImageOperations::createImage(bytesPerPixel, 3, 2));

        // Assert
        ASSERT_NE(nullptr, image);
        EXPECT_EQ(3, image->getXSize());
        EXPECT_EQ(2, image->getYSize());
        EXPECT_EQ(bytesPerPixel, image->getBytesPerPixel());
        EXPECT_EQ(bytesPerPixel == 1, image->isRawImageFromTop());
        EXPECT_EQ(std::vector<int>(static_cast<size_t>(6 * bytesPerPixel), 0), bytesOf(*image));
    }
    EXPECT_EQ(nullptr, ImageOperations::createImage(0, 3, 2));
    EXPECT_EQ(nullptr, ImageOperations::createImage(5, 3, 2));
}

TEST(ImageOperationsTest, given_grayAndAlpha_when_pixelsArePut_then_memoryBeginsWithTheBottomRow) {
    // Arrange
    GrayAlphaImageUncompressed image;
    image.init(1, 2);

    // Action
    image.putPixel(0, 0, 10, 20);
    image.putPixel(0, 1, 30, 40);
    RGBPixel pixel;
    image.getPixelRgb(0, 1, &pixel);

    // Assert
    EXPECT_EQ((std::vector<int>{30, 40, 10, 20}), bytesOf(image));
    EXPECT_EQ(10, image.getGray(0, 0));
    EXPECT_EQ(20, image.getAlpha(0, 0));
    EXPECT_EQ(30, pixel.getR());
    EXPECT_EQ(30, pixel.getG());
    EXPECT_EQ(30, pixel.getB());
}

TEST(ImageOperationsTest, given_threeRows_when_reversed_then_theMiddleOneStays) {
    // Arrange
    const std::unique_ptr<Image> image = createImage(2, 1, 3, {1, 2, 3, 4, 5, 6});

    // Action
    const std::unique_ptr<Image> reversed(ImageOperations::createReversed(*image));
    ImageOperations::reverseRows(*image);

    // Assert
    EXPECT_EQ((std::vector<int>{5, 6, 3, 4, 1, 2}), bytesOf(*reversed));
    EXPECT_EQ(bytesOf(*reversed), bytesOf(*image));
}

TEST(ImageOperationsTest, given_meansWithFractions_when_halved_then_eachRoundingIsApplied) {
    // Arrange: sums of 6 and 7 in each channel
    const std::unique_ptr<Image> image = createImage(2, 2, 2, {1, 1, 2, 2, 1, 2, 2, 2});

    // Action
    const std::unique_ptr<Image> down(ImageOperations::halve(*image, ImageOperations::Rounding::DOWN));
    const std::unique_ptr<Image> nearest(ImageOperations::halve(*image, ImageOperations::Rounding::NEAREST));

    // Assert
    EXPECT_EQ((std::vector<int>{1, 1}), bytesOf(*down));
    EXPECT_EQ((std::vector<int>{2, 2}), bytesOf(*nearest));
}

TEST(ImageOperationsTest, given_sidesOfOneOrOdd_when_halved_then_theLastRowOrColumnIsNotUsed) {
    // Arrange
    const std::unique_ptr<Image> row = createImage(1, 5, 1, {10, 20, 30, 50, 255});
    const std::unique_ptr<Image> column = createImage(1, 1, 3, {10, 20, 255});

    // Action
    const std::unique_ptr<Image> smallerRow(ImageOperations::halve(*row, ImageOperations::Rounding::NEAREST));
    const std::unique_ptr<Image> smallerColumn(ImageOperations::halve(*column, ImageOperations::Rounding::NEAREST));

    // Assert
    EXPECT_EQ((std::vector<int>{15, 40}), bytesOf(*smallerRow));
    EXPECT_EQ(1, smallerRow->getYSize());
    EXPECT_EQ((std::vector<int>{15}), bytesOf(*smallerColumn));
}

TEST(ImageOperationsTest, given_rgba_when_flipped_then_eachDirectionIsReversedAlone) {
    // Arrange
    const std::unique_ptr<Image> image = createImage(4, 2, 1, {1, 2, 3, 4, 5, 6, 7, 8});
    const RGBAImageUncompressed &rgba = dynamic_cast<const RGBAImageUncompressed &>(*image);

    // Action
    const std::unique_ptr<RGBAImageUncompressed> across(ImageOperations::flipHorizontally(rgba));
    const std::unique_ptr<RGBAImageUncompressed> over(ImageOperations::flipVertically(rgba));

    // Assert
    EXPECT_EQ((std::vector<int>{5, 6, 7, 8, 1, 2, 3, 4}), bytesOf(*across));
    EXPECT_EQ(bytesOf(*image), bytesOf(*over));
}

TEST(MipmapSizesTest, given_sides_when_levelsAreCounted_then_theyEndInOnePixel) {
    EXPECT_EQ(1, MipmapSizes::computeLevelCount(1, 1));
    EXPECT_EQ(9, MipmapSizes::computeLevelCount(256, 4));
    EXPECT_EQ(9, MipmapSizes::computeLevelCount(3, 300));
    EXPECT_EQ(75, MipmapSizes::computeSide(300, 2));
    EXPECT_EQ(1, MipmapSizes::computeSide(3, 5));
    EXPECT_TRUE(MipmapSizes::isPowerOfTwo(64));
    EXPECT_FALSE(MipmapSizes::isPowerOfTwo(96));
    EXPECT_FALSE(MipmapSizes::isPowerOfTwo(0));
}

TEST(HalfFloatMipmapsTest, given_allTheNumbers_when_decodedAndEncoded_then_theyAreTheSame) {
    for ( unsigned int i = 0; i < 0x10000u; i++ ) {
        // The ones from 0x7c00 on are not finite numbers
        if ( (i & 0x7fffu) < 0x7c00u ) {
            const unsigned short bits = static_cast<unsigned short>(i);
            ASSERT_EQ(bits, HalfFloatMipmaps::encode(HalfFloatMipmaps::decode(bits))) << i;
        }
    }
    EXPECT_FLOAT_EQ(1.0f, HalfFloatMipmaps::decode(HalfFloatMipmaps::ONE));
    EXPECT_FLOAT_EQ(-2.0f, HalfFloatMipmaps::decode(0xc000));
    EXPECT_EQ(0x7bff, HalfFloatMipmaps::encode(65504.0f));
    EXPECT_EQ(0x7c00, HalfFloatMipmaps::encode(1.0e6f));
}

TEST(HalfFloatMipmapsTest, given_twoRowsOfValues_when_halved_then_thePixelIsTheirMean) {
    // Arrange
    RGBAImageHDRUncompressed image;
    image.allocate(3, 2);
    for ( int i = 0; i < 24; i++ ) {
        image.getRawImageDirectBuffer()[i] = HalfFloatMipmaps::encode(i < 12 ? 1.0f : 2.0f);
    }

    // Action
    const std::unique_ptr<RGBAImageHDRUncompressed> half(HalfFloatMipmaps::createHalf(image));

    // Assert
    ASSERT_EQ(1, half->getXSize());
    ASSERT_EQ(1, half->getYSize());
    for ( int i = 0; i < RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL; i++ ) {
        EXPECT_FLOAT_EQ(1.5f, HalfFloatMipmaps::decode(half->getRawImageDirectBuffer()[i]));
    }
}
