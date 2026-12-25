#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"

/**
Exercises the state and the keyboard editing of an input gizmo, which only
depend on vitral key events.

C++ counterpart of Java's `InputGizmoTest`.
*/

namespace {

const double EPS = 1.0e-9;

InputGizmo createGizmo()
{
    InputGizmo gizmo(3);

    gizmo.setValue(0, 1.5);
    gizmo.setValue(1, -2.25);
    gizmo.setValue(2, 0.0004);
    return gizmo;
}

KeyEvent character(char unicode)
{
    KeyEvent event;

    event.setUnicodeId(unicode);
    return event;
}

KeyEvent key(int keycode)
{
    KeyEvent event;

    event.setKeycode(keycode);
    return event;
}

void type(InputGizmo& gizmo, const char* text)
{
    for ( const char* c = text; *c != '\0'; c++ ) {
        gizmo.processKeyPressedEvent(character(*c));
    }
}

double step(InputGizmo& gizmo, int keycode)
{
    gizmo.processKeyPressedEvent(key(keycode));
    double result = gizmo.getValuesWithEdits().get(gizmo.getSelectedField());

    EXPECT_TRUE(gizmo.consumeCommit());
    gizmo.cancelEditing();
    return result;
}

} // namespace

TEST(InputGizmoTest, given_noEdition_when_displayed_then_showsValuesWithThreeDecimals)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    java::String text = InputGizmo::format(-0.0001);

    // Assert
    EXPECT_STREQ(gizmo.getDisplayText(0).c_str(), "1.500");
    EXPECT_STREQ(gizmo.getDisplayText(1).c_str(), "-2.250");
    EXPECT_STREQ(gizmo.getDisplayText(2).c_str(), "0.000");
    EXPECT_STREQ(text.c_str(), "0.000");
}

TEST(InputGizmoTest, given_twoDecimals_when_displayed_then_showsValuesWithTwoDecimals)
{
    // 1. Arrange
    InputGizmo gizmo(3, 2, 3);

    gizmo.setValue(0, 45.678);
    gizmo.setValue(1, -179.999);
    gizmo.setValue(2, -0.004);

    // Action
    java::String firstText = InputGizmo::format(-0.004, 2);
    java::String secondText = InputGizmo::format(-0.006, 2);

    // Assert
    EXPECT_EQ(gizmo.getDecimals(), 2);
    EXPECT_STREQ(gizmo.getDisplayText(0).c_str(), "45.68");
    EXPECT_STREQ(gizmo.getDisplayText(1).c_str(), "-180.00");
    EXPECT_STREQ(gizmo.getDisplayText(2).c_str(), "0.00");
    EXPECT_STREQ(firstText.c_str(), "0.00");
    EXPECT_STREQ(secondText.c_str(), "-0.01");
}

TEST(InputGizmoTest, given_gizmoWidth_when_referenceTextAsked_then_hasTheDigitsOfItsBoxes)
{
    // Action / Assert
    EXPECT_STREQ(InputGizmo(3).getReferenceText().c_str(), "-0.000");
    EXPECT_STREQ(InputGizmo(3, 2, 3).getReferenceText().c_str(), "-000.00");
    EXPECT_STREQ(InputGizmo(1, 0, 2).getReferenceText().c_str(), "-00");
}

TEST(InputGizmoTest, given_twoDecimalsGizmo_when_typingMoreDecimals_then_areNotAccepted)
{
    // 1. Arrange
    InputGizmo gizmo(2, 2, 3);

    // Action
    type(gizmo, "12.3456");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "12.34");
    EXPECT_NEAR(gizmo.getValuesWithEdits().get(0), 12.34, EPS);
}

TEST(InputGizmoTest, given_twoDecimalsGizmo_when_typingNegativeNumberAndInteger_then_areAccepted)
{
    // 1. Arrange
    InputGizmo gizmo(2, 2, 3);

    // Action
    type(gizmo, "-170");
    gizmo.selectNextField();
    type(gizmo, ".5");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "-170");
    EXPECT_STREQ(gizmo.getEditText(1).c_str(), "0.5");
}

TEST(InputGizmoTest, given_noDecimalsGizmo_when_typingPoint_then_isNotAccepted)
{
    // 1. Arrange
    InputGizmo gizmo(1, 0, 3);

    // Action
    type(gizmo, "12.5");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "125");
}

TEST(InputGizmoTest, given_defaultGizmo_when_typingManyDecimals_then_keepsAcceptingThem)
{
    // 1. Arrange
    InputGizmo gizmo(3);

    // Action
    type(gizmo, "1.23456");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "1.23456");
}

TEST(InputGizmoTest, given_highlight_when_colorAsked_then_highlightedFieldsAreYellow)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();
    ColorRgb red(1, 0, 0);

    // Action
    gizmo.setFieldColor(0, red);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getFieldDisplayColor(0), red));

    // Action
    gizmo.setFieldHighlighted(0, true);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getFieldDisplayColor(0), InputGizmo::HIGHLIGHT_COLOR));
}

TEST(InputGizmoTest, given_tabKey_when_pressed_then_selectionCyclesForwardAndBackward)
{
    // 1. Arrange
    KeyEvent shiftTab = key(KeyEvent::KEY_TAB);
    shiftTab.setModifierMask(KeyEvent::MASK_SHIFT);

    // Action
    InputGizmo gizmo = createGizmo();

    // Assert
    EXPECT_EQ(gizmo.getSelectedField(), 0);

    // Action
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_TAB));

    // Assert
    EXPECT_EQ(gizmo.getSelectedField(), 1);

    // Action
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_TAB));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_TAB));

    // Assert
    EXPECT_EQ(gizmo.getSelectedField(), 0);

    // Action
    gizmo.processKeyPressedEvent(shiftTab);

    // Assert
    EXPECT_EQ(gizmo.getSelectedField(), 2);
}

TEST(InputGizmoTest, given_digitsOverUneditedField_when_typed_then_replaceItsValue)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    type(gizmo, "12.5");

    // Assert
    EXPECT_TRUE(gizmo.isEditing(0));
    EXPECT_STREQ(gizmo.getDisplayText(0).c_str(), "12.5");
    EXPECT_STREQ(gizmo.getDisplayText(1).c_str(), "-2.250");
}

TEST(InputGizmoTest, given_numericKeypadKeys_when_pressed_then_areTypedToo)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    // Numeric keypad events only have a key code
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NUM7));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NUMPERIOD));
    gizmo.processKeyPressedEvent(character(','));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NUM2));

    // Assert
    // The second point is ignored
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "7.2");
}

TEST(InputGizmoTest, given_pointFirst_when_typed_then_startsWithZero)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    type(gizmo, ".5");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "0.5");
}

TEST(InputGizmoTest, given_minusFirst_when_typed_then_startsANegativeNumber)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    type(gizmo, "-3.5");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "-3.5");
    EXPECT_NEAR(gizmo.getValuesWithEdits().get(0), -3.5, EPS);
}

TEST(InputGizmoTest, given_minusKeyCodes_when_pressed_then_areConsumedAndStartNegativeNumbers)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    bool isKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_MINUS));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_MINUS));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_NUM4));

    // Assert
    // `-` is consumed even when nothing is being edited
    EXPECT_TRUE(isKeyConsumed);
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "-4");
}

TEST(InputGizmoTest, given_minusKey_when_pressedAgain_then_changesTheSign)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    type(gizmo, "-3");

    // Action
    type(gizmo, "-");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "3");

    // Action
    type(gizmo, "-");

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "-3");
}

TEST(InputGizmoTest, given_minusAlone_when_committed_then_isIgnored)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    type(gizmo, "-");

    // Action
    java::ArrayList<double> result = gizmo.getValuesWithEdits();

    // Assert
    EXPECT_NEAR(result.get(0), 1.5, EPS);
}

TEST(InputGizmoTest, given_backspaceOverUneditedField_when_pressed_then_deletesLastCharacterShown)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_BACKSPACE));
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_BACKSPACE));

    // Assert
    EXPECT_STREQ(gizmo.getEditText(0).c_str(), "1.5");
}

TEST(InputGizmoTest, given_enterWithoutEdition_when_pressed_then_isNotConsumed)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    bool isFirstKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_ENTER));
    bool isSecondKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_ESC));
    type(gizmo, "1");
    bool isThirdKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_ENTER));
    bool isFourthKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_ESC));

    // Assert
    EXPECT_FALSE(isFirstKeyConsumed);
    EXPECT_FALSE(isSecondKeyConsumed);
    EXPECT_TRUE(isThirdKeyConsumed);
    EXPECT_TRUE(isFourthKeyConsumed);
}

TEST(InputGizmoTest, given_editedFields_when_enterPressed_then_commitMergesOnlyValidEdits)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    type(gizmo, "-7.125");
    gizmo.selectNextField();
    gizmo.selectNextField();
    type(gizmo, "9");
    gizmo.selectPreviousField();
    for ( int i = 0; i < 6; i++ ) {
        gizmo.processKeyPressedEvent(key(KeyEvent::KEY_BACKSPACE));
    }

    // Action
    bool used = gizmo.processKeyPressedEvent(key(KeyEvent::KEY_ENTER));
    java::ArrayList<double> result = gizmo.getValuesWithEdits();

    // Assert
    // Y was emptied, so it keeps its value
    EXPECT_TRUE(used);
    EXPECT_TRUE(gizmo.consumeCommit());
    EXPECT_FALSE(gizmo.consumeCommit());
    EXPECT_NEAR(result.get(0), -7.125, EPS);
    EXPECT_NEAR(result.get(1), -2.25, EPS);
    EXPECT_NEAR(result.get(2), 9.0, EPS);
}

TEST(InputGizmoTest, given_editedFields_when_escapePressed_then_editionIsDiscarded)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    type(gizmo, "8");

    // Action
    gizmo.processKeyPressedEvent(key(KeyEvent::KEY_ESC));

    // Assert
    EXPECT_FALSE(gizmo.isEditing());
    EXPECT_STREQ(gizmo.getDisplayText(0).c_str(), "1.500");
}

TEST(InputGizmoTest, given_keysWithControl_when_pressed_then_areNotConsumed)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();
    KeyEvent ctrlOne = character('1');

    ctrlOne.setModifierMask(KeyEvent::MASK_CTRL);

    // Action
    bool isFirstKeyConsumed = gizmo.consumesKey(ctrlOne);
    bool isSecondKeyConsumed = gizmo.consumesKey(character('x'));

    // Assert
    EXPECT_FALSE(isFirstKeyConsumed);
    EXPECT_FALSE(isSecondKeyConsumed);
}

TEST(InputGizmoTest, given_veryLongText_when_typed_then_isLimited)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    // Action
    type(gizmo, "1234567890123456789");

    // Assert
    ASSERT_EQ((long)gizmo.getEditText(0).length(), 12);
}

TEST(InputGizmoTest, given_steppingKeys_when_pressed_then_selectedValueChangesByTheirStep)
{
    // 1. Arrange
    InputGizmo gizmo(3);

    // Action
    double keyRightStep = step(gizmo, KeyEvent::KEY_RIGHT);
    double keyLeftStep = step(gizmo, KeyEvent::KEY_LEFT);
    double keyUpStep = step(gizmo, KeyEvent::KEY_UP);
    double keyDownStep = step(gizmo, KeyEvent::KEY_DOWN);
    double keyPageupStep = step(gizmo, KeyEvent::KEY_PAGEUP);
    double keyPagedownStep = step(gizmo, KeyEvent::KEY_PAGEDOWN);

    // Assert
    EXPECT_NEAR(keyRightStep, 0.1, EPS);
    EXPECT_NEAR(keyLeftStep, -0.1, EPS);
    EXPECT_NEAR(keyUpStep, 1.0, EPS);
    EXPECT_NEAR(keyDownStep, -1.0, EPS);
    EXPECT_NEAR(keyPageupStep, 5.0, EPS);
    EXPECT_NEAR(keyPagedownStep, -5.0, EPS);
}

TEST(InputGizmoTest, given_steppingKey_when_pressedOverTypedNumber_then_stepsFromTheTypedNumber)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();

    type(gizmo, "10");

    // Action
    double result = step(gizmo, KeyEvent::KEY_PAGEDOWN);

    // Assert
    EXPECT_NEAR(result, 5.0, EPS);
}

TEST(InputGizmoTest, given_repeatedSmallSteps_when_pressed_then_doNotAccumulateNoise)
{
    // 1. Arrange
    InputGizmo gizmo(1);

    // Action
    for ( int i = 0; i < 30; i++ ) {
        gizmo.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT));
        gizmo.setValue(0, gizmo.getValuesWithEdits().get(0));
        gizmo.consumeCommit();
        gizmo.cancelEditing();
    }

    // Assert
    EXPECT_STREQ(InputGizmo::format(gizmo.getValue(0)).c_str(), "3.000");
    EXPECT_EQ(gizmo.getValue(0), 3.0);
}

TEST(InputGizmoTest, given_steppingKeyWithControl_when_pressed_then_isNotConsumed)
{
    // 1. Arrange
    InputGizmo gizmo = createGizmo();
    KeyEvent ctrlUp = key(KeyEvent::KEY_UP);

    ctrlUp.setModifierMask(KeyEvent::MASK_CTRL);

    // Action
    bool isFirstKeyConsumed = gizmo.consumesKey(ctrlUp);
    bool isSecondKeyConsumed = gizmo.consumesKey(key(KeyEvent::KEY_PAGEUP));

    // Assert
    EXPECT_FALSE(isFirstKeyConsumed);
    EXPECT_TRUE(isSecondKeyConsumed);
}
