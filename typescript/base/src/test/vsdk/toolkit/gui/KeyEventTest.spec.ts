import { describe, expect, it } from "vitest";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/KeyEventTest.java`.
The keys of the toolkit, their names and the modifier masks.
*/
describe("KeyEventTest", () => {
    it("given_newEvent_when_created_then_hasNoKeyNoCharacterAndNoModifiers", () => {
        // Action
        const event = new KeyEvent();

        // Assert
        expect(event.getKeycode()).toBe(KeyEvent.KEY_NONE);
        expect(event.getUnicodeId()).toBe(KeyEvent.KEY_NONE);
        expect(event.getModifierMask()).toBe(0);
    });

    it("given_keyCodes_when_namingThem_then_giveTheNamesOfTheirConstants", () => {
        // 1. Arrange
        const keys = [
            KeyEvent.KEY_NONE,
            KeyEvent.KEY_A,
            KeyEvent.KEY_z,
            KeyEvent.KEY_0,
            KeyEvent.KEY_NUM9,
            KeyEvent.KEY_F12,
            KeyEvent.KEY_ESC,
            KeyEvent.KEY_SPACE,
            KeyEvent.KEY_ALTGR,
            KeyEvent.KEY_RIGHT,
            KeyEvent.KEY_NUMENTER,
            KeyEvent.KEY_MINUS,
        ];
        const names = [
            "KEY_NONE",
            "KEY_A",
            "KEY_z",
            "KEY_0",
            "KEY_NUM9",
            "KEY_F12",
            "KEY_ESC",
            "KEY_SPACE",
            "KEY_ALTGR",
            "KEY_RIGHT",
            "KEY_NUMENTER",
            "KEY_MINUS",
        ];

        for (let i = 0; i < keys.length; i++) {
            // Action / Assert
            expect(KeyEvent.getKeyName(keys[i])).toBe(names[i]);
        }
    });

    it("given_everyKeyCodeAndCodesWithoutKey_when_namingThem_then_namesAreDistinctOrNone", () => {
        // 1. Arrange
        const names = new Set<string>();

        // Action
        for (let key = KeyEvent.KEY_NONE; key <= KeyEvent.KEY_SCROLLLOCK; key++) {
            names.add(KeyEvent.getKeyName(key));
        }

        // Assert
        expect(names.size).toBe(KeyEvent.KEY_SCROLLLOCK + 1);
        expect(KeyEvent.getKeyName(KeyEvent.KEY_SCROLLLOCK + 1)).toBe("KEY_NONE");
        expect(KeyEvent.getKeyName(-1)).toBe("KEY_NONE");
    });

    it("given_keyCodes_when_askingTheirCharacters_then_areTheOnesOfAUsKeyboard", () => {
        // 1. Arrange
        const keys: [number, string][] = [
            [KeyEvent.KEY_A, "A"],
            [KeyEvent.KEY_z, "z"],
            [KeyEvent.KEY_7, "7"],
            [KeyEvent.KEY_SPACE, " "],
            [KeyEvent.KEY_SEMICOLON, ";"],
            [KeyEvent.KEY_APOSTROPHE, "'"],
            [KeyEvent.KEY_GRAVE, "`"],
            [KeyEvent.KEY_LEFTBRACKET, "["],
            [KeyEvent.KEY_RIGHTBRACKET, "]"],
            [KeyEvent.KEY_BACKSLASH, "\\"],
            [KeyEvent.KEY_NONUSBACKSLASH, "\\"],
            [KeyEvent.KEY_SLASH, "/"],
            [KeyEvent.KEY_MINUS, "-"],
        ];
        const keysWithout = [
            KeyEvent.KEY_NONE,
            KeyEvent.KEY_NUM7,
            KeyEvent.KEY_NUMEQUALS,
            KeyEvent.KEY_NUMSLASH,
            KeyEvent.KEY_ENTER,
            KeyEvent.KEY_PAUSE,
            KeyEvent.KEY_SCROLLLOCK,
            KeyEvent.KEY_F1,
        ];

        for (const [key, character] of keys) {
            // Action / Assert
            expect(KeyEvent.getKeyCharacter(key)).toBe(character.charCodeAt(0));
        }
        for (const key of keysWithout) {
            // Action / Assert
            expect(KeyEvent.getKeyCharacter(key)).toBe(KeyEvent.KEY_NONE);
        }
    });

    it("given_modifierMasks_when_combined_then_eachOneIsItsOwnBit", () => {
        // 1. Arrange
        const masks = [
            KeyEvent.MASK_CTRL,
            KeyEvent.MASK_LCTRL,
            KeyEvent.MASK_RCTRL,
            KeyEvent.MASK_ALT,
            KeyEvent.MASK_LALT,
            KeyEvent.MASK_RALT,
            KeyEvent.MASK_ALTGR,
            KeyEvent.MASK_SHIFT,
            KeyEvent.MASK_LSHIFT,
            KeyEvent.MASK_RSHIFT,
            KeyEvent.MASK_WINKEY,
        ];
        let all = 0;

        for (const mask of masks) {
            // Action / Assert
            expect(mask.toString(2).replace(/0/g, "").length).toBe(1);
            expect(all & mask).toBe(0);
            all |= mask;
        }
        expect(all).toBe(0x07ff);
    });
});
