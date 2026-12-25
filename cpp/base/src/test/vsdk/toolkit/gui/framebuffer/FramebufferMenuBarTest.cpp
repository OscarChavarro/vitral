#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

/**
The menu bar of the framebuffer GUI, driven with the keys and the mouse over a surface in memory: the commands of the
items chosen, the menus shown, and the pixels that come back when they close.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;

const char *MENUBAR = R"json({"menubar": {"type": "menu", "name": "Main", "children": [
    {"type": "menu", "name": "&File", "children": [
        {"type": "item", "name": "&Open\tCtrl+O", "modifiers": ["IDC_OPEN"]},
        {"type": "item", "modifiers": ["SEPARATOR"]},
        {"type": "menu", "name": "&Recent", "children": [
            {"type": "item", "name": "&First", "modifiers": ["IDC_FIRST"]},
            {"type": "item", "name": "&Second", "modifiers": ["IDC_SECOND"]}]},
        {"type": "item", "name": "&Grid", "modifiers": ["IDC_GRID", "CHECKED"]},
        {"type": "item", "name": "&Lost\tDel", "modifiers": ["IDC_LOST", "GRAYED"]},
        {"type": "item", "name": "E&xit", "modifiers": ["IDC_EXIT"]}]},
    {"type": "menu", "name": "&Edit", "children": [
        {"type": "item", "name": "&Undo", "modifiers": ["IDC_UNDO"]},
        {"type": "item", "name": "&Redo", "modifiers": ["IDC_REDO"]}]},
    {"type": "menu", "name": "E&mpty", "children": []},
    {"type": "item", "modifiers": ["SEPARATOR"]},
    {"type": "menu", "name": "&Help", "children": [
        {"type": "item", "name": "&About", "modifiers": ["IDC_ABOUT"]}]}]}})json";

class FramebufferMenuBarTest : public ::testing::Test {
protected:
    MemoryFramebuffer surface;
    Widget widget;
    FramebufferMenuBar bar;
    std::vector<uint32_t> closed;

    FramebufferMenuBarTest() : surface(640, 480) {}

    void SetUp() override {
        ASSERT_TRUE(FramebufferMenuReader::read(MENUBAR, widget));
        bar.setMenu(widget.getMenubar());
        ASSERT_EQ(30, bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 640));
        bar.draw();
        closed = surface.getPixels();
        surface.getTexts().clear();
    }
    void TearDown() override { EXPECT_EQ(0, surface.getNesting()); }

    void key(int keycode, char character = 0) { EXPECT_TRUE(bar.keyPressed(keyOf(keycode, character))); }
    void keys(const std::vector<int> &codes) {
        for (int code : codes) {
            key(code);
        }
    }
    // The command of the item chosen, or an empty text
    std::string chosen() {
        WidgetMenuItem *item = bar.takeChosen();
        return item ? item->getCommandName().c_str() : "";
    }
    // Whether the bar is as before any menu
    bool isClosed() const { return !bar.isActive() && surface.getPixels() == closed; }
    // A mouse event on the last place where a text was drawn
    bool at(FramebufferEvent::Type type, const char *text, int button = 1) {
        const MemoryFramebuffer::DrawnText *drawn = surface.find(text);
        EXPECT_NE(nullptr, drawn) << text;
        return drawn && bar.mouseEvent(mouse(type, drawn->x + 3, drawn->y + 6, button));
    }
    bool wasDrawn(const char *text) const { return surface.find(text) != nullptr; }
};

const FramebufferEvent::Type PRESS = FramebufferEvent::Type::MousePressed;
const FramebufferEvent::Type MOVE = FramebufferEvent::Type::MouseMoved;
const FramebufferEvent::Type RELEASE = FramebufferEvent::Type::MouseReleased;
}

//= The bar ===============================================================

TEST_F(FramebufferMenuBarTest, given_aMenubar_when_layingItOut_then_wrapsAndTheLastMenuGoesToTheRight) {
    // Action
    bar.draw();

    // Assert
    // Each entry has its label and a character at each side, from the margin of 3 pixels
    EXPECT_EQ(3 + 8, surface.find("File")->x);
    EXPECT_EQ(3 + 48 + 8, surface.find("Edit")->x);
    EXPECT_EQ(3 + 48 + 48 + 8, surface.find("Empty")->x);
    EXPECT_EQ(640 - 3 - 48 + 8, surface.find("Help")->x);
    EXPECT_EQ(FramebufferTheme::decwindows(2).getDisabledText(), surface.find("Empty")->color);
    EXPECT_EQ(480 * 640 - 640 * 30, surface.count(0, 0, 640, 480, BACKGROUND));
    // In a narrow bar, Empty and Help go to a second row; the last one keeps its place at the right
    EXPECT_EQ(3 + 24 + 24 + 3, bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 140));
    bar.draw();
    EXPECT_EQ(3 + 8, surface.find("Empty")->x);
    EXPECT_EQ(surface.find("File")->y + 24, surface.find("Empty")->y);
    EXPECT_EQ(140 - 3 - 48 + 8, surface.find("Help")->x);
}

TEST_F(FramebufferMenuBarTest, given_noMenuOrNoSurface_when_usingTheBar_then_ignoresTheEvents) {
    // 1. Arrange
    FramebufferMenuBar unplaced;
    unplaced.setMenu(widget.getMenubar());

    // Action / Assert
    unplaced.draw();
    unplaced.popup(widget.getMenubar(), 0, 0);
    EXPECT_FALSE(unplaced.keyPressed(keyOf(KeyEvent::KEY_F10)));
    EXPECT_FALSE(unplaced.mouseEvent(press(10, 10)));
    EXPECT_FALSE(unplaced.isActive());
    EXPECT_EQ(nullptr, unplaced.takeChosen());
    // Without a menu it takes no room
    bar.setMenu(nullptr);
    EXPECT_EQ(0, bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 640));
    EXPECT_FALSE(bar.keyPressed(keyOf(KeyEvent::KEY_F10)));
    EXPECT_FALSE(bar.mouseEvent(press(10, 10)));
    // With an empty one, a row
    bar.setMenu(static_cast<WidgetMenu *>(widget.getMenubar()->getChildren().get(2)));
    EXPECT_EQ(24 + 3, bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 640));
}

//= Keyboard ==============================================================

TEST_F(FramebufferMenuBarTest, given_theBar_when_noMenuIsPosted_then_onlyF10IsForIt) {
    // Action / Assert
    EXPECT_FALSE(bar.keyPressed(keyOf(KeyEvent::KEY_DOWN)));
    EXPECT_FALSE(bar.keyPressed(keyOf(KeyEvent::KEY_f, 'f')));
    EXPECT_FALSE(bar.isActive());
    key(KeyEvent::KEY_F10);
    EXPECT_TRUE(bar.isActive());
    EXPECT_TRUE(wasDrawn("Open"));
    EXPECT_TRUE(wasDrawn("Ctrl+O"));
    EXPECT_FALSE(wasDrawn("First"));
    key(KeyEvent::KEY_F10);
    EXPECT_TRUE(isClosed());
    EXPECT_EQ("", chosen());
}

TEST_F(FramebufferMenuBarTest, given_aPostedMenu_when_movingWithTheArrows_then_skipsSeparatorsAndGrayedItems) {
    // 1. Arrange
    const int F10 = KeyEvent::KEY_F10;
    const int DOWN = KeyEvent::KEY_DOWN;
    const int UP = KeyEvent::KEY_UP;
    const int ENTER = KeyEvent::KEY_ENTER;
    const struct {
        std::vector<int> pressed;
        const char *command;
    } cases[] = {
        {{F10, ENTER}, "IDC_OPEN"},
        {{F10, DOWN, DOWN, ENTER}, "IDC_GRID"},
        {{F10, DOWN, DOWN, DOWN, ENTER}, "IDC_EXIT"},
        {{F10, DOWN, DOWN, DOWN, DOWN, KeyEvent::KEY_SPACE}, "IDC_OPEN"},
        {{F10, UP, KeyEvent::KEY_NUMENTER}, "IDC_EXIT"},
        {{F10, UP, UP, ENTER}, "IDC_GRID"},
    };

    for (const auto &c : cases) {
        // Action
        keys(c.pressed);

        // Assert
        EXPECT_EQ(c.command, chosen());
        // It is given once, and the pixels under the menu are back
        EXPECT_EQ("", chosen());
        EXPECT_TRUE(isClosed());
    }
}

TEST_F(FramebufferMenuBarTest, given_aSubmenu_when_enteringAndLeavingIt_then_itsItemsAreChosenAndTheParentStays) {
    // Action / Assert
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_DOWN});
    EXPECT_FALSE(wasDrawn("First"));
    const std::vector<uint32_t> parent = surface.getPixels();
    key(KeyEvent::KEY_RIGHT);
    EXPECT_TRUE(wasDrawn("First"));
    EXPECT_NE(parent, surface.getPixels());
    key(KeyEvent::KEY_LEFT);
    EXPECT_EQ(parent, surface.getPixels());
    key(KeyEvent::KEY_ENTER);
    key(KeyEvent::KEY_ESC);
    EXPECT_EQ(parent, surface.getPixels());
    EXPECT_TRUE(bar.isActive());
    keys({KeyEvent::KEY_ENTER, KeyEvent::KEY_DOWN, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_SECOND", chosen());
    EXPECT_TRUE(isClosed());
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_ESC});
    EXPECT_TRUE(isClosed());
}

TEST_F(FramebufferMenuBarTest, given_aPostedMenu_when_movingToTheSides_then_goesAroundTheBar) {
    // Action / Assert
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_RIGHT, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_UNDO", chosen());
    // The first menu is after the last one. Empty posts nothing, but it takes its turn
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_LEFT, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_ABOUT", chosen());
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_LEFT, KeyEvent::KEY_LEFT});
    EXPECT_TRUE(bar.isActive());
    keys({KeyEvent::KEY_ENTER, KeyEvent::KEY_DOWN});
    EXPECT_EQ("", chosen());
    keys({KeyEvent::KEY_LEFT, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_UNDO", chosen());
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_LEFT, KeyEvent::KEY_RIGHT, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_OPEN", chosen());
    EXPECT_TRUE(isClosed());
}

TEST_F(FramebufferMenuBarTest, given_mnemonics_when_typingThem_then_opensTheMenusAndChoosesTheItems) {
    // Action / Assert
    // On the bar, when no menu is open (Empty is the third one)
    keys({KeyEvent::KEY_F10, KeyEvent::KEY_RIGHT, KeyEvent::KEY_RIGHT});
    key(KeyEvent::KEY_NONE, 'z');
    EXPECT_TRUE(bar.isActive());
    key(KeyEvent::KEY_NONE, 'F');
    key(KeyEvent::KEY_NONE, 'r');
    EXPECT_TRUE(wasDrawn("Second"));
    key(KeyEvent::KEY_NONE, 'S');
    EXPECT_EQ("IDC_SECOND", chosen());
    EXPECT_TRUE(isClosed());
    // Letters without an entry and grayed entries do nothing
    key(KeyEvent::KEY_F10);
    key(KeyEvent::KEY_NONE, 'z');
    key(KeyEvent::KEY_NONE, 'l');
    EXPECT_EQ("", chosen());
    EXPECT_TRUE(bar.isActive());
    key(KeyEvent::KEY_NONE, 'x');
    EXPECT_EQ("IDC_EXIT", chosen());
}

//= Mouse =================================================================

TEST_F(FramebufferMenuBarTest, given_theMouse_when_draggingFromTheBarToAnItem_then_choosesIt) {
    // 1. Arrange
    bar.draw();

    // Action / Assert
    // Before a press the bar does not react
    EXPECT_FALSE(at(MOVE, "File"));
    EXPECT_FALSE(at(RELEASE, "File"));
    EXPECT_TRUE(at(PRESS, "File"));
    EXPECT_TRUE(at(MOVE, "Open"));
    EXPECT_TRUE(at(MOVE, "Recent"));
    EXPECT_TRUE(wasDrawn("First"));
    EXPECT_TRUE(at(MOVE, "First"));
    EXPECT_TRUE(at(RELEASE, "First"));
    EXPECT_EQ("IDC_FIRST", chosen());
    EXPECT_TRUE(isClosed());
}

TEST_F(FramebufferMenuBarTest, given_theMouse_when_clickingWithoutDragging_then_theMenuStaysUntilAChoice) {
    // 1. Arrange
    bar.draw();

    // Action / Assert
    at(PRESS, "File");
    EXPECT_TRUE(at(RELEASE, "File"));
    EXPECT_TRUE(bar.isActive());
    // Moving over the bar changes the menu
    at(MOVE, "Edit");
    EXPECT_TRUE(wasDrawn("Undo"));
    at(PRESS, "Undo");
    at(RELEASE, "Redo");
    EXPECT_EQ("IDC_REDO", chosen());
    // A submenu and a grayed item are not chosen; the button of a posted menu closes it
    at(PRESS, "File");
    at(PRESS, "Recent");
    EXPECT_TRUE(at(RELEASE, "Recent"));
    at(PRESS, "Lost");
    EXPECT_TRUE(at(RELEASE, "Lost"));
    EXPECT_EQ("", chosen());
    EXPECT_TRUE(bar.isActive());
    at(PRESS, "File");
    EXPECT_TRUE(isClosed());
}

TEST_F(FramebufferMenuBarTest, given_aPostedMenu_when_pressingOutside_then_closesIt) {
    // 1. Arrange
    bar.draw();

    // Action / Assert
    EXPECT_FALSE(bar.mouseEvent(press(300, 300)));
    at(PRESS, "File");
    at(MOVE, "Recent");
    // Outside, the menus stay while the pointer only moves, and other buttons and the wheel do nothing
    EXPECT_TRUE(bar.mouseEvent(motion(400, 400)));
    EXPECT_TRUE(bar.mouseEvent(press(400, 400, 3)));
    EXPECT_TRUE(bar.mouseEvent(release(400, 400, 3)));
    EXPECT_FALSE(bar.mouseEvent(wheel(400, 400, 1)));
    EXPECT_TRUE(bar.isActive());
    EXPECT_TRUE(bar.mouseEvent(press(400, 400)));
    EXPECT_TRUE(isClosed());
    EXPECT_FALSE(at(PRESS, "File", 3));
    EXPECT_EQ("", chosen());
}

TEST_F(FramebufferMenuBarTest, given_aSubmenu_when_movingToOtherEntries_then_closesItAndPostsItOnceWhileInside) {
    // 1. Arrange
    bar.draw();
    at(PRESS, "File");
    at(MOVE, "Recent");
    const std::vector<uint32_t> open = surface.getPixels();

    // Action / Assert
    surface.getTexts().clear();
    // Still on the same cascade, below Open (24 pixels) and the separator (8): its menu is not posted again
    EXPECT_TRUE(bar.mouseEvent(motion(26, 27 + 3 + 24 + 8 + 12)));
    EXPECT_EQ(open, surface.getPixels());
    EXPECT_FALSE(wasDrawn("First"));
    // The separator closes it
    EXPECT_TRUE(bar.mouseEvent(motion(26, 27 + 3 + 24 + 4)));
    EXPECT_NE(open, surface.getPixels());
    key(KeyEvent::KEY_ESC);
    EXPECT_TRUE(isClosed());
}

//= Popup menus ===========================================================

TEST_F(FramebufferMenuBarTest, given_aPopupMenu_when_usingIt_then_hasTheKeysOfAMenuWithoutItsBar) {
    // 1. Arrange
    WidgetMenu *file = static_cast<WidgetMenu *>(widget.getMenubar()->getChildren().get(0));

    // Action / Assert
    bar.popup(nullptr, 0, 0);
    EXPECT_FALSE(bar.isActive());
    bar.popup(file, 100, 200);
    EXPECT_TRUE(bar.isActive());
    EXPECT_GT(surface.find("Open")->x, 100);
    EXPECT_LT(surface.find("Open")->x, 130);
    // Left and Right do not go to the menus of the bar
    const std::vector<uint32_t> posted = surface.getPixels();
    keys({KeyEvent::KEY_LEFT, KeyEvent::KEY_RIGHT});
    EXPECT_EQ(posted, surface.getPixels());
    keys({KeyEvent::KEY_DOWN, KeyEvent::KEY_DOWN, KeyEvent::KEY_ENTER, KeyEvent::KEY_ENTER});
    EXPECT_EQ("IDC_FIRST", chosen());
    EXPECT_TRUE(isClosed());
    bar.popup(file, 100, 200);
    key(KeyEvent::KEY_ESC);
    EXPECT_TRUE(isClosed());
}

TEST_F(FramebufferMenuBarTest, given_aPopupMenuInACorner_when_postingIt_then_movesInsideTheSurface) {
    // 1. Arrange
    WidgetMenu *file = static_cast<WidgetMenu *>(widget.getMenubar()->getChildren().get(0));
    bar.setMenu(nullptr);
    bar.layout(surface, FramebufferTheme::decwindows(2), 0, 0, 640);

    // Action
    bar.popup(file, 635, 475);

    // Assert
    // Its height: five entries of 24 pixels, a separator of 8 and the margins of 3
    EXPECT_EQ(480 - 134 + 3 + 4, surface.find("Open")->y);
    const int right = surface.find("Ctrl+O")->x + 6 * 8;
    EXPECT_LT(right, 640);
    EXPECT_GT(right, 620);
    // Its submenu goes to its left
    keys({KeyEvent::KEY_DOWN, KeyEvent::KEY_DOWN, KeyEvent::KEY_RIGHT});
    ASSERT_NE(nullptr, surface.find("First"));
    EXPECT_LT(surface.find("First")->x, surface.find("Open")->x);
    EXPECT_TRUE(at(PRESS, "Second"));
    EXPECT_TRUE(at(RELEASE, "Second"));
    EXPECT_EQ("IDC_SECOND", chosen());
    EXPECT_EQ(closed, surface.getPixels());
}

TEST_F(FramebufferMenuBarTest, given_aMenuTallerThanTheSurface_when_postingIt_then_continuesInMoreColumns) {
    // 1. Arrange
    WidgetMenu tall(nullptr);
    std::vector<WidgetMenuItem> items(12, WidgetMenuItem(nullptr));
    for (int i = 0; i < 12; i++) {
        items[i].setName(java::String("Item ") + java::String::valueOf(i));
        items[i].setCommandName(java::String("IDC_") + java::String::valueOf(i));
        tall.addChild(&items[i]);
    }
    MemoryFramebuffer low(640, 130);
    bar.setMenu(nullptr);
    bar.layout(low, FramebufferTheme::decwindows(2), 0, 0, 640);

    // Action
    bar.popup(&tall, 0, 0);

    // Assert
    // 124 pixels: five entries of 24 in each column
    EXPECT_EQ(low.find("Item 0")->y, low.find("Item 5")->y);
    EXPECT_EQ(low.find("Item 0")->y, low.find("Item 10")->y);
    EXPECT_LT(low.find("Item 0")->x, low.find("Item 5")->x);
    EXPECT_LT(low.find("Item 5")->x, low.find("Item 10")->x);
    EXPECT_EQ(low.find("Item 4")->x, low.find("Item 0")->x);
    const int x = low.find("Item 7")->x;
    const int y = low.find("Item 7")->y;
    bar.mouseEvent(press(x, y));
    bar.mouseEvent(release(x, y));
    EXPECT_EQ("IDC_7", chosen());
    EXPECT_EQ(640 * 130, low.count(0, 0, 640, 130, BACKGROUND));
    EXPECT_EQ(0, low.getNesting());
}

TEST_F(FramebufferMenuBarTest, given_theFlatTheme_when_armingAnEntry_then_isInInverseVideo) {
    // 1. Arrange
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    bar.layout(surface, flat, 0, 0, 640);
    bar.draw();
    const std::vector<uint32_t> before = surface.getPixels();

    // Action
    key(KeyEvent::KEY_F10);

    // Assert
    EXPECT_EQ(flat.getArmedText(), surface.find("File")->color);
    EXPECT_EQ(flat.getArmedText(), surface.find("Open")->color);
    EXPECT_EQ(flat.getArmedText(), surface.find("Ctrl+O")->color);
    EXPECT_EQ(flat.getText(), surface.find("Grid")->color);
    // Laying the bar out again forgets the menu, without restoring what it covers
    bar.draw();
    EXPECT_EQ(flat.getArmedText(), surface.find("Open")->color);
    bar.layout(surface, flat, 0, 0, 640);
    EXPECT_FALSE(bar.isActive());
    EXPECT_NE(before, surface.getPixels());
}

TEST_F(FramebufferMenuBarTest, given_aMenuWithoutSelectableEntries_when_pressingTheKeys_then_choosesNothing) {
    // 1. Arrange
    WidgetMenu menu(nullptr);
    WidgetMenuItem gray(nullptr);
    gray.setName("Gray");
    gray.addModifier("GRAYED");
    menu.addChild(&gray);

    // Action
    bar.popup(&menu, 50, 50);
    keys({KeyEvent::KEY_DOWN, KeyEvent::KEY_UP, KeyEvent::KEY_ENTER});

    // Assert
    EXPECT_TRUE(bar.isActive());
    EXPECT_EQ("", chosen());
    bar.deactivate();
    EXPECT_TRUE(isClosed());
}

//= FramebufferMenuReader =================================================

TEST(FramebufferMenuReaderTest, given_aDocument_when_readingIt_then_buildsTheTreeOfItsMenubar) {
    // 1. Arrange
    Widget widget;

    // Action
    const bool read = FramebufferMenuReader::read(MENUBAR, widget);
    const bool again = FramebufferMenuReader::read(MENUBAR, widget);

    // Assert
    EXPECT_TRUE(read);
    // The widget already has a menubar
    EXPECT_FALSE(again);
    WidgetMenu *root = widget.getMenubar();
    ASSERT_NE(nullptr, root);
    EXPECT_STREQ("Main", root->getName().c_str());
    ASSERT_EQ(5, root->getChildren().size());
    WidgetMenu *file = static_cast<WidgetMenu *>(root->getChildren().get(0));
    ASSERT_TRUE(file->isMenu());
    EXPECT_EQ('F', file->getMnemonic());
    ASSERT_EQ(6, file->getChildren().size());
    WidgetMenuItem *open = static_cast<WidgetMenuItem *>(file->getChildren().get(0));
    EXPECT_FALSE(open->isMenu());
    EXPECT_STREQ("Open", open->getName().c_str());
    EXPECT_STREQ("Ctrl+O", open->getAccelerator().c_str());
    EXPECT_STREQ("IDC_OPEN", open->getCommandName().c_str());
    EXPECT_TRUE(static_cast<WidgetMenuItem *>(file->getChildren().get(1))->isSeparator());
    EXPECT_TRUE(file->getChildren().get(2)->isMenu());
    EXPECT_TRUE(static_cast<WidgetMenuItem *>(file->getChildren().get(3))->isChecked());
    EXPECT_TRUE(static_cast<WidgetMenuItem *>(file->getChildren().get(4))->isGrayed());
}

TEST(FramebufferMenuReaderTest, given_unknownElements_when_readingThem_then_areLeftOut) {
    // 1. Arrange
    Widget widget;

    // Action
    const bool read = FramebufferMenuReader::read(R"json({"menubar": {"type": "menu", "children": [
        {"type": "toolbar", "name": "Tools"}, {"name": "No type"}, {"type": 3},
        {"type": "item", "name": "Kept", "modifiers": [5, "IDC_KEPT"]}]}})json", widget);

    // Assert
    ASSERT_TRUE(read);
    ASSERT_EQ(1, widget.getMenubar()->getChildren().size());
    WidgetMenuItem *kept = static_cast<WidgetMenuItem *>(widget.getMenubar()->getChildren().get(0));
    EXPECT_STREQ("Kept", kept->getName().c_str());
    EXPECT_STREQ("IDC_KEPT", kept->getCommandName().c_str());
}

TEST(FramebufferMenuReaderTest, given_documentsWithoutAMenubar_when_readingThem_then_failWithoutChangingTheWidget) {
    // 1. Arrange
    const char *documents[] = {"{}", "{\"menubar\": 3}", "{\"menubar\": {\"name\": \"Main\"}}",
                               "{\"menubar\": {\"type\": \"item\", \"name\": \"Main\"}}", "[]"};
    for (const char *document : documents) {
        Widget widget;

        // Action / Assert
        EXPECT_FALSE(FramebufferMenuReader::read(document, widget)) << document;
        EXPECT_EQ(nullptr, widget.getMenubar()) << document;
    }
}
