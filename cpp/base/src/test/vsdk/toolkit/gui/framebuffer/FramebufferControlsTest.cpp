#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/FramebufferButton.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferImageView.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferLabel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferList.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTextField.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The controls of the framebuffer dialogs, alone: what they draw, and how they answer the keys and the mouse.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;
const int SHIFT = 64;
typedef FramebufferResponse Response;

// The texts that a control shows
std::vector<std::string> shown(MemoryFramebuffer &surface, FramebufferControl &control) {
    surface.getTexts().clear();
    control.draw(surface, FramebufferTheme::decwindows(2), false);
    std::vector<std::string> result;
    for (const MemoryFramebuffer::DrawnText &text : surface.getTexts()) {
        result.push_back(text.text);
    }
    return result;
}

// The selected rows of a list, as "0 2 3 "
std::string selection(const FramebufferList &list) {
    std::string rows;
    for (int i = 0; i < list.count(); i++) {
        rows += list.isSelected(i) ? std::to_string(i) + " " : "";
    }
    return rows;
}

void fill(FramebufferList &list, int count) {
    for (int i = 0; i < count; i++) {
        list.add(java::String("row ") + java::String::valueOf(i), 0, 100 + i);
    }
}

// Places the list at (10, 20) with room for five rows of 18 pixels inside its frame of 3
void place(FramebufferList &list, MemoryFramebuffer &surface) {
    list.place(10, 20, 200, 5 * 18 + 6);
    list.draw(surface, FramebufferTheme::decwindows(2), true);
}

int rowY(int visibleRow) {
    return 20 + 3 + visibleRow * 18 + 9;
}
}

//= FramebufferButton =====================================================

TEST(FramebufferButtonTest, given_keys_when_pressingThem_then_enterAndSpaceActivateIt) {
    // 1. Arrange
    FramebufferButton button("Open", "open");

    // Action / Assert
    EXPECT_STREQ("open", button.getAction().c_str());
    EXPECT_TRUE(button.isFocusable());
    EXPECT_FALSE(button.isStretchable());
    EXPECT_EQ(Response::Activated, button.keyPressed(keyOf(KeyEvent::KEY_ENTER)));
    EXPECT_EQ(Response::Activated, button.keyPressed(keyOf(KeyEvent::KEY_NUMENTER)));
    EXPECT_EQ(Response::Activated, button.keyPressed(keyOf(KeyEvent::KEY_SPACE)));
    EXPECT_EQ(Response::Ignored, button.keyPressed(keyOf(KeyEvent::KEY_UP)));
}

TEST(FramebufferButtonTest, given_theFirstMouseButton_when_releasedInside_then_activatesIt) {
    // 1. Arrange
    FramebufferButton button("Open", "open");
    button.place(10, 10, 100, 40);

    // Action / Assert
    // Without a press, or with another button, nothing happens
    EXPECT_EQ(Response::Ignored, button.mouseEvent(motion(20, 20)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(release(20, 20)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(press(20, 20, 3)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(wheel(20, 20, 1)));
    EXPECT_EQ(Response::Consumed, button.mouseEvent(press(20, 20)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(release(20, 20, 3)));
    EXPECT_EQ(Response::Activated, button.mouseEvent(release(109, 49)));
    // It follows the pointer while it is pressed, and a release outside does not activate it
    EXPECT_EQ(Response::Consumed, button.mouseEvent(press(20, 20)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(motion(30, 30)));
    EXPECT_EQ(Response::Consumed, button.mouseEvent(motion(110, 30)));
    EXPECT_EQ(Response::Ignored, button.mouseEvent(motion(120, 30)));
    EXPECT_EQ(Response::Consumed, button.mouseEvent(motion(30, 30)));
    EXPECT_EQ(Response::Consumed, button.mouseEvent(release(30, 50)));
}

TEST(FramebufferButtonTest, given_itsStates_when_drawingIt_then_showsTheFocusThePressAndTheDefault) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(200, 100);
    FramebufferButton button("Open", "open");
    button.place(10, 10, 100, 40);

    // Action / Assert
    button.draw(surface, shaded, false);
    const int textX = surface.find("Open")->x;
    const int textY = surface.find("Open")->y;
    // Centered, on a raised face
    EXPECT_EQ(10 + (100 - 4 * 8) / 2, textX);
    EXPECT_EQ(10 + (40 - 16) / 2, textY);
    EXPECT_EQ(shaded.getFace(), surface.nativePixel(10, 10));
    EXPECT_EQ(shaded.getLight(), surface.nativePixel(12, 12));
    button.draw(surface, shaded, true);
    EXPECT_EQ(shaded.getText(), surface.nativePixel(10, 10));
    button.mouseEvent(press(20, 20));
    button.draw(surface, shaded, false);
    EXPECT_EQ(shaded.getShadow(), surface.nativePixel(12, 12));
    EXPECT_EQ(textX + 1, surface.find("Open")->x);
    EXPECT_EQ(textY + 1, surface.find("Open")->y);
    // A flat button in inverse video
    button.draw(surface, flat, false);
    EXPECT_EQ(textX, surface.find("Open")->x);
    EXPECT_EQ(flat.getArmedText(), surface.find("Open")->color);
    EXPECT_EQ(flat.getArmedFace(), surface.nativePixel(20, 20));
    button.mouseEvent(release(0, 0));
    button.setDefault(true);
    button.setLabel("Go");
    button.draw(surface, shaded, false);
    EXPECT_TRUE(button.isDefault());
    EXPECT_STREQ("Go", button.getLabel().c_str());
    // The sunken frame of the default button
    EXPECT_EQ(shaded.getShadow(), surface.nativePixel(10, 10));
    EXPECT_EQ(shaded.getLight(), surface.nativePixel(109, 49));
    EXPECT_NE(nullptr, surface.find("Go"));
    EXPECT_EQ(200 * 100 - 100 * 40, surface.count(0, 0, 200, 100, BACKGROUND));
    EXPECT_EQ(0, surface.getNesting());
}

TEST(FramebufferButtonTest, given_labels_when_askingForTheSize_then_shortOnesHaveAMinimum) {
    // 1. Arrange
    MemoryFramebuffer surface(10, 10);

    // Action / Assert
    EXPECT_EQ(10 * 8, FramebufferButton("OK", "").preferredWidth(surface));
    EXPECT_EQ(14 * 8, FramebufferButton("Long label", "").preferredWidth(surface));
    EXPECT_EQ(24 + 8, FramebufferButton("OK", "").preferredHeight(surface));
}

//= FramebufferLabel ======================================================

TEST(FramebufferLabelTest, given_severalLines_when_drawingThem_then_eachOneGoesBelowThePrevious) {
    // 1. Arrange
    MemoryFramebuffer surface(200, 100);
    FramebufferLabel label("one\nlongest\n\nfour");
    label.place(5, 7, 120, 64);

    // Action
    const std::vector<std::string> lines = shown(surface, label);

    // Assert
    EXPECT_EQ(7 * 8, label.preferredWidth(surface));
    EXPECT_EQ(4 * 16, label.preferredHeight(surface));
    EXPECT_FALSE(label.isFocusable());
    EXPECT_EQ(Response::Ignored, label.keyPressed(keyOf(KeyEvent::KEY_ENTER)));
    EXPECT_EQ(Response::Ignored, label.mouseEvent(press(6, 8)));
    ASSERT_EQ((std::vector<std::string>{"one", "longest", "", "four"}), lines);
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(5, surface.getTexts()[i].x);
        EXPECT_EQ(7 + 16 * i, surface.getTexts()[i].y);
    }
    EXPECT_EQ(5, label.getX());
    EXPECT_EQ(7, label.getY());
    EXPECT_EQ(120, label.getWidth());
    EXPECT_EQ(64, label.getHeight());
}

TEST(FramebufferLabelTest, given_aLongPath_when_elidingItsLeft_then_keepsItsEndInTheWidth) {
    // 1. Arrange
    MemoryFramebuffer surface(200, 100);
    FramebufferLabel label("/home/user/models/teapot.obj");
    label.place(0, 0, 14 * 8, 16);

    // Action
    const std::vector<std::string> cut = shown(surface, label);
    label.setElideLeft(true);
    const std::vector<std::string> elided = shown(surface, label);
    label.setText("/teapot.obj");
    const std::vector<std::string> fits = shown(surface, label);

    // Assert
    EXPECT_EQ("/home/user/models/teapot.obj", cut[0]);
    // Outside of the label nothing is painted
    EXPECT_EQ(200 * 100 - 14 * 8 * 16, surface.count(0, 0, 200, 100, BACKGROUND));
    // The 14 characters that fit
    EXPECT_EQ(".../teapot.obj", elided[0]);
    EXPECT_EQ("/teapot.obj", fits[0]);
    EXPECT_STREQ("/teapot.obj", label.getText().c_str());
}

//= FramebufferImageView ==================================================

TEST(FramebufferImageViewTest, given_anImageThatFits_when_drawingIt_then_isCenteredAndNotScaled) {
    // 1. Arrange
    const uint32_t image[] = {1, 2, 3, 4, 5, 6};
    MemoryFramebuffer surface(40, 40);
    FramebufferImageView view(3, 2, image);
    view.place(0, 0, 23, 22);

    // Action
    view.draw(surface, FramebufferTheme::decwindows(1), false);

    // Assert
    EXPECT_EQ(3 + 4, view.preferredWidth(surface));
    EXPECT_EQ(2 + 4, view.preferredHeight(surface));
    EXPECT_TRUE(view.isStretchable());
    for (int row = 0; row < 2; row++) {
        for (int column = 0; column < 3; column++) {
            EXPECT_EQ(image[row * 3 + column], surface.nativePixel(10 + column, 10 + row));
        }
    }
    EXPECT_EQ(FramebufferTheme::decwindows(1).getFace(), surface.nativePixel(1, 1));
}

TEST(FramebufferImageViewTest, given_largeImages_when_drawingThem_then_areReducedWithTheirProportions) {
    // 1. Arrange
    // Each pixel has its place: 0xRRCC
    std::vector<uint32_t> image(40 * 20);
    for (int i = 0; i < 40 * 20; i++) {
        image[i] = (uint32_t)((i / 40) << 8 | (i % 40)) + 0x10000;
    }
    MemoryFramebuffer wide(100, 100);
    MemoryFramebuffer low(100, 100);
    FramebufferImageView view(40, 20, image.data());

    // Action
    // Room for 20 x 60 pixels, and for 60 x 5
    view.place(0, 0, 24, 64);
    view.draw(wide, FramebufferTheme::decwindows(1), false);
    view.place(0, 0, 64, 9);
    view.draw(low, FramebufferTheme::decwindows(1), false);

    // Assert
    // 20 x 10, one pixel of each two, centered at 2 and 2 + (60 - 10) / 2
    EXPECT_EQ(0x10000u, wide.nativePixel(2, 27));
    EXPECT_EQ(0x10000u + (18 << 8) + 38, wide.nativePixel(21, 36));
    // 10 x 5, one of each four
    EXPECT_EQ(0x10000u, low.nativePixel(27, 2));
    EXPECT_EQ(0x10000u + (16 << 8) + 36, low.nativePixel(36, 6));
}

TEST(FramebufferImageViewTest, given_noImageOrNoRoom_when_drawingIt_then_onlyTheFaceIsPainted) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    const uint32_t image[] = {1, 2, 3, 4};
    MemoryFramebuffer surface(40, 40);
    FramebufferImageView none(-3, 5, nullptr);
    FramebufferImageView small(2, 2, image);
    none.place(0, 0, 20, 20);
    small.place(20, 20, 20, 4);

    // Action
    none.draw(surface, theme, false);
    small.draw(surface, theme, false);

    // Assert
    EXPECT_EQ(4, none.preferredWidth(surface));
    EXPECT_EQ(20 * 20 + 20 * 4, surface.count(0, 0, 40, 40, theme.getFace()));
    EXPECT_EQ(0, surface.getNesting());
}

//= FramebufferTextField ==================================================

TEST(FramebufferTextFieldTest, given_keys_when_editing_then_theTextChangesAtTheCursor) {
    // 1. Arrange
    FramebufferTextField field("abc");

    // Action / Assert
    // The cursor starts at the end
    EXPECT_EQ(Response::Changed, field.keyPressed(keyOf(KeyEvent::KEY_d, 'd')));
    EXPECT_STREQ("abcd", field.getText().c_str());
    EXPECT_EQ(Response::Consumed, field.keyPressed(keyOf(KeyEvent::KEY_LEFT)));
    EXPECT_EQ(Response::Changed, field.keyPressed(keyOf(KeyEvent::KEY_BACKSPACE)));
    EXPECT_STREQ("abd", field.getText().c_str());
    EXPECT_EQ(Response::Changed, field.keyPressed(keyOf(KeyEvent::KEY_DELETE)));
    EXPECT_STREQ("ab", field.getText().c_str());
    // Nothing after the cursor
    EXPECT_EQ(Response::Consumed, field.keyPressed(keyOf(KeyEvent::KEY_DELETE)));
    EXPECT_EQ(Response::Consumed, field.keyPressed(keyOf(KeyEvent::KEY_HOME)));
    EXPECT_EQ(Response::Consumed, field.keyPressed(keyOf(KeyEvent::KEY_BACKSPACE)));
    // Latin-1 keys are kept in UTF-8 and erased whole
    EXPECT_EQ(Response::Changed, field.keyPressed(keyOf(KeyEvent::KEY_NONE, (char)0xF1)));
    EXPECT_STREQ("\xC3\xB1" "ab", field.getText().c_str());
    EXPECT_EQ(Response::Consumed, field.keyPressed(keyOf(KeyEvent::KEY_RIGHT)));
    field.keyPressed(keyOf(KeyEvent::KEY_x, 'x'));
    EXPECT_STREQ("\xC3\xB1" "axb", field.getText().c_str());
    field.keyPressed(keyOf(KeyEvent::KEY_HOME));
    field.keyPressed(keyOf(KeyEvent::KEY_DELETE));
    EXPECT_STREQ("axb", field.getText().c_str());
    field.keyPressed(keyOf(KeyEvent::KEY_END));
    field.keyPressed(keyOf(KeyEvent::KEY_y, 'y'));
    EXPECT_STREQ("axby", field.getText().c_str());
    EXPECT_EQ(Response::Activated, field.keyPressed(keyOf(KeyEvent::KEY_ENTER)));
    EXPECT_EQ(Response::Activated, field.keyPressed(keyOf(KeyEvent::KEY_NUMENTER)));
    // The keys of commands are not text
    EXPECT_EQ(Response::Ignored, field.keyPressed(keyOf(KeyEvent::KEY_s, 's', KeyEvent::MASK_CTRL)));
    EXPECT_EQ(Response::Ignored, field.keyPressed(keyOf(KeyEvent::KEY_s, 's', KeyEvent::MASK_ALT)));
    EXPECT_EQ(Response::Ignored, field.keyPressed(keyOf(KeyEvent::KEY_F10)));
    EXPECT_STREQ("axby", field.getText().c_str());
}

TEST(FramebufferTextFieldTest, given_aTextLongerThanTheField_when_movingTheCursor_then_scrollsToShowIt) {
    // 1. Arrange
    MemoryFramebuffer surface(200, 40);
    FramebufferTextField field("0123456789abcdef", 8);
    EXPECT_EQ(10 * 8, field.preferredWidth(surface));
    EXPECT_EQ(16 + 12, field.preferredHeight(surface));
    EXPECT_TRUE(field.isFocusable());
    // Room for 8 characters inside the margins of 6 pixels, one of them for the cursor at the end
    field.place(0, 0, 8 * 8 + 12, 28);

    // Action / Assert
    EXPECT_EQ("9abcdef", shown(surface, field)[0]);
    for (int i = 0; i < 9; i++) {
        field.keyPressed(keyOf(KeyEvent::KEY_LEFT));
    }
    EXPECT_EQ("789abcdef", shown(surface, field)[0]);
    field.keyPressed(keyOf(KeyEvent::KEY_HOME));
    EXPECT_EQ("0123456789abcdef", shown(surface, field)[0]);
    field.setText("ABCDEFGHIJ");
    EXPECT_EQ("DEFGHIJ", shown(surface, field)[0]);
    EXPECT_EQ(0, surface.getNesting());
}

TEST(FramebufferTextFieldTest, given_aClick_when_typing_then_theTextGoesToTheCharacterClicked) {
    // 1. Arrange
    MemoryFramebuffer surface(200, 40);
    FramebufferTextField field("0123456789abcdef", 8);
    field.place(20, 0, 8 * 8 + 12, 28);
    shown(surface, field);

    // Action / Assert
    EXPECT_EQ(Response::Ignored, field.mouseEvent(motion(30, 5)));
    EXPECT_EQ(Response::Ignored, field.mouseEvent(press(30, 5, 3)));
    // It shows 9abcdef from x = 26: the boundary between b and c is at 26 + 3 * 8
    EXPECT_EQ(Response::Consumed, field.mouseEvent(press(26 + 24 + 1, 5)));
    field.keyPressed(keyOf(KeyEvent::KEY_NONE, '_'));
    EXPECT_STREQ("0123456789ab_cdef", field.getText().c_str());
    // Before the text, the first character shown
    EXPECT_EQ(Response::Consumed, field.mouseEvent(press(20, 5)));
    field.keyPressed(keyOf(KeyEvent::KEY_NONE, '<'));
    EXPECT_STREQ("012345678<9ab_cdef", field.getText().c_str());
}

TEST(FramebufferTextFieldTest, given_theFocus_when_drawingIt_then_showsTheCursorAfterItsCharacter) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    MemoryFramebuffer without(200, 40);
    MemoryFramebuffer with(200, 40);
    FramebufferTextField field("ab", 8);
    field.place(0, 0, 8 * 8 + 12, 28);

    // Action
    field.draw(without, theme, false);
    field.draw(with, theme, true);

    // Assert
    // An I beam of 16 rows at the left of the third cell
    const int x = 6 + 2 * 8 - 1;
    EXPECT_EQ(0, without.count(x, 6, 1, 16, theme.getText()));
    EXPECT_EQ(16, with.count(x, 6, 1, 16, theme.getText()));
    EXPECT_EQ(5, with.count(x - 2, 21, 5, 1, theme.getText()));
}

//= FramebufferList =======================================================

TEST(FramebufferListTest, given_rows_when_readingThem_then_haveTheirTextsAndTags) {
    // 1. Arrange
    MemoryFramebuffer surface(10, 10);
    FramebufferList list(20, 6, false);
    fill(list, 3);

    // Action / Assert
    EXPECT_EQ(22 * 8, list.preferredWidth(surface));
    EXPECT_EQ(6 * 18 + 8, list.preferredHeight(surface));
    EXPECT_TRUE(list.isFocusable());
    EXPECT_TRUE(list.isStretchable());
    ASSERT_EQ(3, list.count());
    EXPECT_STREQ("row 2", list.textAt(2).c_str());
    EXPECT_EQ(102, list.tagAt(2));
    EXPECT_EQ(-1, list.firstSelected());
    EXPECT_EQ(-1, list.getLead());
    list.setSelected(1, true);
    list.setSelected(2, true);
    list.setSelected(3, true);
    list.setSelected(-1, true);
    EXPECT_EQ("1 2 ", selection(list));
    EXPECT_EQ(1, list.firstSelected());
    list.selectOnly(2);
    EXPECT_EQ("2 ", selection(list));
    EXPECT_EQ(2, list.getLead());
    list.selectOnly(-1);
    EXPECT_EQ("", selection(list));
    list.clear();
    EXPECT_EQ(0, list.count());
    EXPECT_EQ(-1, list.getLead());
}

TEST(FramebufferListTest, given_keys_when_movingTheLead_then_selectsItAndScrollsToIt) {
    // 1. Arrange
    MemoryFramebuffer surface(300, 200);
    FramebufferList list(20, 5, false);
    fill(list, 12);
    place(list, surface);
    const struct {
        int key;
        const char *selected;
        const char *firstShown;
    } steps[] = {
        {KeyEvent::KEY_DOWN, "0 ", "row 0"},     {KeyEvent::KEY_DOWN, "1 ", "row 0"},
        {KeyEvent::KEY_UP, "0 ", "row 0"},       {KeyEvent::KEY_UP, "0 ", "row 0"},
        // A page is a row less than the visible ones
        {KeyEvent::KEY_PAGEDOWN, "4 ", "row 0"}, {KeyEvent::KEY_PAGEDOWN, "8 ", "row 4"},
        {KeyEvent::KEY_PAGEUP, "4 ", "row 4"},   {KeyEvent::KEY_UP, "3 ", "row 3"},
        {KeyEvent::KEY_END, "11 ", "row 7"},     {KeyEvent::KEY_DOWN, "11 ", "row 7"},
        {KeyEvent::KEY_HOME, "0 ", "row 0"},
    };

    for (const auto &step : steps) {
        // Action
        const Response response = list.keyPressed(keyOf(step.key));

        // Assert
        EXPECT_EQ(Response::Changed, response);
        EXPECT_EQ(step.selected, selection(list));
        const std::vector<std::string> rows = shown(surface, list);
        ASSERT_EQ(5u, rows.size());
        EXPECT_EQ(step.firstShown, rows[0]);
    }
    EXPECT_EQ(Response::Activated, list.keyPressed(keyOf(KeyEvent::KEY_ENTER)));
    // Without multiple selection the space bar and Shift do nothing special
    EXPECT_EQ(Response::Ignored, list.keyPressed(keyOf(KeyEvent::KEY_SPACE)));
    EXPECT_EQ(Response::Ignored, list.keyPressed(keyOf(KeyEvent::KEY_a, 'a')));
    list.keyPressed(keyOf(KeyEvent::KEY_DOWN, 0, KeyEvent::MASK_SHIFT));
    EXPECT_EQ("1 ", selection(list));
    list.selectOnly(-1);
    EXPECT_EQ(Response::Ignored, list.keyPressed(keyOf(KeyEvent::KEY_NUMENTER)));
}

TEST(FramebufferListTest, given_noLead_when_pressingTheKeys_then_startsFromTheTop) {
    // 1. Arrange
    MemoryFramebuffer surface(300, 200);
    FramebufferList empty(20, 5, false);
    FramebufferList up(20, 5, false);
    FramebufferList page(20, 5, false);
    fill(up, 12);
    fill(page, 12);
    place(empty, surface);
    place(up, surface);
    place(page, surface);

    // Action / Assert
    EXPECT_EQ(Response::Consumed, empty.keyPressed(keyOf(KeyEvent::KEY_DOWN)));
    EXPECT_EQ(-1, empty.getLead());
    up.keyPressed(keyOf(KeyEvent::KEY_UP));
    EXPECT_EQ(0, up.getLead());
    page.keyPressed(keyOf(KeyEvent::KEY_PAGEDOWN));
    EXPECT_EQ(4, page.getLead());
}

TEST(FramebufferListTest, given_multipleSelection_when_usingShiftAndSpace_then_extendsAndToggles) {
    // 1. Arrange
    MemoryFramebuffer surface(300, 200);
    FramebufferList list(20, 5, true);
    fill(list, 12);
    place(list, surface);

    // Action / Assert
    EXPECT_EQ(Response::Ignored, list.keyPressed(keyOf(KeyEvent::KEY_SPACE)));
    list.selectOnly(2);
    list.keyPressed(keyOf(KeyEvent::KEY_DOWN, 0, KeyEvent::MASK_SHIFT));
    list.keyPressed(keyOf(KeyEvent::KEY_PAGEDOWN, 0, KeyEvent::MASK_SHIFT));
    EXPECT_EQ("2 3 4 5 6 7 ", selection(list));
    EXPECT_EQ(7, list.getLead());
    EXPECT_EQ("row 3", shown(surface, list)[0]);
    EXPECT_EQ(Response::Changed, list.keyPressed(keyOf(KeyEvent::KEY_SPACE)));
    EXPECT_EQ("2 3 4 5 6 ", selection(list));
    list.keyPressed(keyOf(KeyEvent::KEY_HOME, 0, KeyEvent::MASK_SHIFT));
    EXPECT_EQ("0 1 2 3 4 5 6 7 ", selection(list));
    EXPECT_EQ("row 0", shown(surface, list)[0]);
}

TEST(FramebufferListTest, given_clicks_when_pressingRows_then_selectsTogglesExtendsAndActivates) {
    // 1. Arrange
    MemoryFramebuffer surface(300, 200);
    FramebufferList list(20, 5, true);
    fill(list, 4);
    place(list, surface);

    // Action / Assert
    EXPECT_EQ(Response::Changed, list.mouseEvent(press(30, rowY(1))));
    EXPECT_EQ("1 ", selection(list));
    EXPECT_EQ(Response::Changed, list.mouseEvent(press(30, rowY(3), 1, 1, SHIFT)));
    EXPECT_EQ("1 2 3 ", selection(list));
    EXPECT_EQ(Response::Changed, list.mouseEvent(press(30, rowY(2), 1, 1, MouseEvent::CTRL_DOWN_MASK)));
    EXPECT_EQ("1 3 ", selection(list));
    EXPECT_EQ(2, list.getLead());
    // The second click of a double click activates a selected row
    EXPECT_EQ(Response::Changed, list.mouseEvent(press(30, rowY(0), 1, 1)));
    EXPECT_EQ(Response::Activated, list.mouseEvent(press(30, rowY(0), 1, 2)));
    EXPECT_EQ("0 ", selection(list));
    // Below the last row, on the frame, and with other buttons
    EXPECT_EQ(Response::Consumed, list.mouseEvent(press(30, rowY(4))));
    EXPECT_EQ(Response::Consumed, list.mouseEvent(press(30, 21)));
    EXPECT_EQ(Response::Ignored, list.mouseEvent(press(30, rowY(1), 3)));
    EXPECT_EQ(Response::Ignored, list.mouseEvent(motion(30, rowY(1))));
    EXPECT_EQ(Response::Ignored, list.mouseEvent(release(30, rowY(1))));
    EXPECT_EQ("0 ", selection(list));
}

TEST(FramebufferListTest, given_moreRowsThanRoom_when_usingTheWheelAndTheBar_then_scrollsWithoutSelecting) {
    // 1. Arrange
    MemoryFramebuffer surface(300, 200);
    FramebufferList list(20, 5, false);
    fill(list, 10);
    place(list, surface);
    // The bar is inside the frame, at the right. Half of the rows are visible: the slider takes 45 of its 90 pixels
    const int barX = 200;
    const int barY = 23;

    // Action / Assert
    EXPECT_EQ(Response::Consumed, list.mouseEvent(wheel(30, 40, 1)));
    EXPECT_EQ("row 3", shown(surface, list)[0]);
    list.mouseEvent(wheel(30, 40, 5));
    EXPECT_EQ("row 5", shown(surface, list)[0]);
    list.mouseEvent(wheel(30, 40, -9));
    EXPECT_EQ("row 0", shown(surface, list)[0]);
    // Below the slider and above it, a page
    EXPECT_EQ(Response::Consumed, list.mouseEvent(press(barX, barY + 60)));
    EXPECT_EQ("row 5", shown(surface, list)[0]);
    list.mouseEvent(press(barX, barY + 10));
    EXPECT_EQ("row 0", shown(surface, list)[0]);
    // Dragging it, 9 pixels are a row
    EXPECT_EQ(Response::Consumed, list.mouseEvent(press(barX, barY + 10)));
    EXPECT_EQ(Response::Consumed, list.mouseEvent(motion(barX - 80, barY + 10 + 27)));
    EXPECT_EQ("row 3", shown(surface, list)[0]);
    list.mouseEvent(motion(barX, 500));
    EXPECT_EQ("row 5", shown(surface, list)[0]);
    list.mouseEvent(release(barX, 500));
    EXPECT_EQ(Response::Ignored, list.mouseEvent(motion(barX, barY)));
    EXPECT_EQ("row 5", shown(surface, list)[0]);
    EXPECT_EQ("", selection(list));
}

TEST(FramebufferListTest, given_bothThemes_when_drawingATree_then_theSelectedRowIsMarkedAndTheChildrenIndented) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(300, 200);
    FramebufferList list(20, 5, false);
    list.add("parent", 0, 1);
    list.add("child", 1, 2);
    list.place(10, 20, 200, 96);
    list.selectOnly(1);

    // Action / Assert
    list.draw(surface, shaded, true);
    EXPECT_EQ(surface.find("parent")->x + 16, surface.find("child")->x);
    EXPECT_EQ(surface.find("parent")->y + 18, surface.find("child")->y);
    // The face of the selection and, around it, the lead row of the focus
    EXPECT_EQ(shaded.getActiveFace(), surface.nativePixel(150, rowY(1)));
    EXPECT_EQ(shaded.getText(), surface.nativePixel(150, 20 + 3 + 18));
    EXPECT_EQ(shaded.getLight(), surface.nativePixel(150, rowY(0)));
    list.draw(surface, flat, false);
    EXPECT_EQ(flat.getArmedFace(), surface.nativePixel(150, 20 + 2 + 18 + 9));
    EXPECT_EQ(flat.getArmedText(), surface.find("child")->color);
    // The bar of a flat theme: an outline and the slider
    fill(list, 20);
    list.draw(surface, flat, false);
    EXPECT_EQ(flat.getOutline(), surface.nativePixel(205, 20 + 2));
    EXPECT_EQ(0, surface.getNesting());
}
