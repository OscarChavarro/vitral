#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

/// Depths from -1 to 1.5, two of them out of the range of the exported images
const std::vector<float> DEPTHS = {-1.0f, 0.0f, 0.4f, 0.6f, 1.0f, 1.5f};

static void expectPixel(const Image &image, int x, int y, int r, int g, int b) {
    RGBPixel pixel;

    image.getPixelRgb(x, y, &pixel);
    EXPECT_EQ((int)(unsigned char)pixel.getR(), r);
    EXPECT_EQ((int)(unsigned char)pixel.getG(), g);
    EXPECT_EQ((int)(unsigned char)pixel.getB(), b);
}

class ZBufferTest : public ::testing::Test {
  protected:
    ZBuffer buffer;

    ZBufferTest() : buffer(3, 2)
    {
        for ( int i = 0; i < 6; i++ ) {
            buffer.setDepth(i % 3, i / 3, DEPTHS[i]);
        }
    }
};

TEST_F(ZBufferTest, FullIntensityDoesNotOverflowToBlack) {
    // 1. Arrange
    ZBuffer buffer(3, 1);
    buffer.setDepth(0, 0, 0.0f);
    buffer.setDepth(1, 0, 1.0f);
    buffer.setDepth(2, 0, 1.5f);
    // From black at depth 0 to white at depth 1
    RGBColorPalette palette;
    palette.init(2);

    // Action
    RGBImageUncompressed *opaque = buffer.exportRGBImage(&palette);
    RGBAImageUncompressed *withAlpha = buffer.exportRGBAImage(&palette);

    // Assert
    expectPixel(*opaque, 0, 0, 0, 0, 0);
    expectPixel(*opaque, 1, 0, 255, 255, 255);
    expectPixel(*opaque, 2, 0, 255, 255, 255);
    expectPixel(*withAlpha, 1, 0, 255, 255, 255);
    delete opaque;
    delete withAlpha;
}


static double exported(int i)
{
    return std::max(0.0, std::min(1.0, (double)DEPTHS[i]));
}

/// The depths of a buffer
static std::vector<float> depthsOf(const ZBuffer &buffer)
{
    const std::unique_ptr<float[]> depths(buffer.getZBuffer());
    return std::vector<float>(depths.get(), depths.get() + buffer.getXSize() * buffer.getYSize());
}

TEST_F(ZBufferTest, given_newBuffer_when_depthIsSet_then_onlyThatPositionChanges) {
    // 1. Arrange
    ZBuffer empty(3, 2);

    // Action
    empty.setDepth(2, 1, 0.5f);

    // Assert
    EXPECT_EQ(depthsOf(empty), std::vector<float>({0, 0, 0, 0, 0, 0.5f}));
    EXPECT_EQ(empty.getDepth(2, 1), 0.5f);
    EXPECT_EQ(empty.getXSize(), 3);
    EXPECT_EQ(empty.getYSize(), 2);
}

TEST_F(ZBufferTest, given_rawDepths_when_created_then_rowsAreInInverseOrder) {
    // Action
    float depths[] = {1, 2, 3, 4, 5, 6};
    const ZBuffer created(depths, 2, 3);

    // Assert
    EXPECT_EQ(depthsOf(created), std::vector<float>({5, 6, 3, 4, 1, 2}));
    EXPECT_EQ(created.getDepth(1, 0), 6);
    EXPECT_EQ(created.getDepth(0, 2), 1);
}

TEST_F(ZBufferTest, given_depths_when_exportIndexedColorImage_then_theyAreClampedGrayLevels) {
    // Action
    const std::unique_ptr<IndexedColorImageUncompressed> imageHolder(buffer.exportIndexedColorImage());
    const IndexedColorImageUncompressed &image = *imageHolder;

    // Assert
    EXPECT_EQ(image.getXSize(), 3);
    EXPECT_EQ(image.getYSize(), 2);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR((double)(unsigned char)image.getPixel(i % 3, i / 3), 255.0 * exported(i), 1.0);
    }
}

TEST_F(ZBufferTest, given_palette_when_exportedWithColors_then_depthIsItsParameter) {
    // 1. Arrange
    // From red at depth 0 to blue at depth 1, both at half intensity
    RGBColorPalette palette;
    palette.init(0);
    palette.addColor(0.5, 0.0, 0.0);
    palette.addColor(0.0, 0.0, 0.5);

    // Action
    const std::unique_ptr<RGBImageUncompressed> opaqueHolder(buffer.exportRGBImage(&palette));
    const RGBImageUncompressed &opaque = *opaqueHolder;
    const std::unique_ptr<RGBAImageUncompressed> withAlphaHolder(buffer.exportRGBAImage(&palette));
    const RGBAImageUncompressed &withAlpha = *withAlphaHolder;

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        const RGBPixel pixel = take(opaque.getPixel(i % 3, i / 3));
        EXPECT_NEAR((double)(pixel.getR() & 0xFF), 127.5 * (1 - exported(i)), 1.0);
        EXPECT_EQ(pixel.getG(), 0);
        EXPECT_NEAR((double)(pixel.getB() & 0xFF), 127.5 * exported(i), 1.0);
        EXPECT_EQ(text(withAlpha.getPixelRgb(i % 3, i / 3)), text(pixel));
        EXPECT_EQ(take(withAlpha.getPixel(i % 3, i / 3)).getA() & 0xFF, 255);
    }
}

TEST_F(ZBufferTest, given_buffer_when_movedToOtherAllocator_then_depthsAreKept) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    const ArrayAllocator *initialAllocator = buffer.getArrayAllocator();

    // Action
    buffer.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(initialAllocator, HeapArrayAllocator::getInstance());
    EXPECT_EQ(buffer.getArrayAllocator(), &allocator);
    EXPECT_EQ(allocator.getLastLength(), 6);
    EXPECT_EQ(depthsOf(buffer), DEPTHS);
    EXPECT_EQ(buffer.getSizeInBytes() - ZBuffer(0, 0).getSizeInBytes(), 24);
}

TEST_F(ZBufferTest, given_positionOutsideTheBuffer_when_used_then_itIsIgnored) {
    // Action
    buffer.setDepth(-1, 0, 9);
    buffer.setDepth(3, 0, 9);
    buffer.setDepth(0, -1, 9);
    buffer.setDepth(0, 2, 9);

    // Assert
    EXPECT_EQ(buffer.getDepth(-1, 0), 0);
    EXPECT_EQ(buffer.getDepth(3, 0), 0);
    EXPECT_EQ(buffer.getDepth(0, -1), 0);
    EXPECT_EQ(buffer.getDepth(0, 2), 0);
    EXPECT_EQ(depthsOf(buffer), DEPTHS);
}

TEST_F(ZBufferTest, given_buffer_when_cloned_then_theCopyIsIndependent) {
    // Action
    const std::unique_ptr<ZBuffer> copy(buffer.clone());
    buffer.setDepth(0, 0, 9);

    // Assert
    EXPECT_EQ(copy->getXSize(), 3);
    EXPECT_EQ(copy->getYSize(), 2);
    EXPECT_EQ(depthsOf(*copy), DEPTHS);
}

TEST_F(ZBufferTest, given_directBuffer_when_modified_then_theDepthsChange) {
    // Action
    buffer.getZBufferDirectBuffer()[4] = 0.25f;

    // Assert
    EXPECT_EQ(buffer.getDepth(1, 1), 0.25f);
    EXPECT_EQ(ZBuffer(0, 0).getZBufferDirectBuffer(), nullptr);
    EXPECT_EQ(ZBuffer(0, 0).getZBuffer(), nullptr);
}
