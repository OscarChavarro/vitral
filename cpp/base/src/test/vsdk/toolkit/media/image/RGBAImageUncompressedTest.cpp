#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const int WIDTH = 3;

const int HEIGHT = 2;

static std::vector<char> numberedBytes()
{
    std::vector<char> bytes(WIDTH * HEIGHT * 4);
    for ( size_t i = 0; i < bytes.size(); i++ ) {
        bytes[i] = (char)(200 + i);
    }
    return bytes;
}

/// Image whose bytes are all different
static void number(RGBAImageUncompressed &image)
{
    image.setRawImage(WIDTH, HEIGHT, numberedBytes().data());
}

/// A copy of all the bytes
static std::vector<char> bytesOf(const RGBAImageUncompressed &image)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    const int size = raw ? image.getXSize() * image.getYSize() * 4 : 0;
    return std::vector<char>(raw.get(), raw.get() + size);
}

TEST(RGBAImageUncompressedTest, given_positiveSize_when_initialized_then_itIsReady) {
    for ( const bool isFilled : {true, false} ) {
        // 1. Arrange
        RGBAImageUncompressed image;

        // Action
        const bool isInitialized = isFilled ?
            image.init(WIDTH, HEIGHT) : image.initNoFill(WIDTH, HEIGHT);

        // Assert
        EXPECT_TRUE(isInitialized);
        EXPECT_EQ(image.getXSize(), WIDTH);
        EXPECT_EQ(image.getYSize(), HEIGHT);
        EXPECT_EQ((int)bytesOf(image).size(), WIDTH * HEIGHT * 4);
    }
}

TEST(RGBAImageUncompressedTest, given_negativeSize_when_initialized_then_itIsReported) {
    // 1. Arrange
    RGBAImageUncompressed image;

    // Action
    const bool isInitialized = image.init(-WIDTH, HEIGHT);
    const bool isInitializedNoFill = image.initNoFill(WIDTH, -HEIGHT);

    // Assert
    EXPECT_FALSE(isInitialized);
    EXPECT_FALSE(isInitializedNoFill);
}

TEST(RGBAImageUncompressedTest, given_usedImage_when_init_then_itIsBlackWithTheNewSize) {
    // 1. Arrange
    RGBAImageUncompressed image;
    number(image);

    // Action
    image.init(2, 5);

    // Assert
    EXPECT_EQ(image.getXSize(), 2);
    EXPECT_EQ(image.getYSize(), 5);
    EXPECT_EQ(bytesOf(image), std::vector<char>(10 * 4, 0));
}

TEST(RGBAImageUncompressedTest, given_sameSize_when_initNoFill_then_theBufferIsReused) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    RGBAImageUncompressed image;
    image.setArrayAllocator(&allocator);
    image.initNoFill(WIDTH, HEIGHT);

    // Action
    image.initNoFill(WIDTH, HEIGHT);
    const int allocationsWithSameSize = allocator.getAllocations();
    image.initNoFill(HEIGHT, WIDTH);

    // Assert
    EXPECT_EQ(allocationsWithSameSize, 1);
    EXPECT_EQ(allocator.getAllocations(), 2);
}

TEST(RGBAImageUncompressedTest, given_pixelWritten_when_readInEveryWay_then_onlyThatPixelChanged) {
    // 1. Arrange
    RGBAImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBPixel read;

    // Action
    image.putPixel(2, 0, (char)10, (char)20, (char)250, (char)255);
    image.getPixelRgb(2, 0, &read);

    // Assert
    EXPECT_EQ(text(read), "<10, 20, 250>");
    EXPECT_EQ(text(image.getPixelRgb(2, 0)), "<10, 20, 250>");
    EXPECT_EQ(text(image.getPixel(2, 0)), "<10, 20, 250 / (255)>");
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            if ( x != 2 || y != 0 ) {
                EXPECT_TRUE(take(image.getPixelRgb(x, y)).isBlack());
            }
        }
    }
}

TEST(RGBAImageUncompressedTest, given_pixelObject_when_putPixel_then_itsValuesAreCopied) {
    // 1. Arrange
    RGBAImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBAPixel pixel;
    pixel.r = 1;
    pixel.g = 2;
    pixel.b = 3;
    pixel.a = 4;

    // Action
    image.putPixel(1, 1, &pixel);
    pixel.r = 99;

    // Assert
    EXPECT_EQ(text(image.getPixel(1, 1)), "<1, 2, 3 / (4)>");
}

TEST(RGBAImageUncompressedTest, given_explicitAlpha_when_putPixel_then_itIsKept) {
    // 1. Arrange
    RGBAImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBAPixel read;

    // Action
    image.putPixel(0, 1, (char)9, (char)8, (char)7, (char)200);
    image.getPixelRgba(0, 1, &read);

    // Assert
    EXPECT_EQ(text(read), "<9, 8, 7 / (200)>");
}

TEST(RGBAImageUncompressedTest, given_rgbPixel_when_putPixelRgb_then_itsColorIsStoredOpaque) {
    // 1. Arrange
    RGBAImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBPixel pixel;
    pixel.r = 5;
    pixel.g = 6;
    pixel.b = 7;

    // Action
    image.putPixelRgb(0, 1, &pixel);

    // Assert
    EXPECT_EQ(text(image.getPixel(0, 1)), "<5, 6, 7 / (255)>");
}

TEST(RGBAImageUncompressedTest, given_image_when_movedToOtherAllocator_then_pixelsAreKept) {
    // 1. Arrange
    RGBAImageUncompressed image;
    number(image);
    CountingArrayAllocator allocator;
    const ArrayAllocator *initialAllocator = image.getArrayAllocator();

    // Action
    image.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(initialAllocator, HeapArrayAllocator::getInstance());
    EXPECT_EQ(image.getArrayAllocator(), &allocator);
    EXPECT_EQ(allocator.getLastLength(), WIDTH * HEIGHT * 4);
    EXPECT_EQ(bytesOf(image), numberedBytes());
}

TEST(RGBAImageUncompressedTest, given_image_when_cloned_then_theCopyIsIndependent) {
    // 1. Arrange
    RGBAImageUncompressed image;
    number(image);

    // Action
    const std::unique_ptr<RGBAImageUncompressed> copyHolder(image.clone());
    const RGBAImageUncompressed &copy = *copyHolder;
    image.putPixel(0, 0, (char)0, (char)0, (char)0, (char)0);

    // Assert
    EXPECT_EQ(copy.getXSize(), WIDTH);
    EXPECT_EQ(copy.getYSize(), HEIGHT);
    EXPECT_EQ(bytesOf(copy), numberedBytes());
}

TEST(RGBAImageUncompressedTest, given_detachedImage_when_usedAgain_then_itNeedsANewBuffer) {
    // 1. Arrange
    RGBAImageUncompressed image;
    number(image);
    CountingArrayAllocator allocator;

    // Action
    image.detach();
    image.detach();
    image.setArrayAllocator(&allocator);
    const int allocationsOfDetachedImage = allocator.getAllocations();
    const bool isInitialized = image.initNoFill(WIDTH, HEIGHT);

    // Assert
    EXPECT_EQ(allocationsOfDetachedImage, 0);
    EXPECT_TRUE(isInitialized);
    EXPECT_EQ(allocator.getAllocations(), 1);
}

TEST(RGBAImageUncompressedTest, given_images_when_getSizeInBytes_then_itGrowsWithThePixels) {
    // 1. Arrange
    RGBAImageUncompressed image;
    number(image);

    // Action
    const int difference = image.getSizeInBytes() - RGBAImageUncompressed().getSizeInBytes();

    // Assert
    EXPECT_EQ(difference, WIDTH * HEIGHT * 4);
}
