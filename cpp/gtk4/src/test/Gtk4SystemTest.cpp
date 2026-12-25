#include <gtest/gtest.h>
#include "vsdk/toolkit/gui/Gtk4System.h"

TEST(Gtk4SystemTest, LettersDigitsUnicodeAndModifiers)
{
    const auto mods = static_cast<GdkModifierType>(GDK_CONTROL_MASK | GDK_ALT_MASK | GDK_SHIFT_MASK);
    for (int i = 0; i < 26; ++i) {
        KeyEvent lower = Gtk4System::keyEvent(GDK_KEY_a + i, mods);
        EXPECT_EQ(KeyEvent::KEY_a + i, lower.getKeycode());
        EXPECT_EQ('a' + i, lower.getUnicodeId());
        EXPECT_EQ(KeyEvent::MASK_CTRL | KeyEvent::MASK_ALT | KeyEvent::MASK_SHIFT, lower.getModifierMask());
        EXPECT_EQ(KeyEvent::KEY_A + i, Gtk4System::keyEvent(GDK_KEY_A + i, static_cast<GdkModifierType>(0)).getKeycode());
    }
    for (int i = 0; i < 10; ++i)
        EXPECT_EQ(KeyEvent::KEY_0 + i, Gtk4System::keyEvent(GDK_KEY_0 + i, mods).getKeycode());
    KeyEvent unicode = Gtk4System::keyEvent(GDK_KEY_eacute, static_cast<GdkModifierType>(0));
    EXPECT_EQ(int(KeyEvent::KEY_NONE), unicode.getKeycode());
    EXPECT_EQ(0, unicode.getUnicodeId()); // KeyEvent stores an ASCII char.
    EXPECT_EQ(0, unicode.getModifierMask());
}

TEST(Gtk4SystemTest, FunctionNavigationAndEditingKeys)
{
    const auto mods = static_cast<GdkModifierType>(0);
    for (int i = 0; i < 12; ++i) {
        SCOPED_TRACE(i);
        EXPECT_EQ(KeyEvent::KEY_F1 + i, Gtk4System::keyEvent(GDK_KEY_F1 + i, mods).getKeycode());
    }
    const int keys[][2] = {
        {GDK_KEY_Escape, KeyEvent::KEY_ESC}, {GDK_KEY_Delete, KeyEvent::KEY_DELETE},
        {GDK_KEY_BackSpace, KeyEvent::KEY_BACKSPACE}, {GDK_KEY_Return, KeyEvent::KEY_ENTER},
        {GDK_KEY_Tab, KeyEvent::KEY_TAB}, {GDK_KEY_Left, KeyEvent::KEY_LEFT},
        {GDK_KEY_Right, KeyEvent::KEY_RIGHT}, {GDK_KEY_Up, KeyEvent::KEY_UP},
        {GDK_KEY_Down, KeyEvent::KEY_DOWN}, {GDK_KEY_Home, KeyEvent::KEY_HOME},
        {GDK_KEY_End, KeyEvent::KEY_END}, {GDK_KEY_Page_Up, KeyEvent::KEY_PAGEUP},
        {GDK_KEY_Page_Down, KeyEvent::KEY_PAGEDOWN}, {GDK_KEY_Insert, KeyEvent::KEY_INSERT},
        {GDK_KEY_semicolon, KeyEvent::KEY_SEMICOLON},
        {GDK_KEY_apostrophe, KeyEvent::KEY_APOSTROPHE},
        {GDK_KEY_grave, KeyEvent::KEY_GRAVE},
        {GDK_KEY_bracketleft, KeyEvent::KEY_LEFTBRACKET},
        {GDK_KEY_bracketright, KeyEvent::KEY_RIGHTBRACKET},
        {GDK_KEY_backslash, KeyEvent::KEY_BACKSLASH},
        {GDK_KEY_slash, KeyEvent::KEY_SLASH},
        {GDK_KEY_KP_Equal, KeyEvent::KEY_NUMEQUALS},
        {GDK_KEY_Pause, KeyEvent::KEY_PAUSE},
        {GDK_KEY_Scroll_Lock, KeyEvent::KEY_SCROLLLOCK},
        {GDK_KEY_minus, KeyEvent::KEY_MINUS}, {GDK_KEY_equal, KeyEvent::KEY_EQUALS},
        {GDK_KEY_period, KeyEvent::KEY_PERIOD}, {GDK_KEY_comma, KeyEvent::KEY_COMMA},
        {GDK_KEY_space, KeyEvent::KEY_SPACE}, {GDK_KEY_VoidSymbol, KeyEvent::KEY_NONE}
    };
    for (const auto& key : keys) {
        SCOPED_TRACE(key[0]);
        EXPECT_EQ(key[1], Gtk4System::keyEvent(key[0], mods).getKeycode());
    }
}

TEST(Gtk4SystemTest, MouseCoordinatesAndIndependentButtonMasks)
{
    for (unsigned int bits = 0; bits < 16; ++bits) {
        unsigned int state = 0;
        int expected = 0;
        if (bits & 1) { state |= GDK_CONTROL_MASK; expected |= MouseEvent::CTRL_DOWN_MASK; }
        if (bits & 2) { state |= GDK_BUTTON1_MASK; expected |= MouseEvent::BUTTON1_DOWN_MASK; }
        if (bits & 4) { state |= GDK_BUTTON2_MASK; expected |= MouseEvent::BUTTON2_DOWN_MASK; }
        if (bits & 8) { state |= GDK_BUTTON3_MASK; expected |= MouseEvent::BUTTON3_DOWN_MASK; }
        MouseEvent event = Gtk4System::mouseEvent(12.9, -3.8, 2, static_cast<GdkModifierType>(state));
        EXPECT_EQ(expected, event.getModifiers());
        EXPECT_EQ(12, event.getX()); EXPECT_EQ(-3, event.getY());
        EXPECT_EQ(2, event.getButton());
    }
}
