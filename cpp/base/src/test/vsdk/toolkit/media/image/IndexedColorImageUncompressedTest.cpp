#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

static void expectPixel(const Image &image, int x, int y, int r, int g, int b) {
    RGBPixel pixel;

    image.getPixelRgb(x, y, &pixel);
    EXPECT_EQ((int)(unsigned char)pixel.r, r);
    EXPECT_EQ((int)(unsigned char)pixel.g, g);
    EXPECT_EQ((int)(unsigned char)pixel.b, b);
}

class IndexedColorImageUncompressedTest : public ::testing::Test {
  protected:
    IndexedColorImageUncompressed image;

    void SetUp() override
    {
        image.init(3, 2);
    }
};

TEST_F(IndexedColorImageUncompressedTest, IndexSelectsTheColorOfASmallPalette) {
    // 1. Arrange
    // The image deletes its palette
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(3);
    palette->setColorAt(0, 1, 0, 0);
    palette->setColorAt(1, 0, 1, 0);
    palette->setColorAt(2, 0, 0, 1);
    IndexedColorImageUncompressed image(palette);
    image.init(4, 1);
    int i;

    // Action
    for ( i = 0; i < 3; i++ ) {
        image.putPixel(i, 0, (char)i);
    }
    image.putPixel(3, 0, (char)200);

    // Assert
    expectPixel(image, 0, 0, 255, 0, 0);
    expectPixel(image, 1, 0, 0, 255, 0);
    expectPixel(image, 2, 0, 0, 0, 255);
    // There is no color 200: the last one is used
    expectPixel(image, 3, 0, 0, 0, 255);
}

TEST_F(IndexedColorImageUncompressedTest, GrayLevelsAreReadExactly) {
    // 1. Arrange
    IndexedColorImageUncompressed image;
    image.init(1, 1);
    int i;

    for ( i = 0; i < 256; i++ ) {
        // Action
        image.putPixel(0, 0, (char)i);

        // Assert
        expectPixel(image, 0, 0, i, i, i);
    }
}

/// A copy of all the bytes
static std::vector<char> bytesOf(const IndexedColorImageUncompressed &image)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    return std::vector<char>(raw.get(), raw.get() + image.getXSize() * image.getYSize());
}

/// Black for index 0 and the given color for index 255; the image deletes it
static RGBColorPalette *ramp(double r, double g, double b)
{
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(2);
    palette->setColorAt(1, r, g, b);
    return palette;
}

/// Sets the palette of the image, which does not delete the one it had
static void changePalette(IndexedColorImageUncompressed &image, RGBColorPalette *palette)
{
    delete image.getColorTable();
    image.setColorTable(palette);
}

TEST_F(IndexedColorImageUncompressedTest, given_indices_when_stored_then_theyAreUnsignedAndRowByRow) {
    // Action
    image.putPixel(2, 0, (char)200);
    image.putPixel(0, 1, (char)-1);

    // Assert
    EXPECT_EQ((unsigned char)image.getPixel(2, 0), 200);
    EXPECT_EQ((unsigned char)image.getPixel(0, 1), 255);
    EXPECT_EQ(image.getPixel8bitGrayScale(2, 0), (char)200);
    EXPECT_EQ(bytesOf(image), std::vector<char>({0, 0, (char)200, (char)255, 0, 0}));
}

TEST_F(IndexedColorImageUncompressedTest, given_usedImage_when_initialized_then_itHasTheNewSizeAndIndexZero) {
    for ( const bool isFilled : {true, false} ) {
        // 1. Arrange
        image.init(3, 2);
        image.putPixel(0, 0, 9);

        // Action
        const bool isInitialized = isFilled ? image.init(4, 1) : image.initNoFill(4, 1);

        // Assert
        EXPECT_TRUE(isInitialized);
        EXPECT_EQ(image.getXSize(), 4);
        EXPECT_EQ(image.getYSize(), 1);
        EXPECT_EQ(bytesOf(image), std::vector<char>({0, 0, 0, 0}));
    }
}

TEST_F(IndexedColorImageUncompressedTest, given_negativeSize_when_initialized_then_itIsReported) {
    // Action / Assert
    EXPECT_FALSE(image.init(-1, 2));
    EXPECT_FALSE(image.initNoFill(2, -1));
}

TEST_F(IndexedColorImageUncompressedTest, given_noPalette_when_created_then_defaultGrayScaleIsUsed) {
    // Action
    const IndexedColorImageUncompressed created(nullptr);

    // Assert
    EXPECT_EQ(created.getColorTable()->size(), 256);
    EXPECT_NEAR(take(created.getColorTable()->evalLinear(0.5)).g(), 0.5, 1.0e-9);
}

TEST_F(IndexedColorImageUncompressedTest, given_palette_when_getPixelRgb_then_indexIsTheParameterOfItsColors) {
    // 1. Arrange
    IndexedColorImageUncompressed colored(ramp(1.0, 0.0, 0.8));
    colored.init(2, 1);
    colored.putPixel(1, 0, (char)255);
    RGBPixel read;

    // Action
    colored.getPixelRgb(1, 0, &read);

    // Assert
    EXPECT_EQ(text(read), "<255, 0, 204>");
    EXPECT_EQ(text(colored.getPixelRgb(1, 0)), "<255, 0, 204>");
    EXPECT_TRUE(take(colored.getPixelRgb(0, 0)).isBlack());
}

TEST_F(IndexedColorImageUncompressedTest, given_otherPalette_when_setColorTable_then_pixelsChangeTheirColor) {
    // 1. Arrange
    RGBColorPalette *green = ramp(0.0, 1.0, 0.0);
    image.putPixel(0, 0, (char)255);

    // Action
    changePalette(image, green);

    // Assert
    EXPECT_EQ(image.getColorTable(), green);
    EXPECT_EQ(text(image.getPixelRgb(0, 0)), "<0, 255, 0>");
}

/// 85 of 255 is one third of the ramp
TEST_F(IndexedColorImageUncompressedTest, given_grayPixels_when_putPixelRgb_then_nearestLevelIsStored) {
    // 1. Arrange
    RGBPixel pixel;
    pixel.r = (char)80;
    pixel.g = (char)85;
    pixel.b = (char)90;

    // Action
    image.putPixelRgb(1, 1, &pixel);

    // Assert
    EXPECT_EQ((unsigned char)image.getPixel(1, 1), 85);
}

TEST_F(IndexedColorImageUncompressedTest, given_grayImage_when_exportToRgbaImage_then_levelsAreKept) {
    // 1. Arrange
    image.putPixel(2, 0, (char)255);
    image.putPixel(0, 1, 77);

    // Action
    const std::unique_ptr<RGBAImageUncompressed> exportedHolder(image.exportToRgbaImage());
    const RGBAImageUncompressed &exported = *exportedHolder;

    // Assert
    EXPECT_EQ(text(exported.getPixelRgb(2, 0)), "<255, 255, 255>");
    EXPECT_EQ(text(exported.getPixelRgb(0, 1)), "<77, 77, 77>");
    EXPECT_EQ(text(exported.getPixelRgb(1, 1)), "<0, 0, 0>");
}

TEST_F(IndexedColorImageUncompressedTest, given_image_when_movedToOtherAllocator_then_indicesAreKept) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    IndexedColorImageUncompressed empty;
    image.putPixel(1, 1, 42);

    // Action
    image.setArrayAllocator(&allocator);
    empty.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(allocator.getAllocations(), 1);
    EXPECT_EQ(bytesOf(image), std::vector<char>({0, 0, 0, 0, 42, 0}));
    EXPECT_EQ(image.getSizeInBytes() - empty.getSizeInBytes(), 6);
}

/// Every image deletes its palette, so the copy needs one of its own
TEST_F(IndexedColorImageUncompressedTest, given_image_when_cloned_then_pixelsAndPaletteAreIndependent) {
    // 1. Arrange
    std::unique_ptr<IndexedColorImageUncompressed> original(
        new IndexedColorImageUncompressed(ramp(1.0, 0.0, 0.8)));
    original->init(3, 2);
    original->putPixel(2, 1, (char)255);

    // Action
    const std::unique_ptr<IndexedColorImageUncompressed> copy(original->clone());
    original->putPixel(2, 1, 0);
    original.reset();

    // Assert
    EXPECT_EQ(copy->getXSize(), 3);
    EXPECT_EQ(copy->getYSize(), 2);
    EXPECT_EQ(copy->getColorTable()->size(), 2);
    EXPECT_EQ(text(copy->getPixelRgb(2, 1)), "<255, 0, 204>");
    EXPECT_EQ(text(copy->getPixelRgb(0, 0)), "<0, 0, 0>");
}

TEST_F(IndexedColorImageUncompressedTest, given_positionOutsideTheImage_when_used_then_itIsIgnored) {
    // Action
    image.putPixel(0, 2, 7);
    image.putPixel(-1, 0, 7);

    // Assert
    EXPECT_EQ(image.getPixel(0, 2), 0);
    EXPECT_EQ(image.getPixel(-1, 0), 0);
    EXPECT_EQ(bytesOf(image), std::vector<char>(6, 0));
}
