#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/media/image/GrayAlphaImageUncompressed.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

// The images of any number of bytes by pixel, and the reductions that make the
// levels of a mipmap. The tests of `MipmapSizes` and `HalfFloatMipmaps` are
// here too, as each program of tests is large for DOS.

/// An image whose bytes in memory are the given ones
/// OWN (return): new object; the caller deletes it.
static Image *
createImage(int bytesPerPixel, int width, int height, const unsigned char *bytes)
{
    Image *image = ImageOperations::createImage(bytesPerPixel, width, height);
    memcpy(image->getRawImageDirectBuffer(), bytes, bytesPerPixel * width * height);
    return image;
}

static BOOLEAN
hasBytes(const Image *image, const unsigned char *bytes)
{
    return memcmp(image->getRawImageDirectBuffer(), bytes,
        image->getXSize() * image->getYSize() * image->getBytesPerPixel()) == 0 ? TRUE : FALSE;
}

TEST(ImageOperationsTest, given_eachNumberOfBytes_when_createImage_then_itsKindHasThatNumberAndZeros)
{
    const unsigned char zeros[24] = {0};
    for ( int bytesPerPixel = 1; bytesPerPixel <= 4; bytesPerPixel++ ) {
        // Action
        /// OWN: deleted here.
        Image *image = ImageOperations::createImage(bytesPerPixel, 3, 2);

        // Assert
        ASSERT_TRUE(image != NULL);
        EXPECT_EQ(3, image->getXSize());
        EXPECT_EQ(2, image->getYSize());
        EXPECT_EQ(bytesPerPixel, image->getBytesPerPixel());
        EXPECT_TRUE((image->isRawImageFromTop() ? 1 : 0) == (bytesPerPixel == 1 ? 1 : 0));
        EXPECT_TRUE(hasBytes(image, zeros));
        delete image;
    }
    EXPECT_TRUE(ImageOperations::createImage(0, 3, 2) == NULL);
    EXPECT_TRUE(ImageOperations::createImage(5, 3, 2) == NULL);
}

TEST(ImageOperationsTest, given_grayAndAlpha_when_pixelsArePut_then_memoryBeginsWithTheBottomRow)
{
    // 1. Arrange
    const unsigned char expected[] = {30, 40, 10, 20};
    GrayAlphaImageUncompressed image;
    image.init(1, 2);

    // Action
    image.putPixel(0, 0, 10, 20);
    image.putPixel(0, 1, 30, 40);
    RGBPixel pixel;
    image.getPixelRgb(0, 1, &pixel);

    // Assert
    EXPECT_TRUE(hasBytes(&image, expected));
    EXPECT_EQ(10, image.getGray(0, 0));
    EXPECT_EQ(20, image.getAlpha(0, 0));
    EXPECT_EQ(30, pixel.getR());
    EXPECT_EQ(30, pixel.getG());
    EXPECT_EQ(30, pixel.getB());
}

TEST(ImageOperationsTest, given_threeRows_when_reversed_then_theMiddleOneStays)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3, 4, 5, 6};
    const unsigned char expected[] = {5, 6, 3, 4, 1, 2};
    /// OWN: deleted at the end of the test.
    Image *image = createImage(2, 1, 3, bytes);

    // Action
    /// OWN: deleted at the end of the test.
    Image *reversed = ImageOperations::createReversed(*image);
    ImageOperations::reverseRows(*image);

    // Assert
    EXPECT_TRUE(hasBytes(reversed, expected));
    EXPECT_TRUE(hasBytes(image, expected));
    delete reversed;
    delete image;
}

TEST(ImageOperationsTest, given_meansWithFractions_when_halved_then_eachRoundingIsApplied)
{
    // 1. Arrange: sums of 6 and 7 in each channel
    const unsigned char bytes[] = {1, 1, 2, 2, 1, 2, 2, 2};
    const unsigned char expectedDown[] = {1, 1};
    const unsigned char expectedNearest[] = {2, 2};
    /// OWN: deleted at the end of the test.
    Image *image = createImage(2, 2, 2, bytes);

    // Action
    /// OWN: deleted at the end of the test.
    Image *down = ImageOperations::halve(*image, ImageOperations::DOWN);
    /// OWN: deleted at the end of the test.
    Image *nearest = ImageOperations::halve(*image, ImageOperations::NEAREST);

    // Assert
    EXPECT_TRUE(hasBytes(down, expectedDown));
    EXPECT_TRUE(hasBytes(nearest, expectedNearest));
    delete nearest;
    delete down;
    delete image;
}

TEST(ImageOperationsTest, given_sidesOfOneOrOdd_when_halved_then_theLastRowOrColumnIsNotUsed)
{
    // 1. Arrange
    const unsigned char rowBytes[] = {10, 20, 30, 50, 255};
    const unsigned char columnBytes[] = {10, 20, 255};
    const unsigned char expectedRow[] = {15, 40};
    const unsigned char expectedColumn[] = {15};
    /// OWN: deleted at the end of the test.
    Image *row = createImage(1, 5, 1, rowBytes);
    /// OWN: deleted at the end of the test.
    Image *column = createImage(1, 1, 3, columnBytes);

    // Action
    /// OWN: deleted at the end of the test.
    Image *smallerRow = ImageOperations::halve(*row, ImageOperations::NEAREST);
    /// OWN: deleted at the end of the test.
    Image *smallerColumn = ImageOperations::halve(*column, ImageOperations::NEAREST);

    // Assert
    EXPECT_EQ(2, smallerRow->getXSize());
    EXPECT_EQ(1, smallerRow->getYSize());
    EXPECT_TRUE(hasBytes(smallerRow, expectedRow));
    EXPECT_EQ(1, smallerColumn->getYSize());
    EXPECT_TRUE(hasBytes(smallerColumn, expectedColumn));
    delete smallerColumn;
    delete smallerRow;
    delete column;
    delete row;
}

TEST(ImageOperationsTest, given_rgba_when_flipped_then_eachDirectionIsReversedAlone)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3, 4, 5, 6, 7, 8};
    const unsigned char expectedAcross[] = {5, 6, 7, 8, 1, 2, 3, 4};
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *rgba = (RGBAImageUncompressed *)createImage(4, 2, 1, bytes);

    // Action
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *across = ImageOperations::flipHorizontally(*rgba);
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *over = ImageOperations::flipVertically(*rgba);

    // Assert
    EXPECT_TRUE(hasBytes(across, expectedAcross));
    EXPECT_TRUE(hasBytes(over, bytes));
    delete over;
    delete across;
    delete rgba;
}

TEST(MipmapSizesTest, given_sides_when_levelsAreCounted_then_theyEndInOnePixel)
{
    EXPECT_EQ(1, MipmapSizes::computeLevelCount(1, 1));
    EXPECT_EQ(9, MipmapSizes::computeLevelCount(256, 4));
    EXPECT_EQ(9, MipmapSizes::computeLevelCount(3, 300));
    EXPECT_EQ(75, MipmapSizes::computeSide(300, 2));
    EXPECT_EQ(1, MipmapSizes::computeSide(3, 5));
    EXPECT_TRUE(MipmapSizes::isPowerOfTwo(64));
    EXPECT_FALSE(MipmapSizes::isPowerOfTwo(96));
    EXPECT_FALSE(MipmapSizes::isPowerOfTwo(0));
}

TEST(HalfFloatMipmapsTest, given_allTheNumbers_when_decodedAndEncoded_then_theyAreTheSame)
{
    for ( long i = 0; i < 0x10000L; i++ ) {
        // The ones from 0x7c00 on are not finite numbers
        if ( (i & 0x7fffL) < 0x7c00L ) {
            EXPECT_EQ(i, (long)HalfFloatMipmaps::encode(HalfFloatMipmaps::decode((unsigned short)i)));
        }
    }
    EXPECT_FLOAT_EQ(1.0f, HalfFloatMipmaps::decode(HalfFloatMipmaps::ONE));
    EXPECT_FLOAT_EQ(-2.0f, HalfFloatMipmaps::decode((unsigned short)0xc000U));
    EXPECT_EQ(0x7bffL, (long)HalfFloatMipmaps::encode(65504.0f));
    EXPECT_EQ(0x7c00L, (long)HalfFloatMipmaps::encode(1.0e6f));
}

TEST(HalfFloatMipmapsTest, given_twoRowsOfValues_when_halved_then_thePixelIsTheirMean)
{
    // 1. Arrange
    RGBAImageHDRUncompressed image;
    image.allocate(3, 2);
    int y;
    for ( y = 0; y < 2; y++ ) {
        const unsigned short value = HalfFloatMipmaps::encode(y == 0 ? 1.0f : 2.0f);
        RGBAPixelHDR pixel;
        pixel.setR(value);
        pixel.setG(value);
        pixel.setB(value);
        pixel.setA(value);
        for ( int x = 0; x < 3; x++ ) {
            image.setPixel(x, y, pixel);
        }
    }

    // Action
    /// OWN: deleted at the end of the test.
    RGBAImageHDRUncompressed *half = HalfFloatMipmaps::createHalf(image);

    // Assert
    EXPECT_EQ(1, half->getXSize());
    EXPECT_EQ(1, half->getYSize());
    RGBAPixelHDR mean;
    half->getPixel(0, 0, &mean);
    EXPECT_FLOAT_EQ(1.5f, HalfFloatMipmaps::decode(mean.getR()));
    EXPECT_FLOAT_EQ(1.5f, HalfFloatMipmaps::decode(mean.getG()));
    EXPECT_FLOAT_EQ(1.5f, HalfFloatMipmaps::decode(mean.getB()));
    EXPECT_FLOAT_EQ(1.5f, HalfFloatMipmaps::decode(mean.getA()));
    delete half;
}

VITRAL_TEST_MAIN()
