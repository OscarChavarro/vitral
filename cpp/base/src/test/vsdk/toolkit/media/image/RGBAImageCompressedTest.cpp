#include <cstring>
#include <memory>
#include <string>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

/*
C++ counterpart of the decompression tests of Java's
`RGBAImageCompressedTest`. Java's null result is an empty list.
*/
namespace {

const char BLOCK[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

void dxt1Block(int c0, int c1, int firstRow, int secondRow, char out[8])
{
    out[0] = (char)(c0 & 0xFF);
    out[1] = (char)(c0 >> 8);
    out[2] = (char)(c1 & 0xFF);
    out[3] = (char)(c1 >> 8);
    out[4] = (char)firstRow;
    out[5] = (char)secondRow;
    out[6] = 0;
    out[7] = 0;
}

void expectPixel(const java::ArrayList<unsigned char>& rgba, int i, int r,
                 int g, int b, int a)
{
    EXPECT_EQ(rgba.get(4 * i), r) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 1), g) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 2), b) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 3), a) << "pixel " << i;
}

void initWithBlock(RGBAImageCompressed &image, int width, int height)
{
    char block[8];
    std::memcpy(block, BLOCK, 8);
    image.setRawImage(width, height, RGBAImageCompressed::COMPRESSION_DXT1, block, 8);
}

/// The copy that the image gives has the bytes of `BLOCK`
void expectBlock(const RGBAImageCompressed &image)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    ASSERT_NE(raw.get(), nullptr);
    EXPECT_EQ(std::string(raw.get(), 8), std::string(BLOCK, 8));
}

}

TEST(RGBAImageCompressedTest, given_opaqueDxt1Block_when_decompressed_then_fourColorsInterpolatedInThirds)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    // Indexes of the first four pixels: 0, 1, 2, 3
    dxt1Block(0xF800, 0x001F, 0xE4, 0, block);
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT1, block,
        8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    expectPixel(rgba, 0, 255, 0, 0, 255);
    expectPixel(rgba, 1, 0, 0, 255, 255);
    expectPixel(rgba, 2, 170, 0, 85, 255);
    expectPixel(rgba, 3, 85, 0, 170, 255);
    expectPixel(rgba, 15, 255, 0, 0, 255);
}

TEST(RGBAImageCompressedTest, given_dxt1BlockWithTransparency_when_decompressed_then_halfwayAndTransparentBlack)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    dxt1Block(0x001F, 0xF800, 0x04, 0x0E, block);
    image.initCompressed(2, 2, RGBAImageCompressed::COMPRESSION_DXT1, block,
        8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    // A 2 x 2 image takes the upper left pixels of the block
    ASSERT_EQ(rgba.size(), 2 * 2 * 4);
    expectPixel(rgba, 0, 0, 0, 255, 255);
    expectPixel(rgba, 1, 255, 0, 0, 255);
    expectPixel(rgba, 2, 127, 0, 127, 255);
    expectPixel(rgba, 3, 0, 0, 0, 0);
}

TEST(RGBAImageCompressedTest, given_dxt3Block_when_decompressed_then_explicitFourBitAlpha)
{
    // 1. Arrange
    char block[16] = { 0 };
    block[0] = 0x0F;
    dxt1Block(0xF800, 0x001F, 0, 0, block + 8);
    RGBAImageCompressed image;
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT3, block,
        16);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    expectPixel(rgba, 0, 255, 0, 0, 255);
    expectPixel(rgba, 1, 255, 0, 0, 0);
}

TEST(RGBAImageCompressedTest, given_dxt5Block_when_decompressed_then_interpolatedAlpha)
{
    // 1. Arrange
    char block[16] = { 0 };
    block[0] = (char)200;
    block[1] = 100;
    // Alpha indexes of the first two pixels: 1, 2
    block[2] = 0x11;
    dxt1Block(0xF800, 0x001F, 0, 0, block + 8);
    RGBAImageCompressed image;
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT5, block,
        16);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    EXPECT_EQ(rgba.get(0 * 4 + 3), 100);
    EXPECT_EQ(rgba.get(1 * 4 + 3), (6 * 200 + 100) / 7);
    EXPECT_EQ(rgba.get(2 * 4 + 3), 200);
}

TEST(RGBAImageCompressedTest, given_unknownFormat_when_decompressed_then_isNull)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    std::memcpy(block, BLOCK, 8);
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_UNKNOWN,
        block, 8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    EXPECT_EQ(rgba.size(), 0);
}

/**
S3TC formats: blocks of 4 x 4 pixels, of 8 bytes in DXT1 and 16 bytes in
DXT3 and DXT5; incomplete blocks are stored complete.
*/
TEST(RGBAImageCompressedTest, given_sizeAndFormat_when_calculateTopLevelDataSize_then_blocksAreCounted)
{
    struct Case {
        int width;
        int height;
        int format;
        int expected;
    };
    const Case cases[] = {
        {256, 256, 1, 32768},
        {256, 256, 3, 65536},
        {256, 256, 5, 65536},
        {1, 1, 1, 8},
        {4, 4, 5, 16},
        {5, 4, 1, 16},
        {5, 9, 3, 96},
        {16, 16, 0, 0}};
    for ( const Case &testCase : cases ) {
        // 1. Arrange
        // The method is private in C++: its result is the size of the data kept
        std::string data(testCase.expected, 'x');
        RGBAImageCompressed image;

        // Action
        const bool isInitialized = image.initCompressed(testCase.width, testCase.height,
            testCase.format, &data[0], testCase.expected);
        RGBAImageCompressed tooSmall;
        const bool isInitializedWithLess = tooSmall.initCompressed(testCase.width, testCase.height,
            testCase.format, &data[0], testCase.expected - 1);

        // Assert
        EXPECT_TRUE(isInitialized);
        EXPECT_FALSE(isInitializedWithLess);
        EXPECT_EQ(image.getCompressedDataSize(), testCase.expected);
    }
}

TEST(RGBAImageCompressedTest, given_compressedData_when_initialized_then_anIndependentCopyIsKept)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char source[8];
    std::memcpy(source, BLOCK, 8);

    // Action
    const bool isInitialized =
        image.initCompressed(4, 3, RGBAImageCompressed::COMPRESSION_DXT1, source, 8);
    source[0] = 99;

    // Assert
    EXPECT_TRUE(isInitialized);
    EXPECT_EQ(image.getXSize(), 4);
    EXPECT_EQ(image.getYSize(), 3);
    EXPECT_EQ(image.getCompressionFormat(), 1);
    EXPECT_EQ(image.getCompressedDataSize(), 8);
    expectBlock(image);
    EXPECT_EQ(std::string(image.getRawImageDirectBuffer(), 8), std::string(BLOCK, 8));
    EXPECT_EQ(image.getSizeInBytes() - RGBAImageCompressed().getSizeInBytes(), 8);
}

TEST(RGBAImageCompressedTest, given_invalidData_when_initialized_then_theImageIsLeftEmpty)
{
    struct Case {
        int width;
        int height;
        int dataSize;
    };
    const Case cases[] = {
        {0, 4, 8},
        {4, -1, 8},
        {4, 4, -1},
        {4, 4, 7},
        {8, 4, 8}};
    for ( const Case &testCase : cases ) {
        // 1. Arrange
        RGBAImageCompressed image;
        initWithBlock(image, 4, 4);
        char data[8] = {};

        // Action
        const bool isInitialized = image.initCompressed(testCase.width, testCase.height,
            RGBAImageCompressed::COMPRESSION_DXT1,
            testCase.dataSize < 0 ? nullptr : data, testCase.dataSize);

        // Assert
        EXPECT_FALSE(isInitialized);
        EXPECT_EQ(image.getXSize(), 0);
        EXPECT_EQ(image.getYSize(), 0);
        EXPECT_EQ(image.getRawImage(), nullptr);
        EXPECT_EQ(image.getCompressedDataSize(), 0);
        EXPECT_EQ(image.getCompressionFormat(), 0);
    }
}

TEST(RGBAImageCompressedTest, given_detachedImage_when_read_then_thereIsNoData)
{
    // 1. Arrange
    RGBAImageCompressed image;
    initWithBlock(image, 2, 4);

    // Action
    image.detach();

    // Assert
    EXPECT_EQ(image.getRawImage(), nullptr);
    EXPECT_EQ(image.getRawImageDirectBuffer(), nullptr);
    EXPECT_EQ(image.decompressToRgba().size(), 0);
}

TEST(RGBAImageCompressedTest, given_sizeWithoutData_when_initNoFill_then_thereAreNoBlocks)
{
    // 1. Arrange
    RGBAImageCompressed image;
    initWithBlock(image, 4, 4);

    // Action
    const bool isInitialized = image.initNoFill(64, 32);

    // Assert
    EXPECT_TRUE(isInitialized);
    EXPECT_EQ(image.getXSize(), 64);
    EXPECT_EQ(image.getYSize(), 32);
    EXPECT_EQ(image.getCompressedDataSize(), 0);
    EXPECT_EQ(image.getCompressionFormat(), 0);
}

/// Java throws an exception; C++ only reports the error, and nothing changes
TEST(RGBAImageCompressedTest, given_compressedImage_when_pixelIsAccessed_then_itIsNotSupported)
{
    // 1. Arrange
    RGBAImageCompressed image;
    initWithBlock(image, 4, 4);
    RGBPixel pixel((char)1, (char)2, (char)3);
    testing::internal::CaptureStderr();

    // Action
    image.putPixelRgb(0, 0, &pixel);
    image.getPixelRgb(0, 0, &pixel);
    const RGBPixel read = take(image.getPixelRgb(0, 0));

    // Assert
    const std::string messages = testing::internal::GetCapturedStderr();
    EXPECT_NE(messages.find("putPixelRgb: Pixel access is not implemented for RGBAImageCompressed"), std::string::npos);
    EXPECT_NE(messages.find("getPixelRgb: Pixel access is not implemented for RGBAImageCompressed"), std::string::npos);
    EXPECT_EQ(text(pixel), "<1, 2, 3>");
    EXPECT_TRUE(read.isBlack());
    expectBlock(image);
}

/// S3TC: with the first alpha not greater, four steps of fifths, 0 and 255
TEST(RGBAImageCompressedTest, given_dxt5BlockWithIncreasingAlpha_when_decompressed_then_fifthsAndTheLimits)
{
    // 1. Arrange
    char block[16] = { 0 };
    block[0] = 50;
    block[1] = 100;
    // Alpha indexes of the first eight pixels: 0 to 7, of 3 bits each
    block[2] = (char)0x88;
    block[3] = (char)0xC6;
    block[4] = (char)0xFA;
    dxt1Block(0xF800, 0x001F, 0, 0, block + 8);
    RGBAImageCompressed image;
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT5, block, 16);
    const int expected[] = {50, 100, 60, 70, 80, 90, 0, 255};

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    for ( int i = 0; i < 8; i++ ) {
        EXPECT_EQ(rgba.get(4 * i + 3), expected[i]) << "pixel " << i;
    }
}
