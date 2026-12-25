#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"

static void expectPixel(const Image &image, int x, int y, int r, int g, int b) {
    RGBPixel pixel;

    image.getPixelRgb(x, y, &pixel);
    EXPECT_EQ((int)(unsigned char)pixel.getR(), r);
    EXPECT_EQ((int)(unsigned char)pixel.getG(), g);
    EXPECT_EQ((int)(unsigned char)pixel.getB(), b);
}

TEST(ZBufferTest, FullIntensityDoesNotOverflowToBlack) {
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

VITRAL_TEST_MAIN()
