#include <gtest/gtest.h>
#include <X11/Xutil.h>
#include "vsdk/toolkit/gui/XFontSelection.h"
#include "vsdk/toolkit/render/xlib/XlibColorPalette.h"

namespace {
class XtDisplayTest : public ::testing::Test {
protected:
    Display* display = nullptr;
    Colormap map = None;
    void SetUp() override
    {
        display = XOpenDisplay(nullptr);
        if (!display) GTEST_SKIP() << "An X display is required (use xvfb-run)";
    }
    void TearDown() override
    {
        if (display) {
            XlibColorPalette::releaseDisplay(display);
            if (map != None) XFreeColormap(display, map);
            XCloseDisplay(display);
        }
    }
};
}

TEST_F(XtDisplayTest, FontSelectionUsesAvailableFontsAndFallsBack)
{
    EXPECT_FALSE(XFontSelection::exists(nullptr, "fixed"));
    EXPECT_FALSE(XFontSelection::exists(display, nullptr));
    EXPECT_FALSE(XFontSelection::exists(display, "vitral-no-such-font"));
    EXPECT_TRUE(XFontSelection::exists(display, "fixed"));
    EXPECT_EQ(nullptr, XFontSelection::createFontSet(nullptr, nullptr));
    const char* patterns[] = {"vitral-no-such-font", "fixed", nullptr};
    XFontSet font = XFontSelection::createFontSet(display, patterns);
    ASSERT_NE(nullptr, font);
    XFreeFontSet(display, font);
    font = XFontSelection::createFontSet(display, nullptr);
    ASSERT_NE(nullptr, font);
    XFreeFontSet(display, font);
    for (bool bold : {false, true}) {
        font = XFontSelection::createSansFontSet(display, 14, bold);
        ASSERT_NE(nullptr, font);
        XFreeFontSet(display, font);
    }
}

TEST_F(XtDisplayTest, IndexedPaletteAllocatesCachesAndReadsColors)
{
    XVisualInfo info = {};
    if (!XMatchVisualInfo(display, DefaultScreen(display), 8, PseudoColor, &info))
        GTEST_SKIP() << "Requires an 8-bit PseudoColor visual (xvfb-run -s '-screen 0 640x480x8')";
    map = XCreateColormap(display, RootWindow(display, info.screen), info.visual, AllocNone);
    XlibColorPalette::setColormap(display, info.visual, map);
    auto* palette = XlibColorPalette::forVisual(display, info.visual);
    unsigned long green = palette->rgbToPixel(0, 255, 0);
    EXPECT_EQ(green, palette->rgbToPixel(0, 255, 0));
    int rgb[3] = {};
    palette->refreshColors();
    palette->pixelToRgb(green, rgb);
    EXPECT_EQ(0, rgb[0]); EXPECT_EQ(255, rgb[1]); EXPECT_EQ(0, rgb[2]);
    unsigned long red = palette->rgbToPixel(255, 0, 0, 1, 2);
    palette->pixelToRgb(red, rgb);
    EXPECT_EQ(255, rgb[0]); EXPECT_EQ(0, rgb[1]); EXPECT_EQ(0, rgb[2]);
    palette->pixelToRgb(256, rgb);
    EXPECT_EQ(0, rgb[0]); EXPECT_EQ(0, rgb[1]); EXPECT_EQ(0, rgb[2]);
}

TEST_F(XtDisplayTest, FullIndexedColormapUsesNearestExistingCell)
{
    XVisualInfo info = {};
    if (!XMatchVisualInfo(display, DefaultScreen(display), 8, PseudoColor, &info))
        GTEST_SKIP() << "Requires an 8-bit PseudoColor visual";
    map = XCreateColormap(display, RootWindow(display, info.screen), info.visual, AllocAll);
    XColor colors[256] = {};
    for (int i = 0; i < 256; ++i) {
        colors[i].pixel = i;
        colors[i].flags = DoRed | DoGreen | DoBlue;
        colors[i].red = i == 7 ? 0 : 65535;
        colors[i].green = i == 7 ? 65535 : 0;
    }
    XStoreColors(display, map, colors, 256);
    XlibColorPalette::setColormap(display, info.visual, map);
    auto* palette = XlibColorPalette::forVisual(display, info.visual);
    EXPECT_EQ(7ul, palette->rgbToPixel(0, 255, 0));
    EXPECT_EQ(0ul, palette->rgbToPixel(255, 0, 0));
    EXPECT_EQ(7ul, palette->rgbToPixel(0, 255, 0));
}
