#ifndef __KEY_EVENT__
#define __KEY_EVENT__

#include "vsdk/toolkit/gui/PresentationElement.h"
class KeyEvent : public PresentationElement {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    enum {
        MASK_CTRL = 0x0001,
        MASK_LCTRL = 0x0002,
        MASK_RCTRL = 0x0004,
        MASK_ALT = 0x0008,
        MASK_LALT = 0x0010,
        MASK_RALT = 0x0020,
        MASK_ALTGR = 0x0040,
        MASK_SHIFT = 0x0080,
        MASK_LSHIFT = 0x0100,
        MASK_RSHIFT = 0x0200,
        MASK_WINKEY = 0x0400
    };

    enum {
        KEY_NONE = 0x0000,
        KEY_A = 0x0001,
        KEY_B = 0x0002,
        KEY_C = 0x0003,
        KEY_D = 0x0004,
        KEY_E = 0x0005,
        KEY_F = 0x0006,
        KEY_G = 0x0007,
        KEY_H = 0x0008,
        KEY_I = 0x0009,
        KEY_J = 0x000A,
        KEY_K = 0x000B,
        KEY_L = 0x000C,
        KEY_M = 0x000D,
        KEY_N = 0x000E,
        KEY_O = 0x000F,
        KEY_P = 0x0010,
        KEY_Q = 0x0011,
        KEY_R = 0x0012,
        KEY_S = 0x0013,
        KEY_T = 0x0014,
        KEY_U = 0x0015,
        KEY_V = 0x0016,
        KEY_W = 0x0017,
        KEY_X = 0x0018,
        KEY_Y = 0x0019,
        KEY_Z = 0x001A,
        KEY_a = 0x001B,
        KEY_b = 0x001C,
        KEY_c = 0x001D,
        KEY_d = 0x001E,
        KEY_e = 0x001F,
        KEY_f = 0x0020,
        KEY_g = 0x0021,
        KEY_h = 0x0022,
        KEY_i = 0x0023,
        KEY_j = 0x0024,
        KEY_k = 0x0025,
        KEY_l = 0x0026,
        KEY_m = 0x0027,
        KEY_n = 0x0028,
        KEY_o = 0x0029,
        KEY_p = 0x002A,
        KEY_q = 0x002B,
        KEY_r = 0x002C,
        KEY_s = 0x002D,
        KEY_t = 0x002E,
        KEY_u = 0x002F,
        KEY_v = 0x0030,
        KEY_w = 0x0031,
        KEY_x = 0x0032,
        KEY_y = 0x0033,
        KEY_z = 0x0034,
        KEY_0 = 0x0035,
        KEY_1 = 0x0036,
        KEY_2 = 0x0037,
        KEY_3 = 0x0038,
        KEY_4 = 0x0039,
        KEY_5 = 0x003A,
        KEY_6 = 0x003B,
        KEY_7 = 0x003C,
        KEY_8 = 0x003D,
        KEY_9 = 0x003E,
        KEY_NUM0 = 0x003F,
        KEY_NUM1 = 0x0040,
        KEY_NUM2 = 0x0041,
        KEY_NUM3 = 0x0042,
        KEY_NUM4 = 0x0043,
        KEY_NUM5 = 0x0044,
        KEY_NUM6 = 0x0045,
        KEY_NUM7 = 0x0046,
        KEY_NUM8 = 0x0047,
        KEY_NUM9 = 0x0048,
        KEY_F1 = 0x0049,
        KEY_F2 = 0x004A,
        KEY_F3 = 0x004B,
        KEY_F4 = 0x004C,
        KEY_F5 = 0x004D,
        KEY_F6 = 0x004E,
        KEY_F7 = 0x004F,
        KEY_F8 = 0x0050,
        KEY_F9 = 0x0051,
        KEY_F10 = 0x0052,
        KEY_F11 = 0x0053,
        KEY_F12 = 0x0054,
        KEY_ESC = 0x0055,
        KEY_PRINTSCREEN = 0x0056,
        KEY_BACKSPACE = 0x0057,
        KEY_INSERT = 0x0058,
        KEY_DELETE = 0x0059,
        KEY_PAGEUP = 0x005A,
        KEY_PAGEDOWN = 0x005B,
        KEY_HOME = 0x005C,
        KEY_END = 0x005D,
        KEY_SPACE = 0x005E,
        KEY_LSHIFT = 0x005F,
        KEY_RSHIFT = 0x0060,
        KEY_LALT = 0x0061,
        KEY_RALT = 0x0062,
        KEY_ALTGR = 0x0063,
        KEY_LCTRL = 0x0064,
        KEY_RCTRL = 0x0065,
        KEY_UP = 0x0066,
        KEY_DOWN = 0x0067,
        KEY_LEFT = 0x0068,
        KEY_RIGHT = 0x0069,
        KEY_NUMSLASH = 0x006A,
        KEY_NUMASTERISK = 0x006B,
        KEY_NUMMINUS = 0x006C,
        KEY_NUMPLUS = 0x006D,
        KEY_NUMLOCK = 0x006E,
        KEY_NUMENTER = 0x006F,
        KEY_ENTER = 0x0070,
        KEY_CAPSLOCK = 0x0071,
        KEY_TAB = 0x0072,
        KEY_COMMA = 0x0073,
        KEY_PERIOD = 0x0074,
        KEY_NUMPERIOD = 0x0075,
        KEY_EQUALS = 0x0076,
        KEY_MINUS = 0x0077,
        KEY_SEMICOLON = 0x0078,
        KEY_APOSTROPHE = 0x0079,
        KEY_GRAVE = 0x007A,
        KEY_LEFTBRACKET = 0x007B,
        KEY_RIGHTBRACKET = 0x007C,
        KEY_BACKSLASH = 0x007D,
        KEY_NONUSBACKSLASH = 0x007E,
        KEY_SLASH = 0x007F,
        KEY_NUMEQUALS = 0x0080,
        KEY_PAUSE = 0x0081,
        KEY_SCROLLLOCK = 0x0082
    };

    KeyEvent()
        : keycode(KEY_NONE), unicodeId(KEY_NONE), modifierMask(0)
    {
    }

private:
    int keycode;
    char unicodeId;
    int modifierMask;

public:
    /// BORROW (return): element of `KEY_NAMES`, string constant; never deleted by the caller.
    static const char* getKeyName(int key);
    static char getKeyCharacter(int key);

    int getKeycode() const { return keycode; }
    void setKeycode(int value) { keycode = value; }
    char getUnicodeId() const { return unicodeId; }
    void setUnicodeId(char value) { unicodeId = value; }
    int getModifierMask() const { return modifierMask; }
    void setModifierMask(int value) { modifierMask = value; }
};


#endif
