#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/cocoa/CocoaSystem.h"

namespace
{
constexpr unsigned long SHIFT = CocoaEvent::FLAG_SHIFT;
constexpr unsigned long CONTROL = CocoaEvent::FLAG_CONTROL;
constexpr unsigned long OPTION = CocoaEvent::FLAG_OPTION;
constexpr unsigned long COMMAND = CocoaEvent::FLAG_COMMAND;

CocoaEvent key(int type, unsigned int keyCode, unsigned int character, unsigned int baseCharacter,
               unsigned long flags)
{
    const char text[] = {static_cast<char>(character), 0};
    return CocoaEvent(type, true, keyCode, flags, java::String(text), character, baseCharacter);
}

KeyEvent convert(unsigned int keyCode, unsigned int character, unsigned int baseCharacter, unsigned long flags)
{
    return CocoaSystem::cocoa2vsdkKeyEvent(key(CocoaEvent::KEY_DOWN, keyCode, character, baseCharacter, flags));
}

CocoaEvent mouse(int type, int button, unsigned long flags, unsigned long pressedButtons)
{
    return CocoaEvent(type, true, true, 11.75, 22.25, 0.0, 0.0, button, false, flags, pressedButtons);
}

CocoaEvent wheel(double deltaY, bool precise)
{
    return CocoaEvent(CocoaEvent::WHEEL, true, true, 3.0, 4.0, 0.0, deltaY, 0, precise, 0, 0);
}
}

TEST(CocoaSystemTest, given_keysWithCharacter_when_converting_then_theyAreTheOnesOfTheirCharacters)
{
    const struct
    {
        unsigned int keyCode;
        char character;
        int key;
    } keys[] = {
        // The positions of A and Q of a US keyboard, and a French one, which swaps them
        {0, 'a', KeyEvent::KEY_a}, {0, 'A', KeyEvent::KEY_A}, {12, 'a', KeyEvent::KEY_a}, {26, '7', KeyEvent::KEY_7},
        {49, ' ', KeyEvent::KEY_SPACE}, {42, '\\', KeyEvent::KEY_BACKSLASH}, {24, '+', KeyEvent::KEY_NONE},
        {89, '7', KeyEvent::KEY_NUM7}, {75, '/', KeyEvent::KEY_NUMSLASH}, {69, '+', KeyEvent::KEY_NUMPLUS},
        {65, '.', KeyEvent::KEY_NUMPERIOD},
    };
    for (const auto &entry : keys)
    {
        SCOPED_TRACE(entry.keyCode);
        const KeyEvent event = convert(entry.keyCode, static_cast<unsigned int>(entry.character),
                                       static_cast<unsigned int>(entry.character), 0);
        EXPECT_EQ(entry.key, event.getKeycode());
        EXPECT_EQ(entry.character, event.getUnicodeId());
        EXPECT_EQ(0, event.getModifierMask());
    }
}

TEST(CocoaSystemTest, given_keysWithoutCharacter_when_converting_then_theyAreTheOnesOfTheirPositions)
{
    const KeyEvent up = convert(126, 0xF700, 0xF700, 0);
    EXPECT_EQ(+KeyEvent::KEY_UP, up.getKeycode());
    EXPECT_EQ(0, up.getUnicodeId());
    EXPECT_EQ(+KeyEvent::KEY_F12, convert(111, 0xF70F, 0xF70F, 0).getKeycode());
    EXPECT_EQ('\n', convert(36, '\r', '\r', 0).getUnicodeId());
    EXPECT_EQ(+KeyEvent::KEY_NUMENTER, convert(76, 3, 3, 0).getKeycode());
    EXPECT_EQ('\b', convert(51, 127, 127, 0).getUnicodeId());
    EXPECT_EQ(127, convert(117, 0xF728, 0xF728, 0).getUnicodeId());
    EXPECT_EQ(27, convert(53, 27, 27, 0).getUnicodeId());
    // F20, which VITRAL does not have
    const KeyEvent none = convert(90, 0xF717, 0xF717, 0);
    EXPECT_EQ(+KeyEvent::KEY_NONE, none.getKeycode());
    EXPECT_EQ(0, none.getUnicodeId());
}

TEST(CocoaSystemTest, given_controlAndALetter_when_converting_then_theLetterStaysInTheKey)
{
    const KeyEvent undo = convert(6, 26, 'z', CONTROL);
    EXPECT_EQ(+KeyEvent::KEY_z, undo.getKeycode());
    EXPECT_EQ(26, undo.getUnicodeId());
    EXPECT_EQ(+KeyEvent::MASK_CTRL, undo.getModifierMask());
    const KeyEvent redo = convert(6, 26, 'Z', CONTROL | SHIFT | COMMAND);
    EXPECT_EQ(+KeyEvent::KEY_Z, redo.getKeycode());
    EXPECT_EQ(KeyEvent::MASK_CTRL | KeyEvent::MASK_SHIFT | KeyEvent::MASK_WINKEY, redo.getModifierMask());
}

TEST(CocoaSystemTest, given_optionAndAKey_when_converting_then_theCharacterOfAKeyWinsOverTheLetter)
{
    const KeyEvent letter = convert(0, 0xE5, 'a', OPTION);
    EXPECT_EQ(+KeyEvent::KEY_a, letter.getKeycode());
    EXPECT_EQ(static_cast<char>(0xE5), letter.getUnicodeId());
    EXPECT_EQ(+KeyEvent::MASK_ALT, letter.getModifierMask());
    EXPECT_EQ(+KeyEvent::KEY_LEFTBRACKET, convert(23, '[', '5', OPTION).getKeycode());
    EXPECT_EQ(0, convert(31, 0x0153, 'o', OPTION).getUnicodeId());
}

TEST(CocoaSystemTest, given_theModifiers_when_askingIfTheyArePressed_then_theFlagOfTheirSideSaysIt)
{
    const CocoaEvent rightShift = key(CocoaEvent::MODIFIERS, 60, 0, 0, SHIFT | 0x0004);
    EXPECT_TRUE(CocoaSystem::isKeyPressed(rightShift));
    EXPECT_EQ(+KeyEvent::KEY_RSHIFT, CocoaSystem::cocoa2vsdkKeyEvent(rightShift).getKeycode());
    EXPECT_EQ(+KeyEvent::MASK_SHIFT, CocoaSystem::cocoa2vsdkKeyEvent(rightShift).getModifierMask());
    // The left one goes up while the right one is down
    EXPECT_FALSE(CocoaSystem::isKeyPressed(key(CocoaEvent::MODIFIERS, 56, 0, 0, SHIFT | 0x0004)));
    EXPECT_TRUE(CocoaSystem::isKeyPressed(key(CocoaEvent::MODIFIERS, 57, 0, 0, CocoaEvent::FLAG_CAPS_LOCK)));
    EXPECT_FALSE(CocoaSystem::isKeyPressed(key(CocoaEvent::MODIFIERS, 57, 0, 0, 0)));
    EXPECT_TRUE(CocoaSystem::isKeyPressed(key(CocoaEvent::KEY_DOWN, 0, 'a', 'a', 0)));
    EXPECT_FALSE(CocoaSystem::isKeyPressed(key(CocoaEvent::KEY_UP, 0, 'a', 'a', 0)));
}

TEST(CocoaSystemTest, given_theKeys_when_askingIfTheyTypeText_then_onlyThePrintableOnesDo)
{
    EXPECT_TRUE(CocoaSystem::isText(key(CocoaEvent::KEY_DOWN, 0, 'a', 'a', 0)));
    EXPECT_FALSE(CocoaSystem::isText(key(CocoaEvent::KEY_UP, 0, 'a', 'a', 0)));
    EXPECT_FALSE(CocoaSystem::isText(key(CocoaEvent::KEY_DOWN, 36, '\r', '\r', 0)));
    EXPECT_FALSE(CocoaSystem::isText(key(CocoaEvent::KEY_DOWN, 51, 127, 127, 0)));
    EXPECT_FALSE(CocoaSystem::isText(key(CocoaEvent::KEY_DOWN, 126, 0xF700, 0xF700, 0)));
}

TEST(CocoaSystemTest, given_aButton_when_converting_then_thePressHasItsMaskAndTheReleaseDoesNot)
{
    const MouseEvent press =
        CocoaSystem::cocoa2vsdkMouseEvent(mouse(CocoaEvent::MOUSE_DOWN, CocoaEvent::BUTTON_RIGHT, SHIFT, 2));
    EXPECT_EQ(11, press.getX());
    EXPECT_EQ(22, press.getY());
    EXPECT_EQ(+MouseEvent::BUTTON3, press.getButton());
    EXPECT_EQ(MouseEvent::BUTTON3_DOWN_MASK | CocoaSystem::SHIFT_DOWN_MASK, press.getModifiers());
    const MouseEvent release =
        CocoaSystem::cocoa2vsdkMouseEvent(mouse(CocoaEvent::MOUSE_UP, CocoaEvent::BUTTON_RIGHT, CONTROL, 2));
    EXPECT_EQ(+MouseEvent::CTRL_DOWN_MASK, release.getModifiers());
    EXPECT_EQ(4, CocoaSystem::cocoa2vsdkMouseEvent(mouse(CocoaEvent::MOUSE_DOWN, 3, 0, 8)).getButton());
}

TEST(CocoaSystemTest, given_aDrag_when_converting_then_itHasTheMasksOfTheButtonsAndNoButton)
{
    const MouseEvent drag =
        CocoaSystem::cocoa2vsdkMouseEvent(mouse(CocoaEvent::MOUSE_MOVED, CocoaEvent::BUTTON_LEFT, COMMAND | OPTION, 5));
    EXPECT_EQ(0, drag.getButton());
    EXPECT_EQ(MouseEvent::BUTTON1_DOWN_MASK | MouseEvent::BUTTON2_DOWN_MASK | CocoaSystem::META_DOWN_MASK |
                  CocoaSystem::ALT_DOWN_MASK,
              drag.getModifiers());
}

TEST(CocoaSystemTest, given_theWheel_when_converting_then_upIsANegativeRotation)
{
    EXPECT_EQ(-1, CocoaSystem::cocoa2vsdkWheelEvent(wheel(0.1, false)).getClicks());
    EXPECT_EQ(2, CocoaSystem::cocoa2vsdkWheelEvent(wheel(-2.0, false)).getClicks());
    EXPECT_EQ(-2, CocoaSystem::cocoa2vsdkWheelEvent(wheel(15.0, true)).getClicks());
    EXPECT_EQ(0, CocoaSystem::cocoa2vsdkWheelEvent(wheel(0.0, true)).getClicks());
}
