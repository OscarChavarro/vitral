#include <gtest/gtest.h>
#include <memory>
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibFramebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibInput.h"

namespace {
class XlibFramebufferTest : public ::testing::Test {
protected:
    XlibFramebuffer surface;
    void SetUp() override
    {
        std::unique_ptr<Display, int (*)(Display*)> probe(XOpenDisplay(nullptr), XCloseDisplay);
        if (!probe) GTEST_SKIP() << "An X display is required (use xvfb-run)";
        ASSERT_TRUE(surface.open(nullptr, "320x200+0+0", "fixed", "Vitral framebuffer tests"));
        ASSERT_TRUE(surface.waitMapped());
    }
    uint32_t at(int x, int y)
    {
        uint32_t rgb = 0;
        EXPECT_TRUE(surface.readImage(x, y, 1, 1, &rgb));
        return rgb;
    }
};
}

TEST_F(XlibFramebufferTest, DrawingHonorsClipAndNativeWritesSurviveSubsequentDrawing)
{
    surface.beginDrawing();
    surface.fillRectangle(0, 0, surface.width(), surface.height(), 0);
    surface.setClip(2, 2, 3, 3);
    surface.fillRectangle(0, 0, 10, 10, 0xff0000);
    surface.pixel(1, 1, 0xffffff);
    surface.endDrawing();
    EXPECT_EQ(0u, at(1, 1));
    EXPECT_EQ(0xff0000u, at(2, 2));
    EXPECT_EQ(0xff0000u, at(4, 4));
    EXPECT_EQ(0u, at(5, 5));
    surface.resetClip();
    surface.putNativePixel(8, 8, surface.native(0x00ff00));
    surface.putNativePixel(9, 8, surface.native(0x0000ff));
    surface.line(0, 10, 10, 10, 0xffffff);
    surface.flush();
    EXPECT_EQ(0x00ff00u, at(8, 8));
    EXPECT_EQ(0x0000ffu, at(9, 8));
    EXPECT_EQ(0xffffffu, at(5, 10));
}

TEST_F(XlibFramebufferTest, ImageRoundTripsBeforeAndAfterReadingMirror)
{
    const uint32_t image[] = {0xff0000, 0x00ff00, 0x0000ff, 0xffffff};
    surface.putImage(2, 2, 2, 2, image);
    uint32_t output[4] = {};
    ASSERT_TRUE(surface.readImage(2, 2, 2, 2, output));
    for (int i = 0; i < 4; ++i) EXPECT_EQ(image[i], output[i]);
    surface.setClip(3, 2, 1, 2);
    const uint32_t replacement[] = {0, 0, 0, 0};
    surface.putImage(2, 2, 2, 2, replacement);
    surface.resetClip();
    ASSERT_TRUE(surface.readImage(2, 2, 2, 2, output));
    EXPECT_EQ(image[0], output[0]); EXPECT_EQ(0u, output[1]);
    EXPECT_EQ(image[2], output[2]); EXPECT_EQ(0u, output[3]);
    ASSERT_TRUE(surface.readImage(-1, -1, 2, 2, output));
    EXPECT_EQ(0u, output[0]); EXPECT_EQ(0u, output[1]); EXPECT_EQ(0u, output[2]);
    EXPECT_FALSE(surface.readImage(0, 0, 1, 1, nullptr));
}

TEST_F(XlibFramebufferTest, NativeAreaSaveAndRestoreWorksWithAndWithoutMirror)
{
    surface.fillRectangle(2, 2, 2, 2, 0xff0000);
    uint32_t saved[4] = {};
    surface.readNativeArea(2, 2, 2, 2, saved);
    for (uint32_t value : saved) EXPECT_EQ(surface.native(0xff0000), value);
    surface.writeNativeArea(4, 4, 2, 2, saved);
    EXPECT_EQ(0xff0000u, at(4, 4));
    surface.readNativeArea(4, 4, 2, 2, saved);
    surface.writeNativeArea(6, 6, 2, 2, saved);
    EXPECT_EQ(0xff0000u, at(7, 7));
}

TEST_F(XlibFramebufferTest, ResizingPreservesContentAndClearsNewArea)
{
    surface.pixel(5, 5, 0xff0000);
    surface.putNativePixel(6, 6, surface.native(0x00ff00));
    EXPECT_FALSE(surface.resize(0, 10));
    EXPECT_FALSE(surface.resize(surface.width(), surface.height()));
    ASSERT_TRUE(surface.resize(400, 240));
    EXPECT_EQ(0xff0000u, at(5, 5));
    EXPECT_EQ(0x00ff00u, at(6, 6));
    EXPECT_EQ(0u, at(399, 239));
    surface.close();
    surface.close();
    EXPECT_FALSE(surface.isOpen());
    EXPECT_FALSE(surface.resize(20, 20));
}

TEST_F(XlibFramebufferTest, TextWidthCountsUtf8CharactersAndMalformedBytes)
{
    EXPECT_EQ(0, surface.textWidth("", -1));
    EXPECT_EQ(surface.fontWidth() * 3, surface.textWidth("a\xc3\xa9z", -1));
    EXPECT_EQ(surface.fontWidth(), surface.textWidth("\xe2\x82\xac", -1));
    EXPECT_EQ(surface.fontWidth(), surface.textWidth("\xf0\x9f\x98\x80", -1));
    EXPECT_EQ(surface.fontWidth() * 2, surface.textWidth("\x80z", -1));
    EXPECT_EQ(surface.fontWidth() * 2, surface.textWidth("abcd", 2));
}
