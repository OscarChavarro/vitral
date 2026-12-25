#include <gtest/gtest.h>
#include <memory>
#include <GLFW/glfw3.h>
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

TEST(GlfwSystemTest, EmptyLabelsHaveNoOpaquePixels)
{
    for (const char* text : {"", static_cast<const char*>(nullptr)}) {
        std::unique_ptr<RGBAImageUncompressed> image(
            GlfwSystem::calculateLabelImage(text, ColorRgb(1, 0, 0), 0));
        ASSERT_GT(image->getXSize(), 0); ASSERT_GT(image->getYSize(), 0);
        for (int y = 0; y < image->getYSize(); ++y)
            for (int x = 0; x < image->getXSize(); ++x) {
                RGBAPixel pixel;
                image->getPixelRgba(x, y, &pixel);
                EXPECT_EQ(0, pixel.getA());
            }
    }
}

TEST(GlfwSystemTest, RasterizedLabelsPreserveColorAndScaleWithFontSize)
{
    std::unique_ptr<RGBAImageUncompressed> small(
        GlfwSystem::calculateLabelImage("Hello", ColorRgb(1, 0.5, 0), 10));
    std::unique_ptr<RGBAImageUncompressed> large(
        GlfwSystem::calculateLabelImage("Hello", ColorRgb(1, 0.5, 0), 24));
    if (small->getXSize() == 1) GTEST_SKIP() << "FreeType or a label font is unavailable";
    EXPECT_GT(large->getXSize(), small->getXSize());
    EXPECT_GT(large->getYSize(), small->getYSize());
    bool opaque = false, transparent = false;
    for (int y = 0; y < large->getYSize(); ++y) {
        for (int x = 0; x < large->getXSize(); ++x) {
            RGBAPixel pixel;
            large->getPixelRgba(x, y, &pixel);
            EXPECT_EQ(255, static_cast<unsigned char>(pixel.getR()));
            EXPECT_EQ(127, static_cast<unsigned char>(pixel.getG()));
            EXPECT_EQ(0, pixel.getB());
            opaque |= pixel.getA() != 0;
            transparent |= pixel.getA() == 0;
        }
    }
    EXPECT_TRUE(opaque); EXPECT_TRUE(transparent);
}

TEST(GlfwSystemTest, Utf8LabelsIncludeMultibyteCharacters)
{
    std::unique_ptr<RGBAImageUncompressed> single(
        GlfwSystem::calculateLabelImage("A", ColorRgb(1, 1, 1), 14));
    std::unique_ptr<RGBAImageUncompressed> unicode(
        GlfwSystem::calculateLabelImage(u8"Aé€😀", ColorRgb(1, 1, 1), 14));
    if (single->getXSize() == 1) GTEST_SKIP() << "FreeType or a label font is unavailable";
    EXPECT_GT(unicode->getXSize(), single->getXSize());
    EXPECT_EQ(unicode->getYSize(), single->getYSize());
}

TEST(GlfwSystemTest, LettersDigitsAndModifiers)
{
    for (int mods = 0; mods < 8; ++mods) {
        int expectedModifiers = 0;
        if (mods & GLFW_MOD_SHIFT) expectedModifiers |= KeyEvent::MASK_SHIFT;
        if (mods & GLFW_MOD_CONTROL) expectedModifiers |= KeyEvent::MASK_CTRL;
        if (mods & GLFW_MOD_ALT) expectedModifiers |= KeyEvent::MASK_ALT;
        for (int i = 0; i < 26; ++i) {
            SCOPED_TRACE(i);
            KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(GLFW_KEY_A + i, mods);
            EXPECT_EQ((mods & GLFW_MOD_SHIFT ? KeyEvent::KEY_A : KeyEvent::KEY_a) + i, event.getKeycode());
            EXPECT_EQ((mods & GLFW_MOD_SHIFT ? 'A' : 'a') + i, event.getUnicodeId());
            EXPECT_EQ(expectedModifiers, event.getModifierMask());
        }
        for (int i = 0; i < 10; ++i) {
            KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(GLFW_KEY_0 + i, mods);
            EXPECT_EQ(KeyEvent::KEY_0 + i, event.getKeycode());
            EXPECT_EQ('0' + i, event.getUnicodeId());
        }
    }
}

TEST(GlfwSystemTest, SpecialKeysAndPunctuation)
{
    const int keys[][3] = {
        {GLFW_KEY_ESCAPE, KeyEvent::KEY_ESC, 0},
        {GLFW_KEY_BACKSPACE, KeyEvent::KEY_BACKSPACE, 0},
        {GLFW_KEY_TAB, KeyEvent::KEY_TAB, 0},
        {GLFW_KEY_ENTER, KeyEvent::KEY_ENTER, 0},
        {GLFW_KEY_UP, KeyEvent::KEY_UP, 0}, {GLFW_KEY_DOWN, KeyEvent::KEY_DOWN, 0},
        {GLFW_KEY_LEFT, KeyEvent::KEY_LEFT, 0}, {GLFW_KEY_RIGHT, KeyEvent::KEY_RIGHT, 0},
        {GLFW_KEY_HOME, KeyEvent::KEY_HOME, 0}, {GLFW_KEY_END, KeyEvent::KEY_END, 0},
        {GLFW_KEY_PAGE_UP, KeyEvent::KEY_PAGEUP, 0}, {GLFW_KEY_PAGE_DOWN, KeyEvent::KEY_PAGEDOWN, 0},
        {GLFW_KEY_INSERT, KeyEvent::KEY_INSERT, 0}, {GLFW_KEY_DELETE, KeyEvent::KEY_DELETE, 0},
        {GLFW_KEY_SPACE, KeyEvent::KEY_SPACE, ' '}, {GLFW_KEY_PERIOD, KeyEvent::KEY_PERIOD, '.'},
        {GLFW_KEY_COMMA, KeyEvent::KEY_COMMA, ','}, {GLFW_KEY_MINUS, KeyEvent::KEY_MINUS, '-'},
        {GLFW_KEY_SEMICOLON, KeyEvent::KEY_SEMICOLON, ';'},
        {GLFW_KEY_APOSTROPHE, KeyEvent::KEY_APOSTROPHE, '\''},
        {GLFW_KEY_GRAVE_ACCENT, KeyEvent::KEY_GRAVE, '`'},
        {GLFW_KEY_LEFT_BRACKET, KeyEvent::KEY_LEFTBRACKET, '['},
        {GLFW_KEY_RIGHT_BRACKET, KeyEvent::KEY_RIGHTBRACKET, ']'},
        {GLFW_KEY_BACKSLASH, KeyEvent::KEY_BACKSLASH, '\\'},
        {GLFW_KEY_WORLD_1, KeyEvent::KEY_NONUSBACKSLASH, '\\'},
        {GLFW_KEY_SLASH, KeyEvent::KEY_SLASH, '/'},
        {GLFW_KEY_PAUSE, KeyEvent::KEY_PAUSE, 0},
        {GLFW_KEY_SCROLL_LOCK, KeyEvent::KEY_SCROLLLOCK, 0},
        {GLFW_KEY_EQUAL, KeyEvent::KEY_EQUALS, '='}, {GLFW_KEY_UNKNOWN, KeyEvent::KEY_NONE, 0}
    };
    for (const auto& key : keys) {
        SCOPED_TRACE(key[0]);
        KeyEvent event = GlfwSystem::glfw2vsdkSpecialKeyEvent(key[0], 0);
        EXPECT_EQ(key[1], event.getKeycode());
        EXPECT_EQ(key[2], event.getUnicodeId());
    }
    for (int i = 0; i < 12; ++i)
        EXPECT_EQ(KeyEvent::KEY_F1 + i,
                  GlfwSystem::glfw2vsdkSpecialKeyEvent(GLFW_KEY_F1 + i, 0).getKeycode());
}

TEST(GlfwSystemTest, MousePressReleaseMotionAndWheel)
{
    const int buttons[][3] = {
        {GLFW_MOUSE_BUTTON_LEFT, MouseEvent::BUTTON1, MouseEvent::BUTTON1_DOWN_MASK},
        {GLFW_MOUSE_BUTTON_MIDDLE, MouseEvent::BUTTON2, MouseEvent::BUTTON2_DOWN_MASK},
        {GLFW_MOUSE_BUTTON_RIGHT, MouseEvent::BUTTON3, MouseEvent::BUTTON3_DOWN_MASK},
        {GLFW_MOUSE_BUTTON_8, 0, 0}
    };
    for (const auto& button : buttons) {
        for (int action : {GLFW_PRESS, GLFW_RELEASE}) {
            MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button[0], action, 12.9, -3.8);
            EXPECT_EQ(button[1], event.getButton());
            EXPECT_EQ(action == GLFW_PRESS ? button[2] : 0, event.getModifiers());
            EXPECT_EQ(12, event.getX()); EXPECT_EQ(-3, event.getY());
        }
    }
    MouseEvent motion = GlfwSystem::glfw2vsdkMotionEvent(5.9, -7.1);
    EXPECT_EQ(5, motion.getX()); EXPECT_EQ(-7, motion.getY());
    EXPECT_EQ(0, motion.getModifiers());
    EXPECT_EQ(-2, GlfwSystem::glfw2vsdkWheelEvent(0, -2).getClicks());
    EXPECT_EQ(0, GlfwSystem::glfw2vsdkWheelEvent(1, 0).getClicks());
}
