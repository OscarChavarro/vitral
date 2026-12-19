#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/cocoa/CocoaKeyboard.h"

TEST(CocoaKeyboardTest, given_theVirtualKeyCodes_when_askingTheirKeys_then_theyAreTheOnesOfTheirPositions)
{
    // kVK_ANSI_A, kVK_Return, kVK_Escape, kVK_F12, kVK_LeftArrow, kVK_RightOption and kVK_ANSI_KeypadEnter
    EXPECT_EQ(+KeyEvent::KEY_a, CocoaKeyboard::getKey(0));
    EXPECT_EQ(+KeyEvent::KEY_ENTER, CocoaKeyboard::getKey(36));
    EXPECT_EQ(+KeyEvent::KEY_ESC, CocoaKeyboard::getKey(53));
    EXPECT_EQ(+KeyEvent::KEY_F12, CocoaKeyboard::getKey(111));
    EXPECT_EQ(+KeyEvent::KEY_LEFT, CocoaKeyboard::getKey(123));
    EXPECT_EQ(+KeyEvent::KEY_RALT, CocoaKeyboard::getKey(61));
    EXPECT_EQ(+KeyEvent::KEY_NUMENTER, CocoaKeyboard::getKey(76));
    EXPECT_EQ(+KeyEvent::KEY_NONE, CocoaKeyboard::getKey(1000));
}
