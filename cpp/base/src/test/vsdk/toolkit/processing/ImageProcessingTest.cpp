#include <algorithm>
#include <cmath>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>
#include "java/lang/String.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"

static void expectConstantAfterResize(int width, int height, int newWidth, int newHeight) {
    RGBImageUncompressed input;
    RGBImageUncompressed output;
    RGBPixel pixel;
    int x;
    int y;

    input.init(width, height);
    output.init(newWidth, newHeight);
    for ( y = 0; y < height; y++ ) {
        for ( x = 0; x < width; x++ ) {
            input.putPixel(x, y, (char)100, (char)37, (char)255);
        }
    }

    ImageProcessing::resize(&input, &output);

    for ( y = 0; y < newHeight; y++ ) {
        for ( x = 0; x < newWidth; x++ ) {
            output.getPixelRgb(x, y, &pixel);
            EXPECT_EQ((int)(unsigned char)pixel.getR(), 100);
            EXPECT_EQ((int)(unsigned char)pixel.getG(), 37);
            EXPECT_EQ((int)(unsigned char)pixel.getB(), 255);
        }
    }
}

/// A copy of all the levels
static std::vector<char> bytesOf(const IndexedColorImageUncompressed &image)
{
    const std::unique_ptr<char[]> raw(image.getRawImage());
    return std::vector<char>(raw.get(), raw.get() + image.getXSize() * image.getYSize());
}

static std::string source(int x, int y)
{
    return "<" + std::to_string(10 * x) + ", " + std::to_string(20 * y) + ", 200>";
}

class ImageProcessingTest : public ::testing::Test {
  protected:
    RGBImageUncompressed image;

    RGBImageUncompressed output;

    void SetUp() override
    {
        image.init(4, 3);
        for ( int y = 0; y < 3; y++ ) {
            for ( int x = 0; x < 4; x++ ) {
                image.putPixel(x, y, (char)(10 * x), (char)(20 * y), (char)200);
            }
        }
    }

    void expectPlaced(int width, int height, int left, int top)
    {
        EXPECT_EQ(output.getXSize(), width);
        EXPECT_EQ(output.getYSize(), height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                const int sourceX = x - left;
                const int sourceY = y - top;
                const bool isInside =
                    sourceX >= 0 && sourceX < 4 && sourceY >= 0 && sourceY < 3;
                EXPECT_EQ(text(output.getPixelRgb(x, y)), isInside ? source(sourceX, sourceY) : "<0, 0, 0>");
            }
        }
    }
};

static void fillConstant(RGBImageUncompressed &image, int width, int height, int r, int g, int b)
{
    image.init(width, height);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            image.putPixel(x, y, (char)r, (char)g, (char)b);
        }
    }
}

// A dimension grows or stays while the other one shrinks
TEST_F(ImageProcessingTest, ResizeInOppositeWaysKeepsAConstantImage) {
    // Action / Assert
    expectConstantAfterResize(2, 8, 4, 4);
    expectConstantAfterResize(2, 8, 2, 16);
    expectConstantAfterResize(2, 8, 4, 8);
    expectConstantAfterResize(8, 2, 4, 4);
    expectConstantAfterResize(4, 4, 4, 2);
}

// 49 fractions of 1/49 do not add up to 1
TEST_F(ImageProcessingTest, ReductionByBlocksKeepsAConstantImage) {
    // Action / Assert
    expectConstantAfterResize(14, 14, 2, 2);
}

TEST_F(ImageProcessingTest, given_image_when_copiedFramedOrSquared_then_itIsPlacedOverBlack) {
    // Action / Assert
    ImageProcessing::copy(&image, &output);
    expectPlaced(4, 3, 0, 0);
    ImageProcessing::frame(&image, &output, 2);
    expectPlaced(8, 7, 2, 2);
    ImageProcessing::squareFill(&image, &output);
    expectPlaced(4, 4, 0, 0);
}

TEST_F(ImageProcessingTest, given_tallImage_when_squareFill_then_itIsCenteredHorizontally) {
    // 1. Arrange
    RGBImageUncompressed tall;
    fillConstant(tall, 1, 5, 9, 8, 7);

    // Action
    ImageProcessing::squareFill(&tall, &output);

    // Assert
    EXPECT_EQ(output.getXSize(), 5);
    EXPECT_EQ(output.getYSize(), 5);
    for ( int y = 0; y < 5; y++ ) {
        EXPECT_TRUE(take(output.getPixelRgb(1, y)).isBlack());
        EXPECT_EQ(text(output.getPixelRgb(2, y)), "<9, 8, 7>");
        EXPECT_TRUE(take(output.getPixelRgb(3, y)).isBlack());
    }
}

/// The corners may be exchanged, and the region is limited to the image
TEST_F(ImageProcessingTest, given_region_when_extractRoi_then_bothCornersAreIncluded) {
    struct Case {
        int x0;
        int y0;
        int x1;
        int y1;
        int left;
        int top;
        int width;
        int height;
    };
    const Case cases[] = {
        {1, 1, 2, 2, 1, 1, 2, 2},
        {2, 2, 1, 1, 1, 1, 2, 2},
        {3, 0, 3, 2, 3, 0, 1, 3},
        {-5, -5, 1, 0, 0, 0, 2, 1},
        {2, 1, 99, 99, 2, 1, 2, 2},
        {0, 0, 0, 0, 0, 0, 1, 1}};
    for ( const Case &testCase : cases ) {
        const int x0 = testCase.x0;
        const int y0 = testCase.y0;
        const int x1 = testCase.x1;
        const int y1 = testCase.y1;
        const int left = testCase.left;
        const int top = testCase.top;
        const int width = testCase.width;
        const int height = testCase.height;
        // Action
        ImageProcessing::extractRoi(&image, &output, x0, y0, x1, y1);

        // Assert
        EXPECT_EQ(output.getXSize(), width);
        EXPECT_EQ(output.getYSize(), height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                EXPECT_EQ(text(output.getPixelRgb(x, y)), source(left + x, top + y));
            }
        }
    }
}

TEST_F(ImageProcessingTest, given_regionOutOfTheImage_when_extractRoi_then_outputIsNotChanged) {
    struct Case {
        int x0;
        int y0;
        int x1;
        int y1;
    };
    const Case cases[] = {
        {4, 0, 9, 2},
        {0, 3, 2, 9}};
    for ( const Case &testCase : cases ) {
        const int x0 = testCase.x0;
        const int y0 = testCase.y0;
        const int x1 = testCase.x1;
        const int y1 = testCase.y1;
        // 1. Arrange
        output.init(7, 7);

        // Action
        ImageProcessing::extractRoi(&image, &output, x0, y0, x1, y1);

        // Assert
        EXPECT_EQ(output.getXSize(), 7);
        EXPECT_EQ(output.getYSize(), 7);
    }
}

TEST_F(ImageProcessingTest, given_sameSize_when_resize_then_itIsACopy) {
    // 1. Arrange
    output.init(4, 3);

    // Action
    ImageProcessing::resize(&image, &output);

    // Assert
    expectPlaced(4, 3, 0, 0);
}

/// The new pixels are halfway between the ones of the source
TEST_F(ImageProcessingTest, given_doubleSize_when_resize_then_pixelsAreInterpolated) {
    // 1. Arrange
    output.init(8, 6);

    // Action
    ImageProcessing::resize(&image, &output);

    // Assert
    // The last column and row are mixed with the first ones
    for ( int y = 0; y < 5; y++ ) {
        for ( int x = 0; x < 7; x++ ) {
            const RGBPixel pixel = take(output.getPixel(x, y));
            EXPECT_NEAR((double)(pixel.getR() & 0xFF), 5.0 * x, 1.0);
            EXPECT_NEAR((double)(pixel.getG() & 0xFF), 10.0 * y, 1.0);
            EXPECT_NEAR((double)(pixel.getB() & 0xFF), 200.0, 1.0);
        }
    }
}

TEST_F(ImageProcessingTest, given_integerReduction_when_resize_then_eachPixelIsTheAverageOfItsBlock) {
    // 1. Arrange
    RGBImageUncompressed large;
    large.init(6, 4);
    for ( int y = 0; y < 4; y++ ) {
        for ( int x = 0; x < 6; x++ ) {
            large.putPixel(x, y, (char)(40 * x), (char)(60 * y), (char)255);
        }
    }
    output.init(3, 2);

    // Action
    ImageProcessing::resize(&large, &output);

    // Assert
    for ( int y = 0; y < 2; y++ ) {
        for ( int x = 0; x < 3; x++ ) {
            EXPECT_EQ(text(output.getPixel(x, y)), "<" + std::to_string(80 * x + 20) + ", " + std::to_string(120 * y + 30) + ", 255>");
        }
    }
}

TEST_F(ImageProcessingTest, given_gamma_when_gammaCorrection_then_levelsFollowThePowerLaw) {
    for ( const double gamma : {1.0, 2.2, 0.5} ) {
        // 1. Arrange
        IndexedColorImageUncompressed levels;
        levels.init(16, 16);
        RGBImageUncompressed colors;
        colors.init(16, 16);
        for ( int i = 0; i < 256; i++ ) {
            levels.putPixel(i % 16, i / 16, (char)i);
            colors.putPixel(i % 16, i / 16, (char)i, (char)(255 - i), (char)255);
        }

        // Action
        ImageProcessing::gammaCorrection(&levels, gamma);
        ImageProcessing::gammaCorrection(&colors, gamma);

        // Assert
        for ( int i = 0; i < 256; i++ ) {
            const double expected = 255 * std::pow(i / 255.0, 1 / gamma);
            const double expectedInverse = 255 * std::pow((255 - i) / 255.0, 1 / gamma);
            const RGBPixel color = take(colors.getPixel(i % 16, i / 16));
            EXPECT_NEAR((double)(unsigned char)levels.getPixel(i % 16, i / 16), expected, 1.0);
            EXPECT_NEAR((double)(color.getR() & 0xFF), expected, 1.0);
            EXPECT_NEAR((double)(color.getG() & 0xFF), expectedInverse, 1.0);
            EXPECT_EQ(color.getB(), (char)255);
        }
    }
}

/**
Distances relative to the diagonal, with two inside pixels: (1, 1) and
(6, 4). The pixel (3, 0) is under the threshold.
*/
TEST_F(ImageProcessingTest, given_insidePixels_when_processDistanceField_then_nearestDistanceIsStored) {
    // 1. Arrange
    RGBImageUncompressed shape;
    fillConstant(shape, 8, 6, 0, 0, 0);
    shape.putPixel(1, 1, (char)100, (char)100, (char)100);
    shape.putPixel(6, 4, (char)255, (char)45, (char)0);
    shape.putPixel(3, 0, (char)99, (char)99, (char)99);
    IndexedColorImageUncompressed direct;
    direct.init(8, 6);
    IndexedColorImageUncompressed optimized;
    optimized.init(8, 6);

    // Action
    const bool isDirectDone = ImageProcessing::processDistanceField(&shape, &direct, 100);
    const bool isOptimizedDone =
        ImageProcessing::processDistanceFieldWithArray(&shape, &optimized, 100);

    // Assert
    EXPECT_TRUE(isDirectDone);
    EXPECT_TRUE(isOptimizedDone);
    for ( int y = 0; y < 6; y++ ) {
        for ( int x = 0; x < 8; x++ ) {
            const double distance =
                std::min(std::hypot(x - 1, y - 1), std::hypot(x - 6, y - 4));
            EXPECT_NEAR((double)(unsigned char)direct.getPixel(x, y), 255 * distance / 10, 1.0);
        }
    }
    EXPECT_EQ(bytesOf(optimized), bytesOf(direct));
    EXPECT_EQ(direct.getPixel(6, 4), 0);
}

TEST_F(ImageProcessingTest, given_noInsidePixels_when_processDistanceField_then_distanceIsTheMaximum) {
    // 1. Arrange
    IndexedColorImageUncompressed direct;
    direct.init(4, 3);
    IndexedColorImageUncompressed optimized;
    optimized.init(4, 3);

    // Action
    ImageProcessing::processDistanceField(&image, &direct, 255);
    ImageProcessing::processDistanceFieldWithArray(&image, &optimized, 255);

    // Assert
    EXPECT_EQ(bytesOf(direct), std::vector<char>(12, (char)255));
    EXPECT_EQ(bytesOf(optimized), std::vector<char>(12, (char)255));
}

TEST_F(ImageProcessingTest, given_imagesThatDoNotMatch_when_processDistanceField_then_itIsReported) {
    // 1. Arrange
    IndexedColorImageUncompressed narrow;
    narrow.init(3, 3);
    IndexedColorImageUncompressed low;
    low.init(4, 2);

    // Action / Assert
    EXPECT_FALSE(ImageProcessing::processDistanceField(nullptr, &narrow, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceField(&image, nullptr, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceField(&image, &narrow, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceField(&image, &low, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceFieldWithArray(nullptr, &narrow, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceFieldWithArray(&image, nullptr, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceFieldWithArray(&image, &narrow, 1));
    EXPECT_FALSE(ImageProcessing::processDistanceFieldWithArray(&image, &low, 1));
}
