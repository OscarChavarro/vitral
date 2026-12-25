#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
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

// A dimension grows or stays while the other one shrinks
TEST(ImageProcessingTest, ResizeInOppositeWaysKeepsAConstantImage) {
    // Action / Assert
    expectConstantAfterResize(2, 8, 4, 4);
    expectConstantAfterResize(2, 8, 2, 16);
    expectConstantAfterResize(2, 8, 4, 8);
    expectConstantAfterResize(8, 2, 4, 4);
    expectConstantAfterResize(4, 4, 4, 2);
}

// 49 fractions of 1/49 do not add up to 1
TEST(ImageProcessingTest, ReductionByBlocksKeepsAConstantImage) {
    // Action / Assert
    expectConstantAfterResize(14, 14, 2, 2);
}

VITRAL_TEST_MAIN()
