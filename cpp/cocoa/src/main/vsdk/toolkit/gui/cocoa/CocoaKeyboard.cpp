#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/cocoa/CocoaKeyboard.h"

// The ISO keyboards swap 10 and 50 in hardware: SDL keeps the ANSI meaning, as here
const int CocoaKeyboard::KEYS[KEY_CODES] = {
    KeyEvent::KEY_a, KeyEvent::KEY_s, KeyEvent::KEY_d, KeyEvent::KEY_f, KeyEvent::KEY_h, KeyEvent::KEY_g,
    KeyEvent::KEY_z, KeyEvent::KEY_x, KeyEvent::KEY_c, KeyEvent::KEY_v, KeyEvent::KEY_NONUSBACKSLASH, KeyEvent::KEY_b,
    KeyEvent::KEY_q, KeyEvent::KEY_w, KeyEvent::KEY_e, KeyEvent::KEY_r, KeyEvent::KEY_y, KeyEvent::KEY_t,
    KeyEvent::KEY_1, KeyEvent::KEY_2, KeyEvent::KEY_3, KeyEvent::KEY_4, KeyEvent::KEY_6, KeyEvent::KEY_5,
    KeyEvent::KEY_EQUALS, KeyEvent::KEY_9, KeyEvent::KEY_7, KeyEvent::KEY_MINUS, KeyEvent::KEY_8, KeyEvent::KEY_0,
    KeyEvent::KEY_RIGHTBRACKET, KeyEvent::KEY_o, KeyEvent::KEY_u, KeyEvent::KEY_LEFTBRACKET, KeyEvent::KEY_i,
    KeyEvent::KEY_p, KeyEvent::KEY_ENTER, KeyEvent::KEY_l, KeyEvent::KEY_j, KeyEvent::KEY_APOSTROPHE, KeyEvent::KEY_k,
    KeyEvent::KEY_SEMICOLON, KeyEvent::KEY_BACKSLASH, KeyEvent::KEY_COMMA, KeyEvent::KEY_SLASH, KeyEvent::KEY_n,
    KeyEvent::KEY_m, KeyEvent::KEY_PERIOD, KeyEvent::KEY_TAB, KeyEvent::KEY_SPACE, KeyEvent::KEY_GRAVE,
    KeyEvent::KEY_BACKSPACE, KeyEvent::KEY_NUMENTER, KeyEvent::KEY_ESC, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE,
    KeyEvent::KEY_LSHIFT, KeyEvent::KEY_CAPSLOCK, KeyEvent::KEY_LALT, KeyEvent::KEY_LCTRL, KeyEvent::KEY_RSHIFT,
    KeyEvent::KEY_RALT, KeyEvent::KEY_RCTRL, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE, KeyEvent::KEY_NUMPERIOD,
    KeyEvent::KEY_NONE, KeyEvent::KEY_NUMASTERISK, KeyEvent::KEY_NONE, KeyEvent::KEY_NUMPLUS, KeyEvent::KEY_NONE,
    KeyEvent::KEY_NUMLOCK, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE, KeyEvent::KEY_NUMSLASH,
    KeyEvent::KEY_NUMENTER, KeyEvent::KEY_NONE, KeyEvent::KEY_NUMMINUS, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE,
    KeyEvent::KEY_NUMEQUALS, KeyEvent::KEY_NUM0, KeyEvent::KEY_NUM1, KeyEvent::KEY_NUM2, KeyEvent::KEY_NUM3,
    KeyEvent::KEY_NUM4, KeyEvent::KEY_NUM5, KeyEvent::KEY_NUM6, KeyEvent::KEY_NUM7, KeyEvent::KEY_NONE,
    KeyEvent::KEY_NUM8, KeyEvent::KEY_NUM9, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE, KeyEvent::KEY_NONE,
    KeyEvent::KEY_F5, KeyEvent::KEY_F6, KeyEvent::KEY_F7, KeyEvent::KEY_F3, KeyEvent::KEY_F8, KeyEvent::KEY_F9,
    KeyEvent::KEY_NONE, KeyEvent::KEY_F11, KeyEvent::KEY_NONE, KeyEvent::KEY_PRINTSCREEN, KeyEvent::KEY_NONE,
    KeyEvent::KEY_SCROLLLOCK, KeyEvent::KEY_NONE, KeyEvent::KEY_F10, KeyEvent::KEY_NONE, KeyEvent::KEY_F12,
    KeyEvent::KEY_NONE, KeyEvent::KEY_PAUSE, KeyEvent::KEY_INSERT, KeyEvent::KEY_HOME, KeyEvent::KEY_PAGEUP,
    KeyEvent::KEY_DELETE, KeyEvent::KEY_F4, KeyEvent::KEY_END, KeyEvent::KEY_F2, KeyEvent::KEY_PAGEDOWN,
    KeyEvent::KEY_F1, KeyEvent::KEY_LEFT, KeyEvent::KEY_RIGHT, KeyEvent::KEY_DOWN, KeyEvent::KEY_UP,
    KeyEvent::KEY_NONE
};

int CocoaKeyboard::getKey(unsigned int keyCode)
{
    return keyCode < KEY_CODES ? KEYS[keyCode] : KeyEvent::KEY_NONE;
}
