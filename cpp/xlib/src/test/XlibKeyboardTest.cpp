#include <gtest/gtest.h>
#include <X11/keysym.h>
#include "vsdk/toolkit/gui/xlib/XlibKeyboard.h"

namespace {
class XlibKeyboardTest : public ::testing::Test {
protected:
    Display* display = nullptr;
    void SetUp() override
    {
        display = XOpenDisplay(nullptr);
        if (!display) GTEST_SKIP() << "An X display is required (use xvfb-run)";
    }
    void TearDown() override
    {
        if (display) XCloseDisplay(display);
    }
};
}

TEST_F(XlibKeyboardTest, KeysWithoutCharacterKeepTheirPositionInEveryLayout)
{
    const XlibKeyboard keyboard(display);
    const struct {
        KeySym keysym;
        int key;
    } keys[] = {
        {XK_Escape, KeyEvent::KEY_ESC}, {XK_Return, KeyEvent::KEY_ENTER}, {XK_BackSpace, KeyEvent::KEY_BACKSPACE},
        {XK_F1, KeyEvent::KEY_F1}, {XK_F12, KeyEvent::KEY_F12}, {XK_Left, KeyEvent::KEY_LEFT},
        {XK_Home, KeyEvent::KEY_HOME}, {XK_Delete, KeyEvent::KEY_DELETE}, {XK_Pause, KeyEvent::KEY_PAUSE},
        {XK_Scroll_Lock, KeyEvent::KEY_SCROLLLOCK}, {XK_Shift_L, KeyEvent::KEY_LSHIFT},
        {XK_KP_Enter, KeyEvent::KEY_NUMENTER}, {XK_KP_Add, KeyEvent::KEY_NUMPLUS}, {XK_space, KeyEvent::KEY_SPACE},
    };
    for (const auto& entry : keys) {
        SCOPED_TRACE(XKeysymToString(entry.keysym));
        const KeyCode keycode = XKeysymToKeycode(display, entry.keysym);
        // A keyboard without the key, such as the one of a Mac without Pause nor Scroll Lock in XQuartz
        if (keycode == 0) continue;
        EXPECT_EQ(entry.key, keyboard.getKey(keycode));
    }
}

TEST_F(XlibKeyboardTest, EveryPositionOfTheLettersAndTheDigitsIsThereOnce)
{
    const XlibKeyboard keyboard(display);
    int count[XlibKeyboard::KEYS] = {0};
    for (unsigned int keycode = 0; keycode < 256; ++keycode) ++count[keyboard.getKey(keycode)];
    for (int key = KeyEvent::KEY_a; key <= KeyEvent::KEY_9; ++key) {
        SCOPED_TRACE(KeyEvent::getKeyName(key));
        EXPECT_EQ(1, count[key]);
    }
    EXPECT_EQ(0, count[KeyEvent::KEY_A]);
}

TEST_F(XlibKeyboardTest, OnlyTheKeysOfTheMainKeyboardHaveCharacters)
{
    const XlibKeyboard keyboard(display);
    const unsigned int space = ' ';
    EXPECT_EQ(space, keyboard.getCharacter(KeyEvent::KEY_SPACE));
    for (int key = KeyEvent::KEY_0; key <= KeyEvent::KEY_9; ++key) EXPECT_NE(0u, keyboard.getCharacter(key));
    const int without[] = {KeyEvent::KEY_NONE, KeyEvent::KEY_F1, KeyEvent::KEY_NUM7, KeyEvent::KEY_ENTER, -1, 1000};
    for (int key : without) EXPECT_EQ(0u, keyboard.getCharacter(key));
}

TEST_F(XlibKeyboardTest, XKeyCodesOutOfRangeHaveNoKey)
{
    const XlibKeyboard keyboard(display);
    const int none = KeyEvent::KEY_NONE;
    EXPECT_EQ(none, keyboard.getKey(0));
    EXPECT_EQ(none, keyboard.getKey(256));
}
