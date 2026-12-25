#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The tabbed side panel of the framebuffer GUI: its tabs and pages, the buttons chosen, the sections that collapse and
the pages taller than their room.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;

// A panel of 200 x 300 pixels at (100, 50). The room of its page goes from (106, 83) to (294, 344)
class FramebufferSidePanelTest : public ::testing::Test {
protected:
    MemoryFramebuffer surface;
    FramebufferTheme theme;
    FramebufferSidePanel panel;

    FramebufferSidePanelTest() : surface(640, 480), theme(FramebufferTheme::decwindows(2)) {}

    void SetUp() override {
        ASSERT_EQ(0, panel.addTab("Create"));
        ASSERT_EQ(1, panel.addTab("Edit"));
        panel.addSection(0, "Solids");
        panel.addButton(0, "Sphere", 10);
        panel.addButton(0, "Cone", 11);
        panel.addSection(0, "Lights", false);
        panel.addButton(0, "Omni", 12);
        panel.addText(1, "two\nlines");
        panel.addButton(1, "Delete", 20);
        show();
    }
    void TearDown() override { EXPECT_EQ(0, surface.getNesting()); }

    void show() {
        panel.layout(surface, theme, 100, 50, 200, 300);
        surface.getTexts().clear();
        panel.draw();
    }
    bool isShown(const char *text) {
        surface.getTexts().clear();
        panel.draw();
        return surface.find(text) != nullptr;
    }
    int yOf(const char *text) {
        return isShown(text) ? surface.find(text)->y : -1;
    }
    // Clicks on the last place where a text was drawn
    void click(const char *text) {
        ASSERT_TRUE(isShown(text)) << text;
        const int x = surface.find(text)->x + 3;
        const int y = surface.find(text)->y + 6;
        EXPECT_TRUE(panel.mouseEvent(press(x, y)));
        EXPECT_TRUE(panel.mouseEvent(release(x, y)));
    }
    // A page with 20 buttons of 28 pixels and gaps of 4: 644 pixels for a room of 261
    void fillTallPage() {
        panel.clearPage(0);
        for (int i = 0; i < 20; i++) {
            panel.addButton(0, java::String("B") + java::String::valueOf(i), 100 + i);
        }
        show();
    }
};
}

TEST_F(FramebufferSidePanelTest, given_aPage_when_drawingThePanel_then_stacksItsVisibleEntries) {
    // Assert
    EXPECT_EQ(2, panel.tabCount());
    EXPECT_EQ(0, panel.getSelectedTab());
    ASSERT_TRUE(isShown("Sphere"));
    EXPECT_EQ(surface.find("Create")->y, surface.find("Edit")->y);
    EXPECT_LT(surface.find("Create")->x, surface.find("Edit")->x);
    EXPECT_LT(surface.find("Create")->y, surface.find("Solids")->y);
    // A section title takes 24 pixels, a button 28, and there are 4 between them
    EXPECT_EQ(83 + 4 + 3, surface.find("Solids")->y);
    EXPECT_EQ(83 + 4 + 24 + 4 + 6, surface.find("Sphere")->y);
    EXPECT_EQ(surface.find("Sphere")->y + 32, surface.find("Cone")->y);
    // Lights is collapsed, and the page of the other tab is not shown
    EXPECT_TRUE(isShown("Lights"));
    EXPECT_FALSE(isShown("Omni"));
    EXPECT_FALSE(isShown("Delete"));
    EXPECT_EQ(640 * 480 - 200 * 300, surface.count(0, 0, 640, 480, BACKGROUND));
}

TEST_F(FramebufferSidePanelTest, given_aButton_when_clickingIt_then_itsTagIsChosenOnce) {
    // Action / Assert
    EXPECT_EQ(-1, panel.takeChosen());
    click("Cone");
    EXPECT_EQ(11, panel.takeChosen());
    EXPECT_EQ(-1, panel.takeChosen());
    // Pressed, the text moves; out of the button, it is released without choosing it
    const int x = surface.find("Cone")->x;
    const int y = surface.find("Cone")->y;
    panel.mouseEvent(press(x, y));
    EXPECT_EQ(y + 1, surface.find("Cone")->y);
    EXPECT_TRUE(panel.mouseEvent(motion(x, y + 100)));
    EXPECT_EQ(y, surface.find("Cone")->y);
    EXPECT_TRUE(panel.mouseEvent(motion(x, y)));
    EXPECT_EQ(y + 1, surface.find("Cone")->y);
    panel.mouseEvent(motion(5, 5));
    EXPECT_TRUE(panel.mouseEvent(release(5, 5)));
    EXPECT_EQ(-1, panel.takeChosen());
    // Another button of the mouse
    panel.mouseEvent(press(x, y));
    panel.mouseEvent(release(x, y, 3));
    EXPECT_EQ(-1, panel.takeChosen());
    EXPECT_TRUE(panel.mouseEvent(press(x, y, 3)));
    EXPECT_TRUE(panel.mouseEvent(release(x, y, 3)));
    EXPECT_EQ(-1, panel.takeChosen());
}

TEST_F(FramebufferSidePanelTest, given_thePointer_when_moving_then_reportsTheTagUnderItAndTheEventsOfThePanel) {
    // 1. Arrange
    const int x = surface.find("Sphere")->x;
    const int y = surface.find("Sphere")->y;

    // Action / Assert
    EXPECT_EQ(-1, panel.getHovered());
    EXPECT_TRUE(panel.mouseEvent(motion(x, y)));
    EXPECT_EQ(10, panel.getHovered());
    // A section title has no tag, nor the margin of the page nor the gap between two entries
    EXPECT_TRUE(panel.mouseEvent(motion(x, surface.find("Solids")->y)));
    EXPECT_EQ(-1, panel.getHovered());
    panel.mouseEvent(motion(107, y));
    EXPECT_EQ(-1, panel.getHovered());
    panel.mouseEvent(motion(x, 83 + 4 + 24 + 2));
    EXPECT_EQ(-1, panel.getHovered());
    EXPECT_FALSE(panel.mouseEvent(motion(20, y)));
    EXPECT_FALSE(panel.mouseEvent(press(20, y)));
    EXPECT_FALSE(panel.mouseEvent(release(20, y)));
    EXPECT_FALSE(panel.mouseEvent(wheel(20, y, 1)));
    // The room below the entries is of the panel, and a page that fits does not scroll
    EXPECT_TRUE(panel.mouseEvent(press(x, 330)));
    EXPECT_TRUE(panel.mouseEvent(wheel(x, y, 1)));
    EXPECT_EQ(y, yOf("Sphere"));
    FramebufferEvent resized;
    resized.setType(FramebufferEvent::Type::Resized);
    EXPECT_FALSE(panel.mouseEvent(resized));
}

TEST_F(FramebufferSidePanelTest, given_sectionTitles_when_clickingThem_then_showAndHideTheirEntries) {
    // 1. Arrange
    const int lights = yOf("Lights");

    // Action / Assert
    click("Lights");
    EXPECT_TRUE(isShown("Omni"));
    click("Solids");
    EXPECT_FALSE(isShown("Sphere"));
    EXPECT_FALSE(isShown("Cone"));
    // Lights goes up the room of the two buttons
    EXPECT_EQ(lights - 2 * 32, yOf("Lights"));
    click("Omni");
    EXPECT_EQ(12, panel.takeChosen());
    click("Solids");
    EXPECT_EQ(lights, yOf("Lights"));
    EXPECT_TRUE(isShown("Cone"));
}

TEST_F(FramebufferSidePanelTest, given_tabs_when_selectingThem_then_changeThePageAndReportIt) {
    // Action / Assert
    click("Create");
    EXPECT_FALSE(panel.takeTabChanged());
    click("Edit");
    EXPECT_EQ(1, panel.getSelectedTab());
    EXPECT_TRUE(panel.takeTabChanged());
    EXPECT_FALSE(panel.takeTabChanged());
    EXPECT_FALSE(isShown("Sphere"));
    ASSERT_TRUE(isShown("two"));
    EXPECT_EQ(surface.find("two")->y + 16, surface.find("lines")->y);
    // A text is not a button
    click("lines");
    EXPECT_EQ(-1, panel.takeChosen());
    // From the program it is not reported
    panel.selectTab(0);
    EXPECT_TRUE(isShown("Sphere"));
    panel.selectTab(7);
    panel.selectTab(-1);
    EXPECT_EQ(0, panel.getSelectedTab());
    EXPECT_FALSE(panel.takeTabChanged());
}

TEST_F(FramebufferSidePanelTest, given_aNarrowPanel_when_layingItOut_then_theTabsWrap) {
    // Action
    panel.layout(surface, theme, 100, 50, 100, 300);
    surface.getTexts().clear();
    panel.draw();

    // Assert
    EXPECT_EQ(surface.find("Create")->x, surface.find("Edit")->x);
    EXPECT_EQ(surface.find("Create")->y + 26, surface.find("Edit")->y);
    // The width for a page grows with its characters and leaves room for the bar
    const int width = FramebufferSidePanel::preferredWidth(surface, theme, 12);
    EXPECT_GE(width, 12 * 8 + 8);
    EXPECT_EQ(8, FramebufferSidePanel::preferredWidth(surface, theme, 13) - width);
}

TEST_F(FramebufferSidePanelTest, given_aTallPage_when_usingTheWheel_then_scrollsBetweenItsEnds) {
    // 1. Arrange
    fillTallPage();
    const int first = yOf("B0");
    EXPECT_FALSE(isShown("B19"));

    // Action / Assert
    // Two buttons in each step
    EXPECT_TRUE(panel.mouseEvent(wheel(150, 200, 1)));
    EXPECT_EQ(first, yOf("B2"));
    EXPECT_FALSE(isShown("B0"));
    panel.mouseEvent(wheel(150, 200, 50));
    // The end of the page: the last button over its gap, at the bottom of the room
    EXPECT_EQ(344 - 4 - 28 + 6, yOf("B19"));
    click("B19");
    EXPECT_EQ(119, panel.takeChosen());
    panel.mouseEvent(wheel(150, 200, -50));
    EXPECT_EQ(first, yOf("B0"));
    // Entries cut by the room are drawn only inside of it
    EXPECT_EQ(640 * 480 - 200 * 300, surface.count(0, 0, 640, 480, BACKGROUND));
}

TEST_F(FramebufferSidePanelTest, given_aTallPage_when_usingItsBar_then_scrollsByPagesOrFollowsTheSlider) {
    // 1. Arrange
    fillTallPage();
    const int first = yOf("B0");
    // The bar takes the last 14 pixels of the room, and its slider 261 * 261 / 644 = 105 of its height
    const int barX = 294 - 7;

    // Action / Assert
    EXPECT_TRUE(panel.mouseEvent(press(barX, 340)));
    EXPECT_TRUE(panel.mouseEvent(release(barX, 340)));
    EXPECT_EQ(first + 8 * 32 - 261, yOf("B8"));
    panel.mouseEvent(press(barX, 84));
    panel.mouseEvent(release(barX, 84));
    EXPECT_EQ(first, yOf("B0"));
    // The slider goes to the end with the other 156 pixels, and does not choose the button where it is released
    EXPECT_TRUE(panel.mouseEvent(press(barX, 83 + 50)));
    EXPECT_TRUE(panel.mouseEvent(motion(150, 83 + 50 + 78)));
    EXPECT_NEAR(first + 6 * 32 - (644 - 261) / 2.0, yOf("B6"), 1.0);
    EXPECT_TRUE(panel.mouseEvent(motion(150, 83 + 50 + 156)));
    EXPECT_EQ(344 - 4 - 28 + 6, yOf("B19"));
    EXPECT_TRUE(panel.mouseEvent(release(150, 200)));
    panel.mouseEvent(motion(150, 100));
    EXPECT_EQ(344 - 4 - 28 + 6, yOf("B19"));
    EXPECT_EQ(-1, panel.takeChosen());
    // The scroll of a page stays while another one is shown, and is reduced when the page gets shorter
    panel.selectTab(1);
    panel.selectTab(0);
    EXPECT_TRUE(isShown("B19"));
    panel.clearPage(0);
    panel.addButton(0, "Alone", 1);
    show();
    EXPECT_EQ(first, yOf("Alone"));
}

TEST_F(FramebufferSidePanelTest, given_theFlatTheme_when_drawingATallPage_then_theSelectedTabIsInverseAndTheBarOutlined) {
    // 1. Arrange
    fillTallPage();
    const FramebufferTheme flat = FramebufferTheme::monochrome();

    // Action
    panel.layout(surface, flat, 100, 50, 200, 300);
    panel.draw();

    // Assert
    EXPECT_EQ(flat.getArmedText(), surface.find("Create")->color);
    EXPECT_EQ(flat.getText(), surface.find("Edit")->color);
    // The outline of the bar at the bottom of the room, that the slider does not reach
    EXPECT_EQ(flat.getOutline(), surface.nativePixel(300 - 3 - 1 - 5, 350 - 3 - 1 - 1));
}

TEST_F(FramebufferSidePanelTest, given_tabsThatDoNotExist_when_addingEntries_then_areIgnored) {
    // Action
    panel.addButton(5, "Lost", 1);
    panel.addSection(-1, "Lost");
    panel.addText(2, "Lost");
    panel.clearPage(9);
    show();

    // Assert
    EXPECT_FALSE(isShown("Lost"));
    EXPECT_TRUE(isShown("Sphere"));
    panel.clear();
    show();
    EXPECT_EQ(0, panel.tabCount());
    EXPECT_EQ(-1, panel.getSelectedTab());
    EXPECT_TRUE(surface.getTexts().empty());
    // Only the panel remains
    EXPECT_TRUE(panel.mouseEvent(press(150, 200)));
    EXPECT_TRUE(panel.mouseEvent(motion(150, 200)));
    EXPECT_EQ(-1, panel.getHovered());
}

TEST(FramebufferSidePanelStateTest, given_noRoom_when_usingThePanel_then_doesNothing) {
    // 1. Arrange
    MemoryFramebuffer surface(100, 100);
    FramebufferSidePanel panel;
    panel.addTab("Tab");
    panel.addTab("Other");
    panel.addButton(0, "Button", 1);

    // Action / Assert
    panel.draw();
    panel.drawPage();
    panel.selectTab(1);
    EXPECT_EQ(1, panel.getSelectedTab());
    EXPECT_FALSE(panel.mouseEvent(press(1, 1)));
    panel.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 0, 0);
    panel.draw();
    panel.drawPage();
    EXPECT_EQ(100 * 100, surface.count(0, 0, 100, 100, BACKGROUND));
}
