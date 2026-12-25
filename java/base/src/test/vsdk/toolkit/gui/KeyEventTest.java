package vsdk.toolkit.gui;

import java.util.HashSet;
import java.util.Set;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The keys of the toolkit, their names and the modifier masks.
*/
class KeyEventTest
{
    @Test
    void given_newEvent_when_created_then_hasNoKeyNoCharacterAndNoModifiers()
    {
        // Action
        KeyEvent event = new KeyEvent();

        // Assert
        assertThat(event.getKeycode()).isEqualTo(KeyEvent.KEY_NONE);
        assertThat((int)event.getUnicodeId()).isEqualTo(KeyEvent.KEY_NONE);
        assertThat(event.getModifierMask()).isZero();
    }

    @Test
    void given_keyCodes_when_namingThem_then_giveTheNamesOfTheirConstants()
    {
        // 1. Arrange
        int[] keys = {KeyEvent.KEY_NONE, KeyEvent.KEY_A, KeyEvent.KEY_z,
            KeyEvent.KEY_0, KeyEvent.KEY_NUM9, KeyEvent.KEY_F12,
            KeyEvent.KEY_ESC, KeyEvent.KEY_SPACE, KeyEvent.KEY_ALTGR,
            KeyEvent.KEY_RIGHT, KeyEvent.KEY_NUMENTER, KeyEvent.KEY_MINUS};
        String[] names = {"KEY_NONE", "KEY_A", "KEY_z", "KEY_0", "KEY_NUM9",
            "KEY_F12", "KEY_ESC", "KEY_SPACE", "KEY_ALTGR", "KEY_RIGHT",
            "KEY_NUMENTER", "KEY_MINUS"};

        for ( int i = 0; i < keys.length; i++ ) {
            // Action / Assert
            assertThat(KeyEvent.getKeyName(keys[i])).isEqualTo(names[i]);
        }
    }

    @Test
    void given_everyKeyCodeAndCodesWithoutKey_when_namingThem_then_namesAreDistinctOrNone()
    {
        // 1. Arrange
        Set<String> names = new HashSet<String>();

        // Action
        for ( int key = KeyEvent.KEY_NONE; key <= KeyEvent.KEY_SCROLLLOCK; key++ ) {
            names.add(KeyEvent.getKeyName(key));
        }

        // Assert
        assertThat(names).hasSize(KeyEvent.KEY_SCROLLLOCK + 1);
        assertThat(KeyEvent.getKeyName(KeyEvent.KEY_SCROLLLOCK + 1)).isEqualTo("KEY_NONE");
        assertThat(KeyEvent.getKeyName(-1)).isEqualTo("KEY_NONE");
    }

    @Test
    void given_keyCodes_when_askingTheirCharacters_then_areTheOnesOfAUsKeyboard()
    {
        // 1. Arrange
        int[] keys = {KeyEvent.KEY_A, KeyEvent.KEY_z, KeyEvent.KEY_7,
            KeyEvent.KEY_SPACE, KeyEvent.KEY_SEMICOLON, KeyEvent.KEY_APOSTROPHE,
            KeyEvent.KEY_GRAVE, KeyEvent.KEY_LEFTBRACKET, KeyEvent.KEY_RIGHTBRACKET,
            KeyEvent.KEY_BACKSLASH, KeyEvent.KEY_NONUSBACKSLASH, KeyEvent.KEY_SLASH,
            KeyEvent.KEY_MINUS};
        char[] characters = {'A', 'z', '7', ' ', ';', '\'', '`',
            '[', ']', '\\', '\\', '/', '-'};
        int[] keysWithout = {KeyEvent.KEY_NONE, KeyEvent.KEY_NUM7, KeyEvent.KEY_NUMEQUALS,
            KeyEvent.KEY_NUMSLASH, KeyEvent.KEY_ENTER, KeyEvent.KEY_PAUSE,
            KeyEvent.KEY_SCROLLLOCK, KeyEvent.KEY_F1};

        for ( int i = 0; i < keys.length; i++ ) {
            // Action / Assert
            assertThat(KeyEvent.getKeyCharacter(keys[i])).isEqualTo(characters[i]);
        }
        for ( int i = 0; i < keysWithout.length; i++ ) {
            // Action / Assert
            assertThat((int)KeyEvent.getKeyCharacter(keysWithout[i])).isEqualTo(KeyEvent.KEY_NONE);
        }
    }

    @Test
    void given_modifierMasks_when_combined_then_eachOneIsItsOwnBit()
    {
        // 1. Arrange
        int[] masks = {KeyEvent.MASK_CTRL, KeyEvent.MASK_LCTRL,
            KeyEvent.MASK_RCTRL, KeyEvent.MASK_ALT, KeyEvent.MASK_LALT,
            KeyEvent.MASK_RALT, KeyEvent.MASK_ALTGR, KeyEvent.MASK_SHIFT,
            KeyEvent.MASK_LSHIFT, KeyEvent.MASK_RSHIFT, KeyEvent.MASK_WINKEY};
        int all = 0;

        for ( int i = 0; i < masks.length; i++ ) {
            // Action / Assert
            assertThat(Integer.bitCount(masks[i])).isEqualTo(1);
            assertThat(all & masks[i]).isZero();
            all |= masks[i];
        }
        assertThat(all).isEqualTo(0x07FF);
    }
}
