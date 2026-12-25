#include <string>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

// Black and red on the top row, green and white on the bottom one
static void buildImage(RGBImageUncompressed *image) {
    const char full = (char)255;

    image->init(2, 2);
    image->putPixel(1, 0, full, 0, 0);
    image->putPixel(0, 1, 0, full, 0);
    image->putPixel(1, 1, full, full, full);
}

static void expectColor(ColorRgb *color, double r, double g, double b) {
    EXPECT_NEAR(color->r(), r, 1.0e-12);
    EXPECT_NEAR(color->g(), g, 1.0e-12);
    EXPECT_NEAR(color->b(), b, 1.0e-12);
    delete color;
}

static ColorRgb nearest(const Image &image, double x, double y)
{
    return take(image.getColorRgbNearest(x, y));
}

static void expectColor(const ColorRgb &color, double r, double g, double b)
{
    EXPECT_NEAR(color.r(), r, 1.0e-12);
    EXPECT_NEAR(color.g(), g, 1.0e-12);
    EXPECT_NEAR(color.b(), b, 1.0e-12);
}

class ImageTest : public ::testing::Test {
  protected:
    RGBImageUncompressed image;

    void SetUp() override { buildImage(&image); }
};

// Each pixel covers the same part of [0, 1)
TEST_F(ImageTest, NearestColorReachesEveryPixel) {
    // 1. Arrange
    RGBImageUncompressed image;
    buildImage(&image);

    // Action / Assert
    expectColor(image.getColorRgbNearest(0.49, 0.49), 0, 0, 0);
    expectColor(image.getColorRgbNearest(0.51, 0.0), 1, 0, 0);
    expectColor(image.getColorRgbNearest(0.9, 0.49), 1, 0, 0);
    expectColor(image.getColorRgbNearest(0.0, 0.9), 0, 1, 0);
    expectColor(image.getColorRgbNearest(0.99, 0.99), 1, 1, 1);
    expectColor(image.getColorRgbNearest(-0.1, 0.2), 1, 0, 0);
    expectColor(image.getColorRgbNearest(-1.0e-18, -1.0e-18), 1, 1, 1);
}

// The fractional part of -1e-18 is rounded to 1, the place of the first pixel
TEST_F(ImageTest, BiLinearColorAtATinyNegativePositionIsTheFirstPixel) {
    // 1. Arrange
    RGBImageUncompressed image;
    buildImage(&image);
    image.putPixel(0, 0, (char)255, (char)51, 0);

    // Action / Assert
    expectColor(image.getColorRgbBiLinear(-1.0e-18, -1.0e-18), 1.0, 0.2, 0.0);
}

/**
With texture coordinates (u, v), the pixel (i, j) is at (i / 2, j / 2).
Between pixels the color is the average of the neighbors, and the image
repeats itself in both directions.
*/
TEST_F(ImageTest, given_position_when_getColorRgbBiLinear_then_neighborsAreWeighted) {
    struct Case {
        double x;
        double y;
        double r;
        double g;
        double b;
    };
    const Case cases[] = {
        {0.0, 0.0, 0.0, 0.0, 0.0},
        {0.5, 0.0, 1.0, 0.0, 0.0},
        {0.0, 0.5, 0.0, 1.0, 0.0},
        {0.5, 0.5, 1.0, 1.0, 1.0},
        {0.25, 0.0, 0.5, 0.0, 0.0},
        {0.75, 0.0, 0.5, 0.0, 0.0},
        {0.0, 0.75, 0.0, 0.5, 0.0},
        {0.125, 0.0, 0.25, 0.0, 0.0},
        {0.25, 0.25, 0.5, 0.5, 0.25},
        {0.5, 0.25, 1.0, 0.5, 0.5},
        {3.5, -1.75, 1.0, 0.5, 0.5},
        {-0.5, -0.5, 1.0, 1.0, 1.0}};
    for ( const Case &testCase : cases ) {
        const double x = testCase.x;
        const double y = testCase.y;
        const double r = testCase.r;
        const double g = testCase.g;
        const double b = testCase.b;
        // Action
        const ColorRgb color = take(image.getColorRgbBiLinear(x, y));

        // Assert
        expectColor(color, r, g, b);
    }
}

TEST_F(ImageTest, given_integerPositions_when_getColorRgbNearest_then_theFirstPixelIsRepeated) {
    // 1. Arrange
    image.putPixel(0, 0, (char)255, (char)51, (char)0);

    // Action
    const ColorRgb color = nearest(image, 0.0, 0.0);
    const ColorRgb repeated = nearest(image, -3.0, 7.0);

    // Assert
    expectColor(color, 1.0, 0.2, 0.0);
    expectColor(repeated, 1.0, 0.2, 0.0);
}

TEST_F(ImageTest, given_colors_when_getPixel8bitGrayScale_then_itIsTheUnsignedAverage) {
    // 1. Arrange
    image.putPixel(0, 0, (char)250, (char)200, (char)30);

    // Action
    const int gray = image.getPixel8bitGrayScale(0, 0) & 0xFF;
    const int white = image.getPixel8bitGrayScale(1, 1) & 0xFF;

    // Assert
    EXPECT_EQ(gray, 160);
    EXPECT_EQ(white, 255);
}

TEST_F(ImageTest, given_image_when_createTestPattern_then_itIsACheckerBoardWithACross) {
    // 1. Arrange
    const std::string expected[] = {
        ".#G#.",
        "#.G.#",
        "RRGRR",
        "#.G.#",
        ".#G#."};
    image.init(5, 5);

    // Action
    image.createTestPattern();

    // Assert
    for ( int y = 0; y < 5; y++ ) {
        std::string row;
        for ( int x = 0; x < 5; x++ ) {
            const std::string pixel = text(image.getPixelRgb(x, y));
            row += pixel == "<0, 0, 0>" ? '.' : pixel == "<255, 255, 255>" ? '#' :
                pixel == "<255, 0, 0>" ? 'R' : pixel == "<0, 255, 0>" ? 'G' : '?';
        }
        EXPECT_EQ(row, expected[y]);
    }
}
