import { PresentationElement } from "./PresentationElement.js";

/**
Key press or release, as delivered to the interaction techniques of vitral.

`unicodeId` is a Java `char`: it holds one UTF-16 code unit (a number, as
`String.charCodeAt` gives it), or `KEY_NONE` when the key produces no
character. `keycode` is one of the `KEY_*` constants and `modifierMask` a
combination of the `MASK_*` ones.
*/
export class KeyEvent extends PresentationElement {
    private keycode: number;
    private unicodeId: number;
    private modifierMask: number;

    public static readonly MASK_CTRL = 0x0001;
    public static readonly MASK_LCTRL = 0x0002;
    public static readonly MASK_RCTRL = 0x0004;
    public static readonly MASK_ALT = 0x0008;
    public static readonly MASK_LALT = 0x0010;
    public static readonly MASK_RALT = 0x0020;
    public static readonly MASK_ALTGR = 0x0040;
    public static readonly MASK_SHIFT = 0x0080;
    public static readonly MASK_LSHIFT = 0x0100;
    public static readonly MASK_RSHIFT = 0x0200;
    public static readonly MASK_WINKEY = 0x0400;
    public static readonly KEY_NONE = 0x0000;
    public static readonly KEY_A = 0x0001;
    public static readonly KEY_B = 0x0002;
    public static readonly KEY_C = 0x0003;
    public static readonly KEY_D = 0x0004;
    public static readonly KEY_E = 0x0005;
    public static readonly KEY_F = 0x0006;
    public static readonly KEY_G = 0x0007;
    public static readonly KEY_H = 0x0008;
    public static readonly KEY_I = 0x0009;
    public static readonly KEY_J = 0x000a;
    public static readonly KEY_K = 0x000b;
    public static readonly KEY_L = 0x000c;
    public static readonly KEY_M = 0x000d;
    public static readonly KEY_N = 0x000e;
    public static readonly KEY_O = 0x000f;
    public static readonly KEY_P = 0x0010;
    public static readonly KEY_Q = 0x0011;
    public static readonly KEY_R = 0x0012;
    public static readonly KEY_S = 0x0013;
    public static readonly KEY_T = 0x0014;
    public static readonly KEY_U = 0x0015;
    public static readonly KEY_V = 0x0016;
    public static readonly KEY_W = 0x0017;
    public static readonly KEY_X = 0x0018;
    public static readonly KEY_Y = 0x0019;
    public static readonly KEY_Z = 0x001a;
    public static readonly KEY_a = 0x001b;
    public static readonly KEY_b = 0x001c;
    public static readonly KEY_c = 0x001d;
    public static readonly KEY_d = 0x001e;
    public static readonly KEY_e = 0x001f;
    public static readonly KEY_f = 0x0020;
    public static readonly KEY_g = 0x0021;
    public static readonly KEY_h = 0x0022;
    public static readonly KEY_i = 0x0023;
    public static readonly KEY_j = 0x0024;
    public static readonly KEY_k = 0x0025;
    public static readonly KEY_l = 0x0026;
    public static readonly KEY_m = 0x0027;
    public static readonly KEY_n = 0x0028;
    public static readonly KEY_o = 0x0029;
    public static readonly KEY_p = 0x002a;
    public static readonly KEY_q = 0x002b;
    public static readonly KEY_r = 0x002c;
    public static readonly KEY_s = 0x002d;
    public static readonly KEY_t = 0x002e;
    public static readonly KEY_u = 0x002f;
    public static readonly KEY_v = 0x0030;
    public static readonly KEY_w = 0x0031;
    public static readonly KEY_x = 0x0032;
    public static readonly KEY_y = 0x0033;
    public static readonly KEY_z = 0x0034;
    public static readonly KEY_0 = 0x0035;
    public static readonly KEY_1 = 0x0036;
    public static readonly KEY_2 = 0x0037;
    public static readonly KEY_3 = 0x0038;
    public static readonly KEY_4 = 0x0039;
    public static readonly KEY_5 = 0x003a;
    public static readonly KEY_6 = 0x003b;
    public static readonly KEY_7 = 0x003c;
    public static readonly KEY_8 = 0x003d;
    public static readonly KEY_9 = 0x003e;
    public static readonly KEY_NUM0 = 0x003f;
    public static readonly KEY_NUM1 = 0x0040;
    public static readonly KEY_NUM2 = 0x0041;
    public static readonly KEY_NUM3 = 0x0042;
    public static readonly KEY_NUM4 = 0x0043;
    public static readonly KEY_NUM5 = 0x0044;
    public static readonly KEY_NUM6 = 0x0045;
    public static readonly KEY_NUM7 = 0x0046;
    public static readonly KEY_NUM8 = 0x0047;
    public static readonly KEY_NUM9 = 0x0048;
    public static readonly KEY_F1 = 0x0049;
    public static readonly KEY_F2 = 0x004a;
    public static readonly KEY_F3 = 0x004b;
    public static readonly KEY_F4 = 0x004c;
    public static readonly KEY_F5 = 0x004d;
    public static readonly KEY_F6 = 0x004e;
    public static readonly KEY_F7 = 0x004f;
    public static readonly KEY_F8 = 0x0050;
    public static readonly KEY_F9 = 0x0051;
    public static readonly KEY_F10 = 0x0052;
    public static readonly KEY_F11 = 0x0053;
    public static readonly KEY_F12 = 0x0054;
    public static readonly KEY_ESC = 0x0055;
    public static readonly KEY_PRINTSCREEN = 0x0056;
    public static readonly KEY_BACKSPACE = 0x0057;
    public static readonly KEY_INSERT = 0x0058;
    public static readonly KEY_DELETE = 0x0059;
    public static readonly KEY_PAGEUP = 0x005a;
    public static readonly KEY_PAGEDOWN = 0x005b;
    public static readonly KEY_HOME = 0x005c;
    public static readonly KEY_END = 0x005d;
    public static readonly KEY_SPACE = 0x005e;
    public static readonly KEY_LSHIFT = 0x005f;
    public static readonly KEY_RSHIFT = 0x0060;
    public static readonly KEY_LALT = 0x0061;
    public static readonly KEY_RALT = 0x0062;
    public static readonly KEY_ALTGR = 0x0063;
    public static readonly KEY_LCTRL = 0x0064;
    public static readonly KEY_RCTRL = 0x0065;
    public static readonly KEY_UP = 0x0066;
    public static readonly KEY_DOWN = 0x0067;
    public static readonly KEY_LEFT = 0x0068;
    public static readonly KEY_RIGHT = 0x0069;
    public static readonly KEY_NUMSLASH = 0x006a;
    public static readonly KEY_NUMASTERISK = 0x006b;
    public static readonly KEY_NUMMINUS = 0x006c;
    public static readonly KEY_NUMPLUS = 0x006d;
    public static readonly KEY_NUMLOCK = 0x006e;
    public static readonly KEY_NUMENTER = 0x006f;
    public static readonly KEY_ENTER = 0x0070;
    public static readonly KEY_CAPSLOCK = 0x0071;
    public static readonly KEY_TAB = 0x0072;
    public static readonly KEY_COMMA = 0x0073;
    public static readonly KEY_PERIOD = 0x0074;
    public static readonly KEY_NUMPERIOD = 0x0075;
    public static readonly KEY_EQUALS = 0x0076;
    public static readonly KEY_MINUS = 0x0077;
    public static readonly KEY_SEMICOLON = 0x0078;
    public static readonly KEY_APOSTROPHE = 0x0079;
    public static readonly KEY_GRAVE = 0x007a;
    public static readonly KEY_LEFTBRACKET = 0x007b;
    public static readonly KEY_RIGHTBRACKET = 0x007c;
    public static readonly KEY_BACKSLASH = 0x007d;
    public static readonly KEY_NONUSBACKSLASH = 0x007e;
    public static readonly KEY_SLASH = 0x007f;
    public static readonly KEY_NUMEQUALS = 0x0080;
    public static readonly KEY_PAUSE = 0x0081;
    public static readonly KEY_SCROLLLOCK = 0x0082;

    public constructor() {
        super();
        this.keycode = KeyEvent.KEY_NONE;
        this.unicodeId = KeyEvent.KEY_NONE;
        this.modifierMask = 0;
    }

    /**
    @param character a string whose first UTF-16 code unit is wanted
    @return the code unit, as Java's `char` literal of the same character
    */
    public static charCode(character: string): number {
        return character.charCodeAt(0);
    }

    /**
     * @return the name of the constant of the key code, or "KEY_NONE" for a
     * code without a key
     */
    public static getKeyName(key: number): string {
        if (!Number.isInteger(key)) {
            return "KEY_NONE";
        }
        return KEY_NAMES[key] ?? "KEY_NONE";
    }

    /**
     * The character that a key writes on a US keyboard without modifiers (the
     * capital letter for the codes of the capital letters), for the events whose
     * code tells the position of the key and not the character of its layout.
     * @return the code of the character, or KEY_NONE for a key that writes none and for the keys
     * of the numeric pad, which depend on the state of Num Lock
     */
    public static getKeyCharacter(key: number): number {
        if (key >= KeyEvent.KEY_A && key <= KeyEvent.KEY_Z) {
            return 65 + (key - KeyEvent.KEY_A);
        }
        if (key >= KeyEvent.KEY_a && key <= KeyEvent.KEY_z) {
            return 97 + (key - KeyEvent.KEY_a);
        }
        if (key >= KeyEvent.KEY_0 && key <= KeyEvent.KEY_9) {
            return 48 + (key - KeyEvent.KEY_0);
        }
        switch (key) {
            case KeyEvent.KEY_SPACE:
                return 0x20; // space
            case KeyEvent.KEY_COMMA:
                return 0x2c; // ,
            case KeyEvent.KEY_PERIOD:
                return 0x2e; // .
            case KeyEvent.KEY_EQUALS:
                return 0x3d; // =
            case KeyEvent.KEY_MINUS:
                return 0x2d; // -
            case KeyEvent.KEY_SEMICOLON:
                return 0x3b; // ;
            case KeyEvent.KEY_APOSTROPHE:
                return 0x27; // '
            case KeyEvent.KEY_GRAVE:
                return 0x60; // `
            case KeyEvent.KEY_LEFTBRACKET:
                return 0x5b; // [
            case KeyEvent.KEY_RIGHTBRACKET:
                return 0x5d; // ]
            case KeyEvent.KEY_BACKSLASH:
                return 0x5c; // \
            case KeyEvent.KEY_NONUSBACKSLASH:
                return 0x5c; // \
            case KeyEvent.KEY_SLASH:
                return 0x2f; // /
            default:
                return KeyEvent.KEY_NONE;
        }
    }

    public getKeycode(): number {
        return this.keycode;
    }

    public setKeycode(value: number): void {
        this.keycode = value;
    }

    public getUnicodeId(): number {
        return this.unicodeId;
    }

    public setUnicodeId(value: number): void {
        this.unicodeId = value;
    }

    public getModifierMask(): number {
        return this.modifierMask;
    }

    public setModifierMask(value: number): void {
        this.modifierMask = value;
    }
}

/**
 * The names of the keys, indexed by their codes (from KEY_NONE, 0, to
 * KEY_SCROLLLOCK, without gaps).
 */
const KEY_NAMES: readonly string[] = [
    "KEY_NONE",
    "KEY_A",
    "KEY_B",
    "KEY_C",
    "KEY_D",
    "KEY_E",
    "KEY_F",
    "KEY_G",
    "KEY_H",
    "KEY_I",
    "KEY_J",
    "KEY_K",
    "KEY_L",
    "KEY_M",
    "KEY_N",
    "KEY_O",
    "KEY_P",
    "KEY_Q",
    "KEY_R",
    "KEY_S",
    "KEY_T",
    "KEY_U",
    "KEY_V",
    "KEY_W",
    "KEY_X",
    "KEY_Y",
    "KEY_Z",
    "KEY_a",
    "KEY_b",
    "KEY_c",
    "KEY_d",
    "KEY_e",
    "KEY_f",
    "KEY_g",
    "KEY_h",
    "KEY_i",
    "KEY_j",
    "KEY_k",
    "KEY_l",
    "KEY_m",
    "KEY_n",
    "KEY_o",
    "KEY_p",
    "KEY_q",
    "KEY_r",
    "KEY_s",
    "KEY_t",
    "KEY_u",
    "KEY_v",
    "KEY_w",
    "KEY_x",
    "KEY_y",
    "KEY_z",
    "KEY_0",
    "KEY_1",
    "KEY_2",
    "KEY_3",
    "KEY_4",
    "KEY_5",
    "KEY_6",
    "KEY_7",
    "KEY_8",
    "KEY_9",
    "KEY_NUM0",
    "KEY_NUM1",
    "KEY_NUM2",
    "KEY_NUM3",
    "KEY_NUM4",
    "KEY_NUM5",
    "KEY_NUM6",
    "KEY_NUM7",
    "KEY_NUM8",
    "KEY_NUM9",
    "KEY_F1",
    "KEY_F2",
    "KEY_F3",
    "KEY_F4",
    "KEY_F5",
    "KEY_F6",
    "KEY_F7",
    "KEY_F8",
    "KEY_F9",
    "KEY_F10",
    "KEY_F11",
    "KEY_F12",
    "KEY_ESC",
    "KEY_PRINTSCREEN",
    "KEY_BACKSPACE",
    "KEY_INSERT",
    "KEY_DELETE",
    "KEY_PAGEUP",
    "KEY_PAGEDOWN",
    "KEY_HOME",
    "KEY_END",
    "KEY_SPACE",
    "KEY_LSHIFT",
    "KEY_RSHIFT",
    "KEY_LALT",
    "KEY_RALT",
    "KEY_ALTGR",
    "KEY_LCTRL",
    "KEY_RCTRL",
    "KEY_UP",
    "KEY_DOWN",
    "KEY_LEFT",
    "KEY_RIGHT",
    "KEY_NUMSLASH",
    "KEY_NUMASTERISK",
    "KEY_NUMMINUS",
    "KEY_NUMPLUS",
    "KEY_NUMLOCK",
    "KEY_NUMENTER",
    "KEY_ENTER",
    "KEY_CAPSLOCK",
    "KEY_TAB",
    "KEY_COMMA",
    "KEY_PERIOD",
    "KEY_NUMPERIOD",
    "KEY_EQUALS",
    "KEY_MINUS",
    "KEY_SEMICOLON",
    "KEY_APOSTROPHE",
    "KEY_GRAVE",
    "KEY_LEFTBRACKET",
    "KEY_RIGHTBRACKET",
    "KEY_BACKSLASH",
    "KEY_NONUSBACKSLASH",
    "KEY_SLASH",
    "KEY_NUMEQUALS",
    "KEY_PAUSE",
    "KEY_SCROLLLOCK",
];
