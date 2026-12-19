#ifndef __VITRAL_XLIB_KEYBOARD__
#define __VITRAL_XLIB_KEYBOARD__

#include <X11/Xlib.h>
#include "vsdk/toolkit/gui/KeyEvent.h"

/**
The keys of the keyboard of an X server as the ones of Vitral, for the programs
that bind their commands to the positions of the keys, such as a game: the code
of a key is the one that it has on a US keyboard, whatever its layout is
(XlibSystem gives the code of the character instead), so that a key has the same
code when it goes down and when it goes up.

The position comes from the name that XKB gives to each key (<AD01> is the first
key of the row of the letters D), which does not depend on the layout nor on the
X key codes of each server. The letters have the codes of the small ones.
*/
class XlibKeyboard {
public:
    static const int KEY_CODES = 256;
    static const int KEYS = KeyEvent::KEY_SCROLLLOCK + 1;

    explicit XlibKeyboard(Display *display);

    // The layout changed (MappingNotify, or the state of XKB): reads the characters of the keys again.
    void updateLayout();

    // The key of the X key code, or KeyEvent::KEY_NONE.
    int getKey(unsigned int keycode) const;
    // The Unicode character of the key in the layout, without modifiers, or 0 when it writes none.
    unsigned int getCharacter(int key) const;
    // Marks the keys that are down now.
    void readPressedKeys(bool (&pressed)[KEYS]) const;
    // The type of the events of XKB, or 0 without the extension.
    int getXkbEventType() const { return xkbEventType; }

private:
    Display *display;
    int xkbEventType;
    int keys[KEY_CODES];
    unsigned int characters[KEYS];

    void readPositions();
    static int keyOfName(const char *name);
    static unsigned int characterOf(KeySym keysym);
};

#endif
