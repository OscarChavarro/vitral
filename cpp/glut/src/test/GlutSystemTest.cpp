#include <gtest/gtest.h>
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include "vsdk/toolkit/gui/GlutSystem.h"

TEST(GlutSystemTest, LettersDigitsAndModifiers)
{
    for (int mods = 0; mods < 8; ++mods) {
        int expected = 0;
        if (mods & GLUT_ACTIVE_SHIFT) expected |= KeyEvent::MASK_SHIFT;
        if (mods & GLUT_ACTIVE_CTRL) expected |= KeyEvent::MASK_CTRL;
        if (mods & GLUT_ACTIVE_ALT) expected |= KeyEvent::MASK_ALT;
        for (int i = 0; i < 26; ++i) {
            KeyEvent lower = GlutSystem::glut2vsdkKeyEvent('a' + i, mods);
            KeyEvent upper = GlutSystem::glut2vsdkKeyEvent('A' + i, mods);
            EXPECT_EQ(KeyEvent::KEY_a + i, lower.getKeycode());
            EXPECT_EQ(KeyEvent::KEY_A + i, upper.getKeycode());
            EXPECT_EQ('a' + i, lower.getUnicodeId());
            EXPECT_EQ('A' + i, upper.getUnicodeId());
            EXPECT_EQ(expected, lower.getModifierMask());
        }
        for (int i = 0; i < 10; ++i)
            EXPECT_EQ(KeyEvent::KEY_0 + i, GlutSystem::glut2vsdkKeyEvent('0' + i, mods).getKeycode());
    }
}

TEST(GlutSystemTest, ControlCharactersAndPunctuation)
{
    const int keys[][2] = {
        {27, KeyEvent::KEY_ESC}, {8, KeyEvent::KEY_BACKSPACE}, {9, KeyEvent::KEY_TAB},
        {10, KeyEvent::KEY_ENTER}, {13, KeyEvent::KEY_ENTER}, {' ', KeyEvent::KEY_SPACE},
        {',', KeyEvent::KEY_COMMA}, {'.', KeyEvent::KEY_PERIOD},
        {';', KeyEvent::KEY_SEMICOLON},
        {'\'', KeyEvent::KEY_APOSTROPHE},
        {'`', KeyEvent::KEY_GRAVE},
        {'[', KeyEvent::KEY_LEFTBRACKET},
        {']', KeyEvent::KEY_RIGHTBRACKET},
        {'\\', KeyEvent::KEY_BACKSLASH},
        {'/', KeyEvent::KEY_SLASH},
        {'-', KeyEvent::KEY_MINUS}, {'=', KeyEvent::KEY_EQUALS}, {'?', KeyEvent::KEY_NONE}
    };
    for (const auto& key : keys) {
        SCOPED_TRACE(key[0]);
        EXPECT_EQ(key[1], GlutSystem::glut2vsdkKeyEvent(key[0], 0).getKeycode());
    }
}

TEST(GlutSystemTest, FunctionAndNavigationKeys)
{
    for (int mods = 0; mods < 8; ++mods) {
        for (int i = 0; i < 12; ++i) {
            KeyEvent event = GlutSystem::glut2vsdkSpecialKeyEvent(GLUT_KEY_F1 + i, mods);
            EXPECT_EQ(KeyEvent::KEY_F1 + i, event.getKeycode());
            EXPECT_EQ(0, event.getUnicodeId());
            EXPECT_EQ(bool(mods & GLUT_ACTIVE_CTRL), bool(event.getModifierMask() & KeyEvent::MASK_CTRL));
            EXPECT_EQ(bool(mods & GLUT_ACTIVE_ALT), bool(event.getModifierMask() & KeyEvent::MASK_ALT));
            EXPECT_EQ(bool(mods & GLUT_ACTIVE_SHIFT), bool(event.getModifierMask() & KeyEvent::MASK_SHIFT));
        }
    }
    const int keys[][2] = {
        {GLUT_KEY_UP, KeyEvent::KEY_UP}, {GLUT_KEY_DOWN, KeyEvent::KEY_DOWN},
        {GLUT_KEY_LEFT, KeyEvent::KEY_LEFT}, {GLUT_KEY_RIGHT, KeyEvent::KEY_RIGHT},
        {GLUT_KEY_HOME, KeyEvent::KEY_HOME}, {GLUT_KEY_END, KeyEvent::KEY_END},
        {GLUT_KEY_PAGE_UP, KeyEvent::KEY_PAGEUP}, {GLUT_KEY_PAGE_DOWN, KeyEvent::KEY_PAGEDOWN},
        {GLUT_KEY_INSERT, KeyEvent::KEY_INSERT}, {-1, KeyEvent::KEY_NONE}
    };
    for (const auto& key : keys)
        EXPECT_EQ(key[1], GlutSystem::glut2vsdkSpecialKeyEvent(key[0], 0).getKeycode());
}

TEST(GlutSystemTest, MousePressReleaseMotionAndWheel)
{
    const int buttons[][3] = {
        {GLUT_LEFT_BUTTON, MouseEvent::BUTTON1, MouseEvent::BUTTON1_DOWN_MASK},
        {GLUT_MIDDLE_BUTTON, MouseEvent::BUTTON2, MouseEvent::BUTTON2_DOWN_MASK},
        {GLUT_RIGHT_BUTTON, MouseEvent::BUTTON3, MouseEvent::BUTTON3_DOWN_MASK}, {99, 0, 0}
    };
    for (const auto& button : buttons) {
        for (int state : {GLUT_DOWN, GLUT_UP}) {
            MouseEvent event = GlutSystem::glut2vsdkMouseEvent(button[0], state, 12, -3);
            EXPECT_EQ(button[1], event.getButton());
            EXPECT_EQ(state == GLUT_DOWN ? button[2] : 0, event.getModifiers());
            EXPECT_EQ(12, event.getX()); EXPECT_EQ(-3, event.getY());
        }
    }
    MouseEvent motion = GlutSystem::glut2vsdkMotionEvent(5, -7);
    EXPECT_EQ(5, motion.getX()); EXPECT_EQ(-7, motion.getY());
    MouseEvent wheel = GlutSystem::glut2vsdkWheelEvent(0, -1, 4, 8);
    EXPECT_EQ(-1, wheel.getClicks());
    EXPECT_EQ(4, wheel.getX()); EXPECT_EQ(8, wheel.getY());
}
