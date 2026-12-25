#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferToolBar.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The row of icon buttons of the framebuffer GUI. With the thickness of 2 of its theme a button takes 42 pixels: two
text lines, the shadows and a margin of 3 at each side.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;
const int BUTTON = 42;

// Three buttons, two of them with opaque icons of one color, at y = 100
class FramebufferToolBarTest : public ::testing::Test {
protected:
    MemoryFramebuffer surface;
    FramebufferTheme theme;
    FramebufferToolBar bar;

    FramebufferToolBarTest() : surface(640, 300), theme(FramebufferTheme::decwindows(2)) {}

    void SetUp() override {
        const std::vector<uint32_t> red(16 * 16, 0xFFFF0000);
        const std::vector<uint32_t> green(16 * 16, 0xFF00FF00);
        bar.add("Open", 16, 16, red.data());
        bar.add("Save", 16, 16, green.data());
        bar.add("Quit", 0, 0, nullptr);
        ASSERT_EQ(BUTTON + 2 * 4, bar.layout(surface, theme, 0, 100, 400));
        bar.draw();
    }
    void TearDown() override { EXPECT_EQ(0, surface.getNesting()); }

    // The middle of a button of the first row
    static int xOf(int button) { return 4 + button * BUTTON + BUTTON / 2; }
    static const int Y = 100 + 4 + BUTTON / 2;
};
}

TEST_F(FramebufferToolBarTest, given_iconsAndLabels_when_drawingTheBar_then_areCenteredInTheirButtons) {
    // Assert
    EXPECT_EQ(3, bar.count());
    EXPECT_EQ(16 * 16, surface.count(0, 0, 640, 300, 0xFF0000));
    EXPECT_EQ(16 * 16, surface.count(4 + 13, 104 + 13, 16, 16, 0xFF0000));
    EXPECT_EQ(16 * 16, surface.count(4 + BUTTON + 13, 104 + 13, 16, 16, 0x00FF00));
    // Without an icon, the label
    EXPECT_EQ(nullptr, surface.find("Open"));
    ASSERT_NE(nullptr, surface.find("Quit"));
    EXPECT_EQ(4 + 2 * BUTTON + 8, surface.find("Quit")->x);
    EXPECT_EQ(640 * 300 - 400 * 50, surface.count(0, 0, 640, 300, BACKGROUND));
}

TEST_F(FramebufferToolBarTest, given_aClick_when_releasedOnItsButton_then_choosesItOnce) {
    // Action / Assert
    EXPECT_TRUE(bar.mouseEvent(press(xOf(1), Y)));
    // Pressed: its icon moves one pixel
    EXPECT_EQ(16 * 16, surface.count(4 + BUTTON + 14, 104 + 14, 16, 16, 0x00FF00));
    EXPECT_TRUE(bar.mouseEvent(release(xOf(1), Y)));
    EXPECT_EQ(16 * 16, surface.count(4 + BUTTON + 13, 104 + 13, 16, 16, 0x00FF00));
    EXPECT_EQ(1, bar.takeChosen());
    EXPECT_EQ(-1, bar.takeChosen());
    // Released on another button, or with another one of the mouse
    bar.mouseEvent(press(xOf(0), Y));
    EXPECT_TRUE(bar.mouseEvent(motion(xOf(1), Y)));
    EXPECT_EQ(16 * 16, surface.count(4 + 13, 104 + 13, 16, 16, 0xFF0000));
    EXPECT_TRUE(bar.mouseEvent(motion(xOf(0), Y)));
    EXPECT_EQ(16 * 16, surface.count(4 + 14, 104 + 14, 16, 16, 0xFF0000));
    EXPECT_TRUE(bar.mouseEvent(release(xOf(1), Y)));
    EXPECT_EQ(-1, bar.takeChosen());
    bar.mouseEvent(press(xOf(0), Y));
    bar.mouseEvent(release(xOf(0), Y, 3));
    EXPECT_EQ(-1, bar.takeChosen());
}

TEST_F(FramebufferToolBarTest, given_thePointer_when_moving_then_reportsTheButtonUnderItAndTheEventsOfTheBar) {
    // Action / Assert
    EXPECT_EQ(-1, bar.getHovered());
    EXPECT_TRUE(bar.mouseEvent(motion(xOf(1), Y)));
    EXPECT_EQ(1, bar.getHovered());
    // In the bar, after the buttons
    EXPECT_TRUE(bar.mouseEvent(motion(390, Y)));
    EXPECT_EQ(-1, bar.getHovered());
    EXPECT_FALSE(bar.mouseEvent(motion(xOf(1), 200)));
    EXPECT_TRUE(bar.mouseEvent(press(390, Y)));
    EXPECT_TRUE(bar.mouseEvent(release(390, Y)));
    EXPECT_TRUE(bar.mouseEvent(press(xOf(1), Y, 3)));
    EXPECT_FALSE(bar.mouseEvent(press(xOf(1), 200)));
    EXPECT_FALSE(bar.mouseEvent(release(xOf(1), 200)));
    EXPECT_TRUE(bar.mouseEvent(wheel(xOf(1), Y, 1)));
    EXPECT_FALSE(bar.mouseEvent(wheel(xOf(1), 200, 1)));
    EXPECT_EQ(-1, bar.takeChosen());
}

TEST_F(FramebufferToolBarTest, given_aNarrowBand_when_layingItOut_then_wrapsToMoreRows) {
    // Action
    const int height = bar.layout(surface, theme, 0, 100, 2 * BUTTON + 8);
    bar.draw();

    // Assert
    EXPECT_EQ(2 * BUTTON + 8, height);
    EXPECT_EQ(4 + 8, surface.find("Quit")->x);
    bar.mouseEvent(press(10, Y + BUTTON));
    bar.mouseEvent(release(10, Y + BUTTON));
    EXPECT_EQ(2, bar.takeChosen());
}

TEST_F(FramebufferToolBarTest, given_translucentAndLargeIcons_when_drawingThem_then_areBlendedAndReduced) {
    // 1. Arrange
    // The face is 0xC9A994
    const uint32_t half[] = {0x80FF0000};
    const std::vector<uint32_t> wide(64 * 16, 0xFF0000FF);
    const std::vector<uint32_t> tall(8 * 128, 0xFF00FFFF);
    bar.clear();
    EXPECT_EQ(0, bar.count());
    bar.add("Half", 1, 1, half);
    bar.add("Wide", 64, 16, wide.data());
    bar.add("Tall", 8, 128, tall.data());

    // Action
    bar.layout(surface, theme, 0, 100, 400);
    bar.draw();

    // Assert
    // 128 / 255 of the red and the rest of the face
    EXPECT_EQ(1, surface.count(0, 0, 640, 300, 0xE45449));
    // The longest side of an icon takes 32 pixels at most
    EXPECT_EQ(32 * 8, surface.count(4 + BUTTON + 5, 104 + 17, 32, 8, 0x0000FF));
    EXPECT_EQ(32 * 8, surface.count(0, 0, 640, 300, 0x0000FF));
    EXPECT_EQ(2 * 32, surface.count(4 + 2 * BUTTON + 20, 104 + 5, 2, 32, 0x00FFFF));
    EXPECT_EQ(2 * 32, surface.count(0, 0, 640, 300, 0x00FFFF));
}

TEST_F(FramebufferToolBarTest, given_aMonochromeSurface_when_drawingIcons_then_onlyTheDarkOpaquePixelsAreBlack) {
    // 1. Arrange
    // Dark blue, white, a transparent black and yellow
    const uint32_t icon[] = {0xFF000080, 0xFFFFFFFF, 0x20000000, 0xFFFFFF00};
    bar.clear();
    bar.add("Icon", 4, 1, icon);

    // Action
    // Buttons of 32 + 2 + 6 pixels at 3 pixels of the border
    bar.layout(surface, FramebufferTheme::monochrome(), 0, 100, 400);
    bar.draw();

    // Assert
    const int x = 3 + (40 - 4) / 2;
    const int y = 103 + (40 - 1) / 2;
    EXPECT_EQ(0x000000u, surface.nativePixel(x, y));
    EXPECT_EQ(3, surface.count(x + 1, y, 3, 1, 0xFFFFFF));
}

TEST(FramebufferToolBarStateTest, given_noSurfaceOrNoButtons_when_usingTheBar_then_doesNothing) {
    // 1. Arrange
    MemoryFramebuffer surface(100, 100);
    FramebufferToolBar bar;

    // Action / Assert
    bar.draw();
    EXPECT_FALSE(bar.mouseEvent(press(1, 1)));
    EXPECT_EQ(0, bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 100));
    bar.draw();
    EXPECT_EQ(100 * 100, surface.count(0, 0, 100, 100, BACKGROUND));
    EXPECT_EQ(-1, bar.takeChosen());
}
