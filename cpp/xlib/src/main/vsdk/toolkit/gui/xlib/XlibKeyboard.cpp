#include <cstring>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include "vsdk/toolkit/gui/xlib/XlibKeyboard.h"

const int XlibKeyboard::KEY_CODES;
const int XlibKeyboard::KEYS;

XlibKeyboard::XlibKeyboard(Display *inDisplay) : display(inDisplay), xkbEventType(0), keys(), characters() {
    int major = XkbMajorVersion;
    int minor = XkbMinorVersion;
    if (!XkbQueryExtension(display, nullptr, &xkbEventType, nullptr, &major, &minor)) {
        xkbEventType = 0;
    }
    readPositions();
    updateLayout();
}

int
XlibKeyboard::keyOfName(const char *name) {
    static const struct {
        const char *name;
        int key;
    } NAMES[] = {
        {"TLDE", KeyEvent::KEY_GRAVE},        {"AE11", KeyEvent::KEY_MINUS},
        {"AE12", KeyEvent::KEY_EQUALS},       {"BKSP", KeyEvent::KEY_BACKSPACE},
        {"TAB", KeyEvent::KEY_TAB},           {"AD11", KeyEvent::KEY_LEFTBRACKET},
        {"AD12", KeyEvent::KEY_RIGHTBRACKET}, {"BKSL", KeyEvent::KEY_BACKSLASH},
        {"AC12", KeyEvent::KEY_BACKSLASH},    {"AC10", KeyEvent::KEY_SEMICOLON},
        {"AC11", KeyEvent::KEY_APOSTROPHE},   {"RTRN", KeyEvent::KEY_ENTER},
        {"LSGT", KeyEvent::KEY_NONUSBACKSLASH}, {"AB08", KeyEvent::KEY_COMMA},
        {"AB09", KeyEvent::KEY_PERIOD},       {"AB10", KeyEvent::KEY_SLASH},
        {"SPCE", KeyEvent::KEY_SPACE},        {"ESC", KeyEvent::KEY_ESC},
        {"LFSH", KeyEvent::KEY_LSHIFT},       {"RTSH", KeyEvent::KEY_RSHIFT},
        {"LCTL", KeyEvent::KEY_LCTRL},        {"RCTL", KeyEvent::KEY_RCTRL},
        {"LALT", KeyEvent::KEY_LALT},         {"RALT", KeyEvent::KEY_RALT},
        {"CAPS", KeyEvent::KEY_CAPSLOCK},     {"NMLK", KeyEvent::KEY_NUMLOCK},
        {"SCLK", KeyEvent::KEY_SCROLLLOCK},   {"PRSC", KeyEvent::KEY_PRINTSCREEN},
        {"PAUS", KeyEvent::KEY_PAUSE},        {"INS", KeyEvent::KEY_INSERT},
        {"DELE", KeyEvent::KEY_DELETE},       {"HOME", KeyEvent::KEY_HOME},
        {"END", KeyEvent::KEY_END},           {"PGUP", KeyEvent::KEY_PAGEUP},
        {"PGDN", KeyEvent::KEY_PAGEDOWN},     {"UP", KeyEvent::KEY_UP},
        {"DOWN", KeyEvent::KEY_DOWN},         {"LEFT", KeyEvent::KEY_LEFT},
        {"RGHT", KeyEvent::KEY_RIGHT},        {"KPDV", KeyEvent::KEY_NUMSLASH},
        {"KPMU", KeyEvent::KEY_NUMASTERISK},  {"KPSU", KeyEvent::KEY_NUMMINUS},
        {"KPAD", KeyEvent::KEY_NUMPLUS},      {"KPEN", KeyEvent::KEY_NUMENTER},
        {"KPDL", KeyEvent::KEY_NUMPERIOD},    {"KPEQ", KeyEvent::KEY_NUMEQUALS},
    };
    for (const auto &entry : NAMES) {
        if (std::strcmp(entry.name, name) == 0) {
            return entry.key;
        }
    }

    // The rows of letters, the digits, the function keys and the digits of the numeric pad are numbered.
    static const char *const ROWS[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    const size_t length = std::strlen(name);
    if (length == 3 && std::strncmp(name, "KP", 2) == 0 && name[2] >= '0' && name[2] <= '9') {
        return KeyEvent::KEY_NUM0 + (name[2] - '0');
    }
    if (length != 4 || name[2] < '0' || name[2] > '9' || name[3] < '0' || name[3] > '9') {
        return KeyEvent::KEY_NONE;
    }
    const int number = (name[2] - '0') * 10 + (name[3] - '0');
    if (std::strncmp(name, "FK", 2) == 0 && number >= 1 && number <= 12) {
        return KeyEvent::KEY_F1 + number - 1;
    }
    if (std::strncmp(name, "AE", 2) == 0 && number >= 1 && number <= 10) {
        return KeyEvent::KEY_0 + number % 10;
    }
    if (name[0] == 'A' && name[1] >= 'B' && name[1] <= 'D') {
        const char *row = ROWS['D' - name[1]];
        if (number >= 1 && number <= static_cast<int>(std::strlen(row))) {
            return KeyEvent::KEY_a + (row[number - 1] - 'a');
        }
    }
    return KeyEvent::KEY_NONE;
}

void
XlibKeyboard::readPositions() {
    XkbDescPtr description = xkbEventType != 0 ? XkbGetMap(display, 0, XkbUseCoreKbd) : nullptr;
    if (description == nullptr) {
        return;
    }
    if (XkbGetNames(display, XkbKeyNamesMask, description) == Success && description->names != nullptr &&
        description->names->keys != nullptr) {
        for (int keycode = description->min_key_code; keycode <= description->max_key_code; keycode++) {
            char name[XkbKeyNameLength + 1] = {0};
            std::memcpy(name, description->names->keys[keycode].name, XkbKeyNameLength);
            keys[keycode] = keyOfName(name);
        }
    }
    XkbFreeKeyboard(description, 0, True);
}

// The keysyms of Latin 1 are their characters, and the ones above 0x01000000 their Unicode code.
unsigned int
XlibKeyboard::characterOf(KeySym keysym) {
    if ((keysym >= 0x20 && keysym <= 0x7e) || (keysym >= 0xa0 && keysym <= 0xff)) {
        return static_cast<unsigned int>(keysym);
    }
    if ((keysym & 0xff000000) == 0x01000000) {
        return static_cast<unsigned int>(keysym & 0x00ffffff);
    }
    return 0;
}

void
XlibKeyboard::updateLayout() {
    unsigned int state = 0;
    XkbStateRec xkbState;
    if (xkbEventType != 0 && XkbGetState(display, XkbUseCoreKbd, &xkbState) == Success) {
        state = XkbBuildCoreState(0, xkbState.group);
    }
    std::memset(characters, 0, sizeof(characters));
    for (int keycode = 0; keycode < KEY_CODES; keycode++) {
        const int key = keys[keycode];
        unsigned int unusedModifiers = 0;
        KeySym keysym = NoSymbol;
        // The keys of the numeric pad write what Num Lock says: they have no character of their own.
        if (KeyEvent::getKeyCharacter(key) != 0 &&
            XkbLookupKeySym(display, static_cast<KeyCode>(keycode), state, &unusedModifiers, &keysym)) {
            characters[key] = characterOf(keysym);
        }
    }

    // A layout that writes the digits with Shift (the French one) has them as the characters of their keys.
    bool hasDigits = false;
    for (int key = KeyEvent::KEY_0; key <= KeyEvent::KEY_9; key++) {
        hasDigits = hasDigits || (characters[key] >= '0' && characters[key] <= '9');
    }
    for (int key = KeyEvent::KEY_0; key <= KeyEvent::KEY_9 && !hasDigits; key++) {
        characters[key] = static_cast<unsigned int>(KeyEvent::getKeyCharacter(key));
    }
}

int
XlibKeyboard::getKey(unsigned int keycode) const {
    return keycode < static_cast<unsigned int>(KEY_CODES) ? keys[keycode] : KeyEvent::KEY_NONE;
}

unsigned int
XlibKeyboard::getCharacter(int key) const {
    return key >= 0 && key < KEYS ? characters[key] : 0;
}

void
XlibKeyboard::readPressedKeys(bool (&pressed)[KEYS]) const {
    char bits[KEY_CODES / 8];
    XQueryKeymap(display, bits);
    std::memset(pressed, 0, sizeof(pressed));
    for (int keycode = 0; keycode < KEY_CODES; keycode++) {
        if ((bits[keycode / 8] & (1 << (keycode % 8))) != 0) {
            pressed[keys[keycode]] = true;
        }
    }
    pressed[KeyEvent::KEY_NONE] = false;
}
