#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const int WIDTH = 3;

const int HEIGHT = 2;

static std::vector<char> numberedBytes()
{
    std::vector<char> bytes(WIDTH * HEIGHT * 3);
    for ( size_t i = 0; i < bytes.size(); i++ ) {
        bytes[i] = (char)(200 + i);
    }
    return bytes;
}

/// Image whose bytes are all different
static void number(RGBImageUncompressed &image)
{
    image.setRawImage(WIDTH, HEIGHT, numberedBytes().data());
}

/// A copy of all the bytes
static std::vector<char> bytesOf(const RGBImageUncompressed &image)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    const int size = raw ? image.getXSize() * image.getYSize() * 3 : 0;
    return std::vector<char>(raw.get(), raw.get() + size);
}

TEST(RGBImageUncompressedTest, given_positiveSize_when_initialized_then_itIsReady) {
    for ( const bool isFilled : {true, false} ) {
        // 1. Arrange
        RGBImageUncompressed image;

        // Action
        const bool isInitialized = isFilled ?
            image.init(WIDTH, HEIGHT) : image.initNoFill(WIDTH, HEIGHT);

        // Assert
        EXPECT_TRUE(isInitialized);
        EXPECT_EQ(image.getXSize(), WIDTH);
        EXPECT_EQ(image.getYSize(), HEIGHT);
        EXPECT_EQ((int)bytesOf(image).size(), WIDTH * HEIGHT * 3);
    }
}

TEST(RGBImageUncompressedTest, given_negativeSize_when_initialized_then_itIsReported) {
    // 1. Arrange
    RGBImageUncompressed image;

    // Action
    const bool isInitialized = image.init(-WIDTH, HEIGHT);
    const bool isInitializedNoFill = image.initNoFill(WIDTH, -HEIGHT);

    // Assert
    EXPECT_FALSE(isInitialized);
    EXPECT_FALSE(isInitializedNoFill);
}

TEST(RGBImageUncompressedTest, given_usedImage_when_init_then_itIsBlackWithTheNewSize) {
    // 1. Arrange
    RGBImageUncompressed image;
    number(image);

    // Action
    image.init(2, 5);

    // Assert
    EXPECT_EQ(image.getXSize(), 2);
    EXPECT_EQ(image.getYSize(), 5);
    EXPECT_EQ(bytesOf(image), std::vector<char>(10 * 3, 0));
}

TEST(RGBImageUncompressedTest, given_sameSize_when_initNoFill_then_theBufferIsReused) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    RGBImageUncompressed image;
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

TEST(RGBImageUncompressedTest, given_pixelWritten_when_readInEveryWay_then_onlyThatPixelChanged) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBPixel read;

    // Action
    image.putPixel(2, 0, (char)10, (char)20, (char)250);
    image.getPixelRgb(2, 0, &read);

    // Assert
    EXPECT_EQ(text(read), "<10, 20, 250>");
    EXPECT_EQ(text(image.getPixelRgb(2, 0)), "<10, 20, 250>");
    EXPECT_EQ(text(image.getPixel(2, 0)), "<10, 20, 250>");
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            if ( x != 2 || y != 0 ) {
                EXPECT_TRUE(take(image.getPixelRgb(x, y)).isBlack());
            }
        }
    }
}

TEST(RGBImageUncompressedTest, given_pixelObject_when_putPixel_then_itsValuesAreCopied) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBPixel pixel;
    pixel.r = 1;
    pixel.g = 2;
    pixel.b = 3;

    // Action
    image.putPixel(1, 1, &pixel);
    pixel.r = 99;

    // Assert
    EXPECT_EQ(text(image.getPixel(1, 1)), "<1, 2, 3>");
}

TEST(RGBImageUncompressedTest, given_image_when_putPixelRgb_then_itIsTheSameAsPutPixel) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    RGBPixel pixel;
    pixel.importFromColorRgb(ColorRgb(1, 0, 1));

    // Action
    image.putPixelRgb(0, 1, &pixel);

    // Assert
    EXPECT_EQ(text(image.getPixel(0, 1)), "<255, 0, 255>");
}

TEST(RGBImageUncompressedTest, given_image_when_convertedToRgba_then_colorsAreKeptOpaque) {
    // 1. Arrange
    RGBImageUncompressed image;
    number(image);

    // Action
    const std::unique_ptr<RGBAImageUncompressed> convertedHolder(image.cloneToRgba());
    const RGBAImageUncompressed &converted = *convertedHolder;

    // Assert
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            EXPECT_EQ(text(converted.getPixelRgb(x, y)), text(image.getPixelRgb(x, y)));
            EXPECT_EQ(take(converted.getPixel(x, y)).a & 0xFF, 255);
        }
    }
}

TEST(RGBImageUncompressedTest, given_image_when_movedToOtherAllocator_then_pixelsAreKept) {
    // 1. Arrange
    RGBImageUncompressed image;
    number(image);
    CountingArrayAllocator allocator;
    const ArrayAllocator *initialAllocator = image.getArrayAllocator();

    // Action
    image.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(initialAllocator, HeapArrayAllocator::getInstance());
    EXPECT_EQ(image.getArrayAllocator(), &allocator);
    EXPECT_EQ(allocator.getLastLength(), WIDTH * HEIGHT * 3);
    EXPECT_EQ(bytesOf(image), numberedBytes());
}

TEST(RGBImageUncompressedTest, given_image_when_cloned_then_theCopyIsIndependent) {
    // 1. Arrange
    RGBImageUncompressed image;
    number(image);

    // Action
    const std::unique_ptr<RGBImageUncompressed> copyHolder(image.clone());
    const RGBImageUncompressed &copy = *copyHolder;
    image.putPixel(0, 0, (char)0, (char)0, (char)0);

    // Assert
    EXPECT_EQ(copy.getXSize(), WIDTH);
    EXPECT_EQ(copy.getYSize(), HEIGHT);
    EXPECT_EQ(bytesOf(copy), numberedBytes());
}

TEST(RGBImageUncompressedTest, given_detachedImage_when_usedAgain_then_itNeedsANewBuffer) {
    // 1. Arrange
    RGBImageUncompressed image;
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

TEST(RGBImageUncompressedTest, given_images_when_getSizeInBytes_then_itGrowsWithThePixels) {
    // 1. Arrange
    RGBImageUncompressed image;
    number(image);

    // Action
    const int difference = image.getSizeInBytes() - RGBImageUncompressed().getSizeInBytes();

    // Assert
    EXPECT_EQ(difference, WIDTH * HEIGHT * 3);
}
