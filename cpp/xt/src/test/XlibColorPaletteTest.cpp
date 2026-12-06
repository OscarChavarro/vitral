#include <gtest/gtest.h>
#include "vsdk/toolkit/render/xlib/XlibColorPalette.h"

namespace {
class XlibColorPaletteTest : public ::testing::Test {
protected:
    void TearDown() override { XlibColorPalette::releaseDisplay(nullptr); }
};
}

TEST_F(XlibColorPaletteTest, ClassifiesVisualsByTheirMasks)
{
    Visual visual = {};
    EXPECT_FALSE(XlibColorPalette::isIndexed(nullptr));
    EXPECT_TRUE(XlibColorPalette::isIndexed(&visual));
    visual.green_mask = 0xff00;
    EXPECT_FALSE(XlibColorPalette::isIndexed(&visual));
}

TEST_F(XlibColorPaletteTest, PacksClampsAndUnpacksTrueColorChannels)
{
    Visual visual = {};
    visual.red_mask = 0xf800;
    visual.green_mask = 0x07e0;
    visual.blue_mask = 0x001f;
    XlibColorPalette::setColormap(nullptr, &visual, 42);
    XlibColorPalette* palette = XlibColorPalette::forVisual(nullptr, &visual);
    EXPECT_EQ(&visual, palette->getVisual());
    EXPECT_EQ(42ul, palette->getColormap());
    EXPECT_EQ(0xf81ful, palette->rgbToPixel(300, -1, 255));
    EXPECT_EQ(0xf81ful, palette->rgbToPixel(300, -1, 255, 2, 3));
    int rgb[3] = {};
    palette->pixelToRgb(0x7bef, rgb);
    EXPECT_EQ(123, rgb[0]);
    EXPECT_EQ(125, rgb[1]);
    EXPECT_EQ(123, rgb[2]);
    palette->refreshColors();
}

TEST_F(XlibColorPaletteTest, HandlesMissingVisualAndMissingChannel)
{
    XlibColorPalette::setColormap(nullptr, nullptr, 1);
    XlibColorPalette* empty = XlibColorPalette::forVisual(nullptr, nullptr);
    EXPECT_EQ(0ul, empty->rgbToPixel(255, 255, 255));
    int rgb[] = {1, 1, 1};
    empty->pixelToRgb(123, rgb);
    EXPECT_EQ(0, rgb[0]); EXPECT_EQ(0, rgb[1]); EXPECT_EQ(0, rgb[2]);

    Visual visual = {};
    visual.red_mask = 0xff;
    XlibColorPalette::setColormap(nullptr, &visual, 2);
    XlibColorPalette* palette = XlibColorPalette::forVisual(nullptr, &visual);
    palette->pixelToRgb(0x80, rgb);
    EXPECT_EQ(128, rgb[0]); EXPECT_EQ(0, rgb[1]); EXPECT_EQ(0, rgb[2]);
}

TEST_F(XlibColorPaletteTest, ReplacesAndReleasesColormaps)
{
    Visual first = {}, second = {};
    first.red_mask = second.red_mask = 0xff;
    XlibColorPalette::setColormap(nullptr, &first, 7);
    XlibColorPalette::setColormap(nullptr, &second, 7);
    XlibColorPalette::setColormap(nullptr, &first, 7);
    EXPECT_EQ(7ul, XlibColorPalette::forVisual(nullptr, &first)->getColormap());
    XlibColorPalette::setColormap(nullptr, &first, 8);
    EXPECT_EQ(8ul, XlibColorPalette::forVisual(nullptr, &first)->getColormap());
    XlibColorPalette::releaseColormap(nullptr, 7);
    EXPECT_EQ(8ul, XlibColorPalette::forVisual(nullptr, &first)->getColormap());
}
