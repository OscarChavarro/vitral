package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.KeyEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the state and the keyboard editing of an input gizmo, which only
depend on vitral key events.
 */
class InputGizmoTest
{
    private static final double EPS = 1.0e-9;

    private static InputGizmo createGizmo()
    {
        InputGizmo gizmo = new InputGizmo(3);

        gizmo.setValue(0, 1.5);
        gizmo.setValue(1, -2.25);
        gizmo.setValue(2, 0.0004);
        return gizmo;
    }

    private static KeyEvent character(char unicode)
    {
        KeyEvent event = new KeyEvent();

        event.setUnicodeId(unicode);
        return event;
    }

    private static KeyEvent key(int keycode)
    {
        KeyEvent event = new KeyEvent();

        event.setKeycode(keycode);
        return event;
    }

    private static void type(InputGizmo gizmo, String text)
    {
        for ( char c : text.toCharArray() ) {
            gizmo.processKeyPressedEvent(character(c));
        }
    }

    @Test
    void given_noEdition_when_displayed_then_showsValuesWithThreeDecimals()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        String text = InputGizmo.format(-0.0001);

        // Assert
        assertThat(gizmo.getDisplayText(0)).isEqualTo("1.500");
        assertThat(gizmo.getDisplayText(1)).isEqualTo("-2.250");
        assertThat(gizmo.getDisplayText(2)).isEqualTo("0.000");
        assertThat(text).isEqualTo("0.000");
    }

    @Test
    void given_twoDecimals_when_displayed_then_showsValuesWithTwoDecimals()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(3, 2, 3);

        gizmo.setValue(0, 45.678);
        gizmo.setValue(1, -179.999);
        gizmo.setValue(2, -0.004);

        // Action
        String firstText = InputGizmo.format(-0.004, 2);
        String secondText = InputGizmo.format(-0.006, 2);

        // Assert
        assertThat(gizmo.getDecimals()).isEqualTo(2);
        assertThat(gizmo.getDisplayText(0)).isEqualTo("45.68");
        assertThat(gizmo.getDisplayText(1)).isEqualTo("-180.00");
        assertThat(gizmo.getDisplayText(2)).isEqualTo("0.00");
        assertThat(firstText).isEqualTo("0.00");
        assertThat(secondText).isEqualTo("-0.01");
    }

    @Test
    void given_gizmoWidth_when_referenceTextAsked_then_hasTheDigitsOfItsBoxes()
    {
        // Action / Assert
        assertThat(new InputGizmo(3).getReferenceText()).isEqualTo("-0.000");
        assertThat(new InputGizmo(3, 2, 3).getReferenceText()).isEqualTo("-000.00");
        assertThat(new InputGizmo(1, 0, 2).getReferenceText()).isEqualTo("-00");
    }

    @Test
    void given_twoDecimalsGizmo_when_typingMoreDecimals_then_areNotAccepted()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(2, 2, 3);

        // Action
        type(gizmo, "12.3456");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("12.34");
        assertThat(gizmo.getValuesWithEdits()[0]).isCloseTo(12.34, offset(EPS));
    }

    @Test
    void given_twoDecimalsGizmo_when_typingNegativeNumberAndInteger_then_areAccepted()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(2, 2, 3);

        // Action
        type(gizmo, "-170");
        gizmo.selectNextField();
        type(gizmo, ".5");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("-170");
        assertThat(gizmo.getEditText(1)).isEqualTo("0.5");
    }

    @Test
    void given_noDecimalsGizmo_when_typingPoint_then_isNotAccepted()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(1, 0, 3);

        // Action
        type(gizmo, "12.5");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("125");
    }

    @Test
    void given_defaultGizmo_when_typingManyDecimals_then_keepsAcceptingThem()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(3);

        // Action
        type(gizmo, "1.23456");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("1.23456");
    }

    @Test
    void given_highlight_when_colorAsked_then_highlightedFieldsAreYellow()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();
        ColorRgb red = new ColorRgb(1, 0, 0);

        // Action
        gizmo.setFieldColor(0, red);

        // Assert
        assertThat(gizmo.getFieldDisplayColor(0)).isEqualTo(red);

        // Action
        gizmo.setFieldHighlighted(0, true);

        // Assert
        assertThat(gizmo.getFieldDisplayColor(0)).isEqualTo(InputGizmo.HIGHLIGHT_COLOR);
    }

    @Test
    void given_tabKey_when_pressed_then_selectionCyclesForwardAndBackward()
    {
        // 1. Arrange
        KeyEvent shiftTab = key(KeyEvent.KEY_TAB);
        shiftTab.setModifierMask(KeyEvent.MASK_SHIFT);

        // Action
        InputGizmo gizmo = createGizmo();

        // Assert
        assertThat(gizmo.getSelectedField()).isEqualTo(0);

        // Action
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_TAB));

        // Assert
        assertThat(gizmo.getSelectedField()).isEqualTo(1);

        // Action
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_TAB));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_TAB));

        // Assert
        assertThat(gizmo.getSelectedField()).isEqualTo(0);

        // Action
        gizmo.processKeyPressedEvent(shiftTab);

        // Assert
        assertThat(gizmo.getSelectedField()).isEqualTo(2);
    }

    @Test
    void given_digitsOverUneditedField_when_typed_then_replaceItsValue()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        type(gizmo, "12.5");

        // Assert
        assertThat(gizmo.isEditing(0)).isTrue();
        assertThat(gizmo.getDisplayText(0)).isEqualTo("12.5");
        assertThat(gizmo.getDisplayText(1)).isEqualTo("-2.250");
    }

    @Test
    void given_numericKeypadKeys_when_pressed_then_areTypedToo()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        // Numeric keypad events only have a key code
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NUM7));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NUMPERIOD));
        gizmo.processKeyPressedEvent(character(','));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NUM2));

        // Assert
        // The second point is ignored
        assertThat(gizmo.getEditText(0)).isEqualTo("7.2");
    }

    @Test
    void given_pointFirst_when_typed_then_startsWithZero()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        type(gizmo, ".5");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("0.5");
    }

    @Test
    void given_minusFirst_when_typed_then_startsANegativeNumber()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        type(gizmo, "-3.5");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("-3.5");
        assertThat(gizmo.getValuesWithEdits()[0]).isCloseTo(-3.5, offset(EPS));
    }

    @Test
    void given_minusKeyCodes_when_pressed_then_areConsumedAndStartNegativeNumbers()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        boolean isKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_MINUS));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_MINUS));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NUM4));

        // Assert
        // `-` is consumed even when nothing is being edited
        assertThat(isKeyConsumed).isTrue();
        assertThat(gizmo.getEditText(0)).isEqualTo("-4");
    }

    @Test
    void given_minusKey_when_pressedAgain_then_changesTheSign()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        type(gizmo, "-3");

        // Action
        type(gizmo, "-");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("3");

        // Action
        type(gizmo, "-");

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("-3");
    }

    @Test
    void given_minusAlone_when_committed_then_isIgnored()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        type(gizmo, "-");

        // Action
        double[] result = gizmo.getValuesWithEdits();

        // Assert
        assertThat(result[0]).isCloseTo(1.5, offset(EPS));
    }

    @Test
    void given_backspaceOverUneditedField_when_pressed_then_deletesLastCharacterShown()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_BACKSPACE));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_BACKSPACE));

        // Assert
        assertThat(gizmo.getEditText(0)).isEqualTo("1.5");
    }

    @Test
    void given_enterWithoutEdition_when_pressed_then_isNotConsumed()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        boolean isFirstKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_ENTER));
        boolean isSecondKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_ESC));
        type(gizmo, "1");
        boolean isThirdKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_ENTER));
        boolean isFourthKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_ESC));

        // Assert
        assertThat(isFirstKeyConsumed).isFalse();
        assertThat(isSecondKeyConsumed).isFalse();
        assertThat(isThirdKeyConsumed).isTrue();
        assertThat(isFourthKeyConsumed).isTrue();
    }

    @Test
    void given_editedFields_when_enterPressed_then_commitMergesOnlyValidEdits()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        type(gizmo, "-7.125");
        gizmo.selectNextField();
        gizmo.selectNextField();
        type(gizmo, "9");
        gizmo.selectPreviousField();
        for ( int i = 0; i < 6; i++ ) {
            gizmo.processKeyPressedEvent(key(KeyEvent.KEY_BACKSPACE));
        }

        // Action
        boolean used = gizmo.processKeyPressedEvent(key(KeyEvent.KEY_ENTER));
        double[] result = gizmo.getValuesWithEdits();

        // Assert
        // Y was emptied, so it keeps its value
        assertThat(used).isTrue();
        assertThat(gizmo.consumeCommit()).isTrue();
        assertThat(gizmo.consumeCommit()).isFalse();
        assertThat(result[0]).isCloseTo(-7.125, offset(EPS));
        assertThat(result[1]).isCloseTo(-2.25, offset(EPS));
        assertThat(result[2]).isCloseTo(9.0, offset(EPS));
    }

    @Test
    void given_editedFields_when_escapePressed_then_editionIsDiscarded()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        type(gizmo, "8");

        // Action
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_ESC));

        // Assert
        assertThat(gizmo.isEditing()).isFalse();
        assertThat(gizmo.getDisplayText(0)).isEqualTo("1.500");
    }

    @Test
    void given_keysWithControl_when_pressed_then_areNotConsumed()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();
        KeyEvent ctrlOne = character('1');

        ctrlOne.setModifierMask(KeyEvent.MASK_CTRL);

        // Action
        boolean isFirstKeyConsumed = gizmo.consumesKey(ctrlOne);
        boolean isSecondKeyConsumed = gizmo.consumesKey(character('x'));

        // Assert
        assertThat(isFirstKeyConsumed).isFalse();
        assertThat(isSecondKeyConsumed).isFalse();
    }

    @Test
    void given_veryLongText_when_typed_then_isLimited()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        // Action
        type(gizmo, "1234567890123456789");

        // Assert
        assertThat(gizmo.getEditText(0)).hasSize(12);
    }

    private static double step(InputGizmo gizmo, int keycode)
    {
        gizmo.processKeyPressedEvent(key(keycode));
        double result = gizmo.getValuesWithEdits()[gizmo.getSelectedField()];

        assertThat(gizmo.consumeCommit()).isTrue();
        gizmo.cancelEditing();
        return result;
    }

    @Test
    void given_steppingKeys_when_pressed_then_selectedValueChangesByTheirStep()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(3);

        // Action
        double keyRightStep = step(gizmo, KeyEvent.KEY_RIGHT);
        double keyLeftStep = step(gizmo, KeyEvent.KEY_LEFT);
        double keyUpStep = step(gizmo, KeyEvent.KEY_UP);
        double keyDownStep = step(gizmo, KeyEvent.KEY_DOWN);
        double keyPageupStep = step(gizmo, KeyEvent.KEY_PAGEUP);
        double keyPagedownStep = step(gizmo, KeyEvent.KEY_PAGEDOWN);

        // Assert
        assertThat(keyRightStep).isCloseTo(0.1, offset(EPS));
        assertThat(keyLeftStep).isCloseTo(-0.1, offset(EPS));
        assertThat(keyUpStep).isCloseTo(1.0, offset(EPS));
        assertThat(keyDownStep).isCloseTo(-1.0, offset(EPS));
        assertThat(keyPageupStep).isCloseTo(5.0, offset(EPS));
        assertThat(keyPagedownStep).isCloseTo(-5.0, offset(EPS));
    }

    @Test
    void given_steppingKey_when_pressedOverTypedNumber_then_stepsFromTheTypedNumber()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();

        type(gizmo, "10");

        // Action
        double result = step(gizmo, KeyEvent.KEY_PAGEDOWN);

        // Assert
        assertThat(result).isCloseTo(5.0, offset(EPS));
    }

    @Test
    void given_repeatedSmallSteps_when_pressed_then_doNotAccumulateNoise()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(1);

        // Action
        for ( int i = 0; i < 30; i++ ) {
            gizmo.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT));
            gizmo.setValue(0, gizmo.getValuesWithEdits()[0]);
            gizmo.consumeCommit();
            gizmo.cancelEditing();
        }

        // Assert
        assertThat(InputGizmo.format(gizmo.getValue(0))).isEqualTo("3.000");
        assertThat(gizmo.getValue(0)).isEqualTo(3.0);
    }

    @Test
    void given_steppingKeyWithControl_when_pressed_then_isNotConsumed()
    {
        // 1. Arrange
        InputGizmo gizmo = createGizmo();
        KeyEvent ctrlUp = key(KeyEvent.KEY_UP);

        ctrlUp.setModifierMask(KeyEvent.MASK_CTRL);

        // Action
        boolean isFirstKeyConsumed = gizmo.consumesKey(ctrlUp);
        boolean isSecondKeyConsumed = gizmo.consumesKey(key(KeyEvent.KEY_PAGEUP));

        // Assert
        assertThat(isFirstKeyConsumed).isFalse();
        assertThat(isSecondKeyConsumed).isTrue();
    }
}
