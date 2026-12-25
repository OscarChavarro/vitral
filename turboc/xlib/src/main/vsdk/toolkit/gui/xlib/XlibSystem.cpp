// First: the X11R6 headers (i.e. Debian 1.1) do not include it themselves
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "vsdk/toolkit/gui/xlib/XlibSystem.h"

struct XlibSymbolKey {
    KeySym keysym;
    int key;
    char character;
};

// The keys that are the same whatever they write.
BOOLEAN
XlibSystem::identifyBySymbol(KeySym keysym, KeyEvent &event) {
    static const XlibSymbolKey KEYS[] = {
        {XK_Escape, KeyEvent::KEY_ESC, 27},
        {XK_Return, KeyEvent::KEY_ENTER, '\n'},
        {XK_KP_Enter, KeyEvent::KEY_NUMENTER, '\n'},
        {XK_BackSpace, KeyEvent::KEY_BACKSPACE, '\b'},
        {XK_Tab, KeyEvent::KEY_TAB, '\t'},
        {XK_ISO_Left_Tab, KeyEvent::KEY_TAB, '\t'},
        {XK_Delete, KeyEvent::KEY_DELETE, 127},
        {XK_KP_Delete, KeyEvent::KEY_DELETE, 127},
        {XK_Insert, KeyEvent::KEY_INSERT, 0},
        {XK_Up, KeyEvent::KEY_UP, 0},
        {XK_KP_Up, KeyEvent::KEY_UP, 0},
        {XK_Down, KeyEvent::KEY_DOWN, 0},
        {XK_KP_Down, KeyEvent::KEY_DOWN, 0},
        {XK_Left, KeyEvent::KEY_LEFT, 0},
        {XK_KP_Left, KeyEvent::KEY_LEFT, 0},
        {XK_Right, KeyEvent::KEY_RIGHT, 0},
        {XK_KP_Right, KeyEvent::KEY_RIGHT, 0},
        {XK_Page_Up, KeyEvent::KEY_PAGEUP, 0},
        {XK_KP_Page_Up, KeyEvent::KEY_PAGEUP, 0},
        {XK_Page_Down, KeyEvent::KEY_PAGEDOWN, 0},
        {XK_KP_Page_Down, KeyEvent::KEY_PAGEDOWN, 0},
        {XK_Home, KeyEvent::KEY_HOME, 0},
        {XK_KP_Home, KeyEvent::KEY_HOME, 0},
        {XK_End, KeyEvent::KEY_END, 0},
        {XK_KP_End, KeyEvent::KEY_END, 0},
        {XK_Shift_L, KeyEvent::KEY_LSHIFT, 0},
        {XK_Shift_R, KeyEvent::KEY_RSHIFT, 0},
        {XK_Control_L, KeyEvent::KEY_LCTRL, 0},
        {XK_Control_R, KeyEvent::KEY_RCTRL, 0},
        {XK_Alt_L, KeyEvent::KEY_LALT, 0},
        {XK_Alt_R, KeyEvent::KEY_RALT, 0},
        {XK_ISO_Level3_Shift, KeyEvent::KEY_ALTGR, 0},
        {XK_Caps_Lock, KeyEvent::KEY_CAPSLOCK, 0},
        {XK_Num_Lock, KeyEvent::KEY_NUMLOCK, 0},
        {XK_Print, KeyEvent::KEY_PRINTSCREEN, 0},
        {XK_Pause, KeyEvent::KEY_PAUSE, 0},
        {XK_Scroll_Lock, KeyEvent::KEY_SCROLLLOCK, 0},
    };
    if (keysym >= XK_F1 && keysym <= XK_F12) {
        event.setKeycode(KeyEvent::KEY_F1 + (int)(keysym - XK_F1));
        return TRUE;
    }
    unsigned int i;
    for (i = 0; i < sizeof(KEYS) / sizeof(KEYS[0]); i++) {
        if (KEYS[i].keysym == keysym) {
            event.setKeycode(KEYS[i].key);
            event.setUnicodeId(KEYS[i].character);
            return TRUE;
        }
    }
    return FALSE;
}

// The keys of the numeric pad have their own codes, and the others the one of their character on a US keyboard.
int
XlibSystem::keyOfCharacter(KeySym keysym, char character) {
    static const XlibSymbolKey KEYPAD[] = {
        {XK_KP_Decimal, KeyEvent::KEY_NUMPERIOD, '.'},
        {XK_KP_Equal, KeyEvent::KEY_NUMEQUALS, '='},
        {XK_KP_Subtract, KeyEvent::KEY_NUMMINUS, '-'},
        {XK_KP_Add, KeyEvent::KEY_NUMPLUS, '+'},
        {XK_KP_Multiply, KeyEvent::KEY_NUMASTERISK, '*'},
        {XK_KP_Divide, KeyEvent::KEY_NUMSLASH, '/'},
    };
    if (keysym >= XK_KP_0 && keysym <= XK_KP_9 && character >= '0' && character <= '9') {
        return KeyEvent::KEY_NUM0 + (character - '0');
    }
    unsigned int i;
    for (i = 0; i < sizeof(KEYPAD) / sizeof(KEYPAD[0]); i++) {
        if (KEYPAD[i].keysym == keysym && KEYPAD[i].character == character) {
            return KEYPAD[i].key;
        }
    }
    int key;
    for (key = KeyEvent::KEY_A; key <= KeyEvent::KEY_SCROLLLOCK; key++) {
        if (character != 0 && KeyEvent::getKeyCharacter(key) == character) {
            return key;
        }
    }
    return KeyEvent::KEY_NONE;
}

KeyEvent
XlibSystem::xlib2vsdkKeyEvent(XKeyEvent &event) {
    char text[8] = {0};
    KeySym keysym = NoSymbol;
    const int count = XLookupString(&event, text, sizeof(text) - 1, &keysym, NULL);
    return xlib2vsdkKeyEvent(keysym, XLookupKeysym(&event, 0), text, count, event.state);
}

KeyEvent
XlibSystem::xlib2vsdkKeyEvent(KeySym keysym, KeySym baseKeysym, const char *text, int count, unsigned int state) {
    KeyEvent result;
    const BOOLEAN shift = (state & ShiftMask) != 0;
    const BOOLEAN control = (state & ControlMask) != 0;
    if (shift) {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_SHIFT);
    }
    if (control) {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_CTRL);
    }
    if ((state & Mod1Mask) != 0) {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_ALT);
    }
    if (identifyBySymbol(keysym, result)) {
        return result;
    }
    if (count > 0) {
        result.setUnicodeId(text[0]);
    }
    if (control && baseKeysym >= XK_a && baseKeysym <= XK_z) {
        result.setKeycode((shift ? KeyEvent::KEY_A : KeyEvent::KEY_a) + (int)(baseKeysym - XK_a));
    } else if (count > 0) {
        result.setKeycode(keyOfCharacter(keysym, text[0]));
    }
    return result;
}

BOOLEAN
XlibSystem::isAutoRepeatRelease(const XKeyEvent &release) {
    if (XEventsQueued(release.display, QueuedAfterReading) == 0) {
        return FALSE;
    }
    XEvent next;
    XPeekEvent(release.display, &next);
    return next.type == KeyPress && next.xkey.window == release.window && next.xkey.keycode == release.keycode &&
           next.xkey.time == release.time;
}

int
XlibSystem::buttonMask(unsigned int button) {
    switch (button) {
    case Button1:
        return MouseEvent::BUTTON1_DOWN_MASK;
    case Button2:
        return MouseEvent::BUTTON2_DOWN_MASK;
    case Button3:
        return MouseEvent::BUTTON3_DOWN_MASK;
    default:
        return 0;
    }
}

int
XlibSystem::mouseModifiers(unsigned int state) {
    int result = 0;
    if ((state & ShiftMask) != 0) {
        result |= SHIFT_DOWN_MASK;
    }
    if ((state & ControlMask) != 0) {
        result |= MouseEvent::CTRL_DOWN_MASK;
    }
    if ((state & Mod1Mask) != 0) {
        result |= ALT_DOWN_MASK;
    }
    if ((state & Button1Mask) != 0) {
        result |= MouseEvent::BUTTON1_DOWN_MASK;
    }
    if ((state & Button2Mask) != 0) {
        result |= MouseEvent::BUTTON2_DOWN_MASK;
    }
    if ((state & Button3Mask) != 0) {
        result |= MouseEvent::BUTTON3_DOWN_MASK;
    }
    return result;
}

MouseEvent
XlibSystem::xlib2vsdkMouseEvent(const XEvent &event) {
    MouseEvent result;
    switch (event.type) {
    case ButtonPress:
    case ButtonRelease: {
        const int state = mouseModifiers(event.xbutton.state);
        const int button = buttonMask(event.xbutton.button);
        result.setX(event.xbutton.x);
        result.setY(event.xbutton.y);
        result.setButton((int)(event.xbutton.button));
        result.setModifiers(event.type == ButtonPress ? state | button : state & ~button);
        result.setClicks(1);
        break;
    }
    case MotionNotify:
        result.setX(event.xmotion.x);
        result.setY(event.xmotion.y);
        result.setModifiers(mouseModifiers(event.xmotion.state));
        break;
    case EnterNotify:
    case LeaveNotify:
        result.setX(event.xcrossing.x);
        result.setY(event.xcrossing.y);
        result.setModifiers(mouseModifiers(event.xcrossing.state));
        break;
    default:
        break;
    }
    return result;
}

MouseEvent
XlibSystem::xlib2vsdkWheelEvent(const XEvent &event) {
    MouseEvent result;
    result.setX(event.xbutton.x);
    result.setY(event.xbutton.y);
    result.setModifiers(mouseModifiers(event.xbutton.state));
    // The buttons 4 and 5 are the vertical wheel: up is a negative rotation in AWT.
    if (event.xbutton.button == Button4) {
        result.setClicks(-1);
    } else if (event.xbutton.button == Button5) {
        result.setClicks(1);
    }
    return result;
}

BOOLEAN
XlibSystem::isWheelButton(const XEvent &event) {
    return event.xbutton.button >= 4 && event.xbutton.button <= 7;
}
