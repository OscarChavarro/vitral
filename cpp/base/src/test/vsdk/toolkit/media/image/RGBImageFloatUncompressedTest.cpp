#include <gtest/gtest.h>
#include <limits>
#include <string>
#include <vector>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/media/image/RGBImageFloatUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

class RGBImageFloatUncompressedTest : public ::testing::Test {
  protected:
    RGBImageFloatUncompressed image;

    void SetUp() override
    {
        image.init(3, 2);
    }
};

TEST_F(RGBImageFloatUncompressedTest, KeepsUnboundedComponentsAndClampsRgbPixels) {
    // 1. Arrange
    RGBImageFloatUncompressed image;
    RGBPixel pixel;

    // Action
    const bool initialized = image.init(2, 1);

    // Assert
    ASSERT_TRUE(initialized);
    EXPECT_EQ(0.0, image.getPixel(1, 0).getG());

    // Action
    image.putPixel(0, 0, 1500.25, -3.0, 0.5);
    const ColorRgb color = image.getPixel(0, 0);
    image.getPixelRgb(0, 0, &pixel);

    // Assert
    EXPECT_EQ(1500.25, color.getR());
    EXPECT_EQ(-3.0, color.getG());
    EXPECT_EQ(0.5, color.getB());
    EXPECT_EQ(255, (unsigned char)pixel.getR());
    EXPECT_EQ(0, (unsigned char)pixel.getG());
    EXPECT_EQ(127, (unsigned char)pixel.getB());

    // Action
    pixel.setR((char)255);
    pixel.setG(0);
    pixel.setB((char)51);
    image.putPixelRgb(1, 0, &pixel);

    // Assert
    EXPECT_EQ(1.0, image.getPixel(1, 0).getR());
    EXPECT_DOUBLE_EQ(0.2, image.getPixel(1, 0).getB());
}

TEST_F(RGBImageFloatUncompressedTest, given_radianceValues_when_stored_then_theirFullRangeIsKept) {
    // Action
    image.putPixel(2, 1, 1.0e6, -0.25, 1.0e-9);
    image.putPixel(0, 0, ColorRgb(3.0, 2.0, 1.0));

    // Assert
    EXPECT_EQ(image.getPixel(2, 1), ColorRgb(1.0e6, -0.25, 1.0e-9));
    EXPECT_EQ(image.getPixel(0, 0), ColorRgb(3.0, 2.0, 1.0));
    EXPECT_EQ(image.getPixel(1, 0), ColorRgb());
}

TEST_F(RGBImageFloatUncompressedTest, given_component_when_readAsByte_then_itIsClamped) {
    struct Case {
        double value;
        int expected;
    };
    const Case cases[] = {
        {-1.0, 0},
        {0.0, 0},
        {0.2, 51},
        {0.6, 153},
        {1.0, 255},
        {1.0e6, 255},
        {std::numeric_limits<double>::quiet_NaN(), 0}};
    for ( const Case &testCase : cases ) {
        const double value = testCase.value;
        const int expected = testCase.expected;
        // 1. Arrange
        image.putPixel(1, 1, value, 0.0, value);

        // Action
        const RGBPixel pixel = take(image.getPixelRgb(1, 1));

        // Assert
        EXPECT_EQ(text(pixel), "<" + std::to_string(expected) + ", 0, " + std::to_string(expected) + ">");
    }
}

TEST_F(RGBImageFloatUncompressedTest, given_everyByteValue_when_writtenAndRead_then_itIsKept) {
    // 1. Arrange
    RGBPixel written;

    for ( int i = 0; i < 256; i++ ) {
        written.setR((char)i);
        written.setG((char)(255 - i));
        written.setB((char)(i / 2));

        // Action
        image.putPixelRgb(0, 1, &written);

        // Assert
        EXPECT_EQ(text(image.getPixelRgb(0, 1)), text(written));
    }
}

TEST_F(RGBImageFloatUncompressedTest, given_invalidSize_when_init_then_itIsRejectedAndTheImageIsKept) {
    // 1. Arrange
    image.putPixel(0, 0, 1, 2, 3);

    // Action
    const bool isInitializedWithoutWidth = image.init(0, 2);
    const bool isInitializedWithoutHeight = image.initNoFill(3, -1);

    // Assert
    EXPECT_FALSE(isInitializedWithoutWidth);
    EXPECT_FALSE(isInitializedWithoutHeight);
    EXPECT_EQ(image.getXSize(), 3);
    EXPECT_EQ(image.getPixel(0, 0), ColorRgb(1, 2, 3));
}

TEST_F(RGBImageFloatUncompressedTest, given_usedImage_when_initWithTheSameSize_then_itIsClearedWithoutANewArray) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    image.putPixel(0, 0, 1, 2, 3);
    image.setArrayAllocator(&allocator);
    const ColorRgb moved = image.getPixel(0, 0);

    // Action
    image.init(3, 2);
    const int allocationsWithTheSameSize = allocator.getAllocations();
    image.init(4, 2);

    // Assert
    EXPECT_EQ(moved, ColorRgb(1, 2, 3));
    EXPECT_EQ(allocationsWithTheSameSize, 1);
    EXPECT_EQ(allocator.getLastLength(), 24);
    EXPECT_EQ(image.getPixel(0, 0), ColorRgb());
    EXPECT_EQ(image.getSizeInBytes() - RGBImageFloatUncompressed().getSizeInBytes(), 4 * 2 * 3 * 8);
}
