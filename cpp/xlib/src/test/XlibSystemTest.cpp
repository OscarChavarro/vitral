#include <gtest/gtest.h>
#include <X11/keysym.h>
#include "vsdk/toolkit/gui/xlib/XlibSystem.h"

namespace {
KeyEvent convert(KeySym keysym, KeySym base, const char* text, unsigned int state)
{
    return XlibSystem::xlib2vsdkKeyEvent(keysym, base, text, text[0] != 0 ? 1 : 0, state);
}

XEvent button(int type, unsigned int number, unsigned int state)
{
    XEvent event = XEvent();
    event.type = type;
    event.xbutton.x = 11;
    event.xbutton.y = 22;
    event.xbutton.button = number;
    event.xbutton.state = state;
    return event;
}
}

TEST(XlibSystemTest, given_keysWithCharacter_when_converting_then_theyAreTheOnesOfTheirCharacters)
{
    const struct {
        KeySym keysym;
        char character;
        int key;
    } keys[] = {
        {XK_A, 'A', KeyEvent::KEY_A}, {XK_z, 'z', KeyEvent::KEY_z}, {XK_7, '7', KeyEvent::KEY_7},
        {XK_space, ' ', KeyEvent::KEY_SPACE}, {XK_backslash, '\\', KeyEvent::KEY_BACKSLASH},
        {XK_slash, '/', KeyEvent::KEY_SLASH}, {XK_plus, '+', KeyEvent::KEY_NONE},
        {XK_KP_7, '7', KeyEvent::KEY_NUM7}, {XK_KP_Divide, '/', KeyEvent::KEY_NUMSLASH},
        {XK_KP_Add, '+', KeyEvent::KEY_NUMPLUS}, {XK_KP_Decimal, '.', KeyEvent::KEY_NUMPERIOD},
    };
    for (const auto& entry : keys) {
        SCOPED_TRACE(XKeysymToString(entry.keysym));
        const char text[] = {entry.character, 0};
        const KeyEvent event = convert(entry.keysym, entry.keysym, text, 0);
        EXPECT_EQ(entry.key, event.getKeycode());
        EXPECT_EQ(entry.character, event.getUnicodeId());
        EXPECT_EQ(0, event.getModifierMask());
    }
}

TEST(XlibSystemTest, given_keysWithoutCharacter_when_converting_then_theyAreTheOnesOfTheirSymbols)
{
    EXPECT_EQ(+KeyEvent::KEY_F12, convert(XK_F12, XK_F12, "", 0).getKeycode());
    EXPECT_EQ(+KeyEvent::KEY_UP, convert(XK_KP_Up, XK_KP_Up, "", 0).getKeycode());
    EXPECT_EQ(+KeyEvent::KEY_RSHIFT, convert(XK_Shift_R, XK_Shift_R, "", 0).getKeycode());
    EXPECT_EQ(+KeyEvent::KEY_NONE, convert(XK_Super_L, XK_Super_L, "", 0).getKeycode());
    EXPECT_EQ('\n', convert(XK_Return, XK_Return, "\r", 0).getUnicodeId());
    EXPECT_EQ(27, convert(XK_Escape, XK_Escape, "\033", 0).getUnicodeId());
}

TEST(XlibSystemTest, given_controlAndALetter_when_converting_then_theLetterStaysInTheKey)
{
    const KeyEvent undo = convert(XK_z, XK_z, "\032", ControlMask);
    EXPECT_EQ(+KeyEvent::KEY_z, undo.getKeycode());
    EXPECT_EQ(26, undo.getUnicodeId());
    EXPECT_EQ(+KeyEvent::MASK_CTRL, undo.getModifierMask());
    const KeyEvent redo = convert(XK_Z, XK_z, "\032", ControlMask | ShiftMask | Mod1Mask);
    EXPECT_EQ(+KeyEvent::KEY_Z, redo.getKeycode());
    EXPECT_EQ(KeyEvent::MASK_CTRL | KeyEvent::MASK_SHIFT | KeyEvent::MASK_ALT, redo.getModifierMask());
}

TEST(XlibSystemTest, given_aButton_when_converting_then_thePressHasItsMaskAndTheReleaseDoesNot)
{
    const MouseEvent press = XlibSystem::xlib2vsdkMouseEvent(button(ButtonPress, Button3, ShiftMask));
    EXPECT_EQ(11, press.getX());
    EXPECT_EQ(22, press.getY());
    EXPECT_EQ(3, press.getButton());
    EXPECT_EQ(MouseEvent::BUTTON3_DOWN_MASK | 64, press.getModifiers());
    const MouseEvent release =
        XlibSystem::xlib2vsdkMouseEvent(button(ButtonRelease, Button3, Button3Mask | ControlMask));
    EXPECT_EQ(+MouseEvent::CTRL_DOWN_MASK, release.getModifiers());
}

TEST(XlibSystemTest, given_theWheel_when_converting_then_upIsANegativeRotation)
{
    const int clicks[] = {0, 0, 0, -1, 1, 0, 0, 0};
    for (unsigned int number = 1; number <= 8; ++number) {
        SCOPED_TRACE(number);
        const XEvent event = button(ButtonPress, number, 0);
        EXPECT_EQ(number >= 4 && number <= 7, XlibSystem::isWheelButton(event));
        EXPECT_EQ(clicks[number - 1], XlibSystem::xlib2vsdkWheelEvent(event).getClicks());
    }
}
