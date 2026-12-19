#ifndef __VITRAL_XLIB_SYSTEM__
#define __VITRAL_XLIB_SYSTEM__

#include <X11/Xlib.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
The input events of the X Window System as the ones of Vitral, as AwtSystem does
for AWT in the Java toolkit. It is the only place of the toolkit that knows the
symbols of the keys of X, and it needs only Xlib: it serves the programs that
have their own window and the ones of the Xt Intrinsics, with whatever widget set
(Athena or Motif).

- The mouse modifiers follow the AWT extended masks that the interaction
  techniques expect (`MouseEvent::BUTTON1_DOWN_MASK`...). As in AWT, the mask of a
  press has the pressed button and the one of a release does not (X reports the
  state previous to the event).
- The keys are identified by the character that they write in the layout of the
  user. The Ctrl+letter chords keep the letter in `KeyEvent::keycode` (`KEY_a` to
  `KEY_z`, or `KEY_A` to `KEY_Z` with Shift) while the character is the control
  one, so that a chord is not taken as the plain letter command. The programs that
  bind the positions of the keys, such as a game, use XlibKeyboard,
  which is only in the cpp port because it needs XKB (X11R6.1 and later).
*/
class XlibSystem {
public:
    // The AWT extended masks that MouseEvent does not name.
    enum {
        SHIFT_DOWN_MASK = 64,
        ALT_DOWN_MASK = 512
    };

    // A KeyPress or a KeyRelease.
    static KeyEvent xlib2vsdkKeyEvent(XKeyEvent &event);
    // A key already looked up, such as a synthetic one: its symbol with the modifiers applied, its symbol without
    // them, its characters as XLookupString gives them, and the X mask of the modifiers.
    static KeyEvent xlib2vsdkKeyEvent(KeySym keysym, KeySym baseKeysym, const char *text, int count,
                                      unsigned int state);
    // X repeats a key that is held as pairs of a release and a press with the same time: true for the release of one,
    // which is not to be reported, so that the key is seen as held, as AWT does.
    static BOOLEAN isAutoRepeatRelease(const XKeyEvent &release);

    // A ButtonPress, ButtonRelease, MotionNotify, EnterNotify or LeaveNotify, in the coordinates of its window.
    static MouseEvent xlib2vsdkMouseEvent(const XEvent &event);
    // A ButtonPress of the wheel: its clicks are the rotation, negative upwards, or 0 for any other button.
    static MouseEvent xlib2vsdkWheelEvent(const XEvent &event);
    // True for a ButtonPress or a ButtonRelease of the wheel, the vertical or the horizontal one.
    static BOOLEAN isWheelButton(const XEvent &event);

private:
    XlibSystem() {}

    static BOOLEAN identifyBySymbol(KeySym keysym, KeyEvent &event);
    static int keyOfCharacter(KeySym keysym, char character);
    static int buttonMask(unsigned int button);
    static int mouseModifiers(unsigned int state);
};

#endif
