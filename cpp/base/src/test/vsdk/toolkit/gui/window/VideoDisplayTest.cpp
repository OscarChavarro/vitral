#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/VideoDisplay.h"
#include "vsdk/toolkit/gui/window/VideoDisplays.h"

namespace
{
/**
A desktop of 1024x768 at 60 Hz with five modes, added without order and with one of them twice
*/
VideoDisplay displayWithModes()
{
    VideoDisplay display(0, 0, DisplayMode(1024, 768, 60, 1), 0, 0);
    const int modes[][3] = {{800, 600, 60}, {1024, 768, 60}, {800, 600, 75}, {1024, 600, 60}, {800, 600, 60},
                            {640, 480, 60}};
    for (const auto &mode : modes)
    {
        display.addMode(DisplayMode(mode[0], mode[1], mode[2], 2));
    }
    return display;
}

void expectMode(const DisplayMode &mode, int width, int height, int refreshRate)
{
    EXPECT_EQ(width, mode.getWidth());
    EXPECT_EQ(height, mode.getHeight());
    EXPECT_EQ(refreshRate, mode.getRefreshRate());
}
}

TEST(VideoDisplayTest, given_modes_when_addingThem_then_theyGoFromTheLargestAndTheFastestOnce)
{
    // Arrange
    const VideoDisplay display = displayWithModes();

    // Assert
    ASSERT_EQ(5, display.getModeCount());
    expectMode(display.getMode(0), 1024, 768, 60);
    expectMode(display.getMode(1), 1024, 600, 60);
    expectMode(display.getMode(2), 800, 600, 75);
    expectMode(display.getMode(3), 800, 600, 60);
    expectMode(display.getMode(4), 640, 480, 60);
    EXPECT_EQ(2UL, display.getMode(4).getDriverMode());
}

TEST(VideoDisplayTest, given_theCurrentMode_when_addingALargerOne_then_itIsStillTheSame)
{
    // Arrange
    VideoDisplay display = displayWithModes();
    display.setCurrent(3);

    // Action
    display.addMode(DisplayMode(1280, 1024, 60, 2));
    display.addMode(DisplayMode(320, 200, 60, 2));

    // Assert
    EXPECT_EQ(4, display.getCurrent());
    expectMode(display.getCurrentMode(), 800, 600, 60);
}

TEST(VideoDisplayTest, given_aFullList_when_addingAMode_then_itIsLeftOut)
{
    // Arrange
    VideoDisplay display;
    const int most = VideoDisplay::MAX_MODES;
    for (int i = 0; i < most; i++)
    {
        display.addMode(DisplayMode(1000 - i, 600, 60, 0));
    }

    // Action
    display.addMode(DisplayMode(2000, 600, 60, 0));

    // Assert
    EXPECT_EQ(most, display.getModeCount());
    EXPECT_EQ(1000, display.getMode(0).getWidth());
}

TEST(VideoDisplayTest, given_aSize_when_lookingForAMode_then_isTheSmallestThatHoldsIt)
{
    // Arrange: the size and the rate that are asked, and the index of the mode
    const VideoDisplay display = displayWithModes();
    const int cases[][4] = {{800, 600, 0, 3},   {800, 600, 75, 2}, {700, 500, 0, 3},  {801, 601, 0, 0},
                            {1000, 600, 0, 1},  {1024, 700, 0, 0}, {100, 100, 0, 4},  {2000, 100, 0, -1},
                            {100, 2000, 0, -1}};
    for (const auto &c : cases)
    {
        // Action / Assert
        EXPECT_EQ(c[3], display.getClosestMode(c[0], c[1], c[2])) << c[0] << "x" << c[1] << " " << c[2];
    }
}

TEST(VideoDisplaysTest, given_displays_when_lookingForAPoint_then_isTheOneThatHoldsItOrTheClosest)
{
    // Arrange: the second one is at the right of the first one
    VideoDisplays displays;
    EXPECT_EQ(-1, displays.getIndexForPoint(10, 10));
    displays.add(VideoDisplay(0, 0, DisplayMode(1024, 768, 60, 0), 0, 0));
    displays.add(VideoDisplay(1024, 0, DisplayMode(800, 600, 60, 0), 3, 7));

    // Action / Assert
    EXPECT_EQ(0, displays.getIndexForPoint(1023, 767));
    EXPECT_EQ(1, displays.getIndexForPoint(1024, 0));
    EXPECT_EQ(1, displays.getIndexForPoint(1700, 700));
    EXPECT_EQ(0, displays.getIndexForPoint(-50, 10));
    EXPECT_EQ(3, displays.get(1).getScreen());
    EXPECT_EQ(7UL, displays.get(1).getOutput());
}

TEST(VideoDisplaysTest, given_anIndex_when_readingItsBounds_then_onlyTheOnesOfADisplayAreGiven)
{
    // Arrange
    VideoDisplays displays;
    displays.add(VideoDisplay(1024, 20, DisplayMode(800, 600, 60, 0), 0, 0));
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    // Action / Assert
    EXPECT_TRUE(displays.getBounds(0, x, y, width, height));
    EXPECT_EQ(1024, x);
    EXPECT_EQ(20, y);
    EXPECT_EQ(800, width);
    EXPECT_EQ(600, height);
    width = 0;
    EXPECT_TRUE(displays.getCurrentMode(0, width, height));
    EXPECT_EQ(800, width);
    EXPECT_FALSE(displays.getBounds(1, x, y, width, height));
    EXPECT_FALSE(displays.getCurrentMode(-1, width, height));
}

TEST(VideoDisplaysTest, given_tooManyDisplays_when_addingThem_then_theLastOnesAreLeftOut)
{
    // Arrange
    VideoDisplays displays;
    const int most = VideoDisplays::MAX_DISPLAYS;

    // Action
    for (int i = 0; i < most + 2; i++)
    {
        displays.add(VideoDisplay(100 * i, 0, DisplayMode(100, 100, 60, 0), 0, 0));
    }

    // Assert
    EXPECT_EQ(most, displays.getCount());
}
