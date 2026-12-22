#include <cstring>
#include <X11/XKBlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "vsdk/toolkit/gui/xlib/XlibKeyboard.h"

const int XlibKeyboard::KEY_CODES;
const int XlibKeyboard::KEYS;

XlibKeyboard::XlibKeyboard(Display *inDisplay) :
    display(inDisplay), xkbEventType(0), positionsFromNames(false), keys(), characters() {
    int major = XkbMajorVersion;
    int minor = XkbMinorVersion;
    if (!XkbQueryExtension(display, nullptr, &xkbEventType, nullptr, &major, &minor)) {
        xkbEventType = 0;
    }
    positionsFromNames = readPositionsFromNames();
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

// The keys of the names of XKB, or false when none of them has the name of a key of a PC keyboard.
bool
XlibKeyboard::readPositionsFromNames() {
    XkbDescPtr description = xkbEventType != 0 ? XkbGetMap(display, 0, XkbUseCoreKbd) : nullptr;
    if (description == nullptr) {
        return false;
    }
    bool named = false;
    if (XkbGetNames(display, XkbKeyNamesMask, description) == Success && description->names != nullptr &&
        description->names->keys != nullptr) {
        for (int keycode = description->min_key_code; keycode <= description->max_key_code; keycode++) {
            char name[XkbKeyNameLength + 1] = {0};
            std::memcpy(name, description->names->keys[keycode].name, XkbKeyNameLength);
            keys[keycode] = keyOfName(name);
            named = named || keys[keycode] != KeyEvent::KEY_NONE;
        }
    }
    XkbFreeKeyboard(description, 0, True);
    return named;
}

// The key of the keysyms of the first group of an X key code, without and with Shift.
int
XlibKeyboard::keyOfKeysyms(KeySym unshifted, KeySym shifted) {
    static const struct {
        KeySym keysym;
        int key;
    } KEYSYMS[] = {
        {XK_grave, KeyEvent::KEY_GRAVE},           {XK_minus, KeyEvent::KEY_MINUS},
        {XK_equal, KeyEvent::KEY_EQUALS},          {XK_BackSpace, KeyEvent::KEY_BACKSPACE},
        {XK_Tab, KeyEvent::KEY_TAB},               {XK_ISO_Left_Tab, KeyEvent::KEY_TAB},
        {XK_bracketleft, KeyEvent::KEY_LEFTBRACKET}, {XK_bracketright, KeyEvent::KEY_RIGHTBRACKET},
        {XK_backslash, KeyEvent::KEY_BACKSLASH},   {XK_semicolon, KeyEvent::KEY_SEMICOLON},
        {XK_apostrophe, KeyEvent::KEY_APOSTROPHE}, {XK_Return, KeyEvent::KEY_ENTER},
        {XK_less, KeyEvent::KEY_NONUSBACKSLASH},   {XK_comma, KeyEvent::KEY_COMMA},
        {XK_period, KeyEvent::KEY_PERIOD},         {XK_slash, KeyEvent::KEY_SLASH},
        {XK_space, KeyEvent::KEY_SPACE},           {XK_Escape, KeyEvent::KEY_ESC},
        {XK_Shift_L, KeyEvent::KEY_LSHIFT},        {XK_Shift_R, KeyEvent::KEY_RSHIFT},
        {XK_Control_L, KeyEvent::KEY_LCTRL},       {XK_Control_R, KeyEvent::KEY_RCTRL},
        {XK_Alt_L, KeyEvent::KEY_LALT},            {XK_Meta_L, KeyEvent::KEY_LALT},
        {XK_Alt_R, KeyEvent::KEY_RALT},            {XK_Meta_R, KeyEvent::KEY_RALT},
        {XK_ISO_Level3_Shift, KeyEvent::KEY_RALT}, {XK_Caps_Lock, KeyEvent::KEY_CAPSLOCK},
        {XK_Num_Lock, KeyEvent::KEY_NUMLOCK},      {XK_Scroll_Lock, KeyEvent::KEY_SCROLLLOCK},
        {XK_Print, KeyEvent::KEY_PRINTSCREEN},     {XK_Pause, KeyEvent::KEY_PAUSE},
        {XK_Insert, KeyEvent::KEY_INSERT},         {XK_Delete, KeyEvent::KEY_DELETE},
        {XK_Home, KeyEvent::KEY_HOME},             {XK_End, KeyEvent::KEY_END},
        {XK_Prior, KeyEvent::KEY_PAGEUP},          {XK_Next, KeyEvent::KEY_PAGEDOWN},
        {XK_Up, KeyEvent::KEY_UP},                 {XK_Down, KeyEvent::KEY_DOWN},
        {XK_Left, KeyEvent::KEY_LEFT},             {XK_Right, KeyEvent::KEY_RIGHT},
        {XK_KP_Divide, KeyEvent::KEY_NUMSLASH},    {XK_KP_Multiply, KeyEvent::KEY_NUMASTERISK},
        {XK_KP_Subtract, KeyEvent::KEY_NUMMINUS},  {XK_KP_Add, KeyEvent::KEY_NUMPLUS},
        {XK_KP_Enter, KeyEvent::KEY_NUMENTER},     {XK_KP_Equal, KeyEvent::KEY_NUMEQUALS},
        {XK_KP_Delete, KeyEvent::KEY_NUMPERIOD},   {XK_KP_Decimal, KeyEvent::KEY_NUMPERIOD},
        {XK_KP_Separator, KeyEvent::KEY_NUMPERIOD}, {XK_KP_Insert, KeyEvent::KEY_NUM0},
        {XK_KP_End, KeyEvent::KEY_NUM1},           {XK_KP_Down, KeyEvent::KEY_NUM2},
        {XK_KP_Next, KeyEvent::KEY_NUM3},          {XK_KP_Left, KeyEvent::KEY_NUM4},
        {XK_KP_Begin, KeyEvent::KEY_NUM5},         {XK_KP_Right, KeyEvent::KEY_NUM6},
        {XK_KP_Home, KeyEvent::KEY_NUM7},          {XK_KP_Up, KeyEvent::KEY_NUM8},
        {XK_KP_Prior, KeyEvent::KEY_NUM9},
    };

    // The digits of the numeric pad may be on either level, as the ones of the layouts that write them with Shift
    if (unshifted >= XK_KP_0 && unshifted <= XK_KP_9) {
        return KeyEvent::KEY_NUM0 + static_cast<int>(unshifted - XK_KP_0);
    }
    if (shifted >= XK_KP_0 && shifted <= XK_KP_9) {
        return KeyEvent::KEY_NUM0 + static_cast<int>(shifted - XK_KP_0);
    }
    // A key with only one letter has it as its capital one
    KeySym lower = NoSymbol;
    KeySym upper = NoSymbol;
    XConvertCase(unshifted, &lower, &upper);
    if (lower >= XK_a && lower <= XK_z) {
        return KeyEvent::KEY_a + static_cast<int>(lower - XK_a);
    }
    if (unshifted >= XK_0 && unshifted <= XK_9) {
        return KeyEvent::KEY_0 + static_cast<int>(unshifted - XK_0);
    }
    if (shifted >= XK_0 && shifted <= XK_9) {
        return KeyEvent::KEY_0 + static_cast<int>(shifted - XK_0);
    }
    if (unshifted >= XK_F1 && unshifted <= XK_F12) {
        return KeyEvent::KEY_F1 + static_cast<int>(unshifted - XK_F1);
    }
    for (const auto &entry : KEYSYMS) {
        if (entry.keysym == unshifted) {
            return entry.key;
        }
    }
    return KeyEvent::KEY_NONE;
}

// The keys of the keysyms of the core protocol, which every server has. A key that writes a character is given to
// its first X key code only, so that a layout that repeats one does not give two key codes to a position.
void
XlibKeyboard::readPositionsFromKeysyms() {
    std::memset(keys, 0, sizeof(keys));
    int minimumKeycode = 0;
    int maximumKeycode = 0;
    XDisplayKeycodes(display, &minimumKeycode, &maximumKeycode);
    if (maximumKeycode >= KEY_CODES) {
        maximumKeycode = KEY_CODES - 1;
    }
    int keysymsPerKeycode = 0;
    KeySym *keysyms = minimumKeycode <= maximumKeycode
        ? XGetKeyboardMapping(display, static_cast<KeyCode>(minimumKeycode), maximumKeycode - minimumKeycode + 1,
                              &keysymsPerKeycode)
        : nullptr;
    if (keysyms == nullptr) {
        return;
    }
    bool given[KEYS] = {false};
    for (int keycode = minimumKeycode; keycode <= maximumKeycode && keysymsPerKeycode > 0; keycode++) {
        const KeySym *keysymsOfKey = keysyms + (keycode - minimumKeycode) * keysymsPerKeycode;
        const int key = keyOfKeysyms(keysymsOfKey[0], keysymsPerKeycode > 1 ? keysymsOfKey[1] : NoSymbol);
        if (key != KeyEvent::KEY_NONE && (KeyEvent::getKeyCharacter(key) == 0 || !given[key])) {
            keys[keycode] = key;
            given[key] = true;
        }
    }
    XFree(keysyms);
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
    // Without the names of XKB, the keysyms of the new layout give the keys
    if (!positionsFromNames) {
        readPositionsFromKeysyms();
    }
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
