#ifndef __VSDK_COCOA_SYSTEM__
#define __VSDK_COCOA_SYSTEM__

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/cocoa/CocoaEvent.h"

/**
The input events of macOS as the ones of VITRAL, as AwtSystem does for AWT in the Java toolkit and XlibSystem for the
X Window System. It is the only place of the toolkit that knows what the data of an NSEvent mean. It reads them from a
CocoaEvent, which CocoaWindowBridge::readEvent makes of the NSEvent of any window, so it needs no Objective-C.

- The mouse modifiers follow the AWT extended masks that the interaction techniques expect
  (`MouseEvent::BUTTON1_DOWN_MASK`...). As in AWT, the mask of a press has the pressed button and the one of a release
  does not.
- The keys are identified by the character that they write in the layout of the user. The Ctrl+letter chords keep the
  letter in `KeyEvent::keycode` (`KEY_a` to `KEY_z`, or `KEY_A` to `KEY_Z` with Shift) while the character is the
  control one. The Option key writes other characters (Option+A is å): when they are the ones of no key, the key is
  also the one of the letter. The programs that bind the positions of the keys, such as a game, use CocoaKeyboard.
*/
class CocoaSystem
{
  public:
    // The AWT extended masks that MouseEvent does not name; the command key is the Meta of AWT
    static constexpr int SHIFT_DOWN_MASK = 64;
    static constexpr int META_DOWN_MASK = 256;
    static constexpr int ALT_DOWN_MASK = 512;

    /**
    A KEY_DOWN, a KEY_UP or a MODIFIERS. The command key is the MASK_WINKEY.
    */
    static KeyEvent cocoa2vsdkKeyEvent(const CocoaEvent &event);

    /**
    Whether the key of the event went down. Cocoa does not say if a modifier (MODIFIERS) went down or up: it is the bit
    of its side in the flags, and for Caps Lock its light.
    */
    static bool isKeyPressed(const CocoaEvent &event);

    /**
    Whether a KEY_DOWN types text: the function keys of AppKit and the control characters are not text.
    */
    static bool isText(const CocoaEvent &event);

    /**
    The flag of a modifier that has two sides (KEY_LSHIFT, KEY_RSHIFT...), or 0 for any other key.
    */
    static unsigned long getSideFlag(int key);

    /**
    A MOUSE_DOWN, MOUSE_UP, MOUSE_MOVED (dragging or not) or any other event with the place of the mouse, in the
    coordinates of its view.
    */
    static MouseEvent cocoa2vsdkMouseEvent(const CocoaEvent &event);

    /**
    A WHEEL: its vertical steps are the rotation, negative upwards.
    */
    static MouseEvent cocoa2vsdkWheelEvent(const CocoaEvent &event);

    /**
    The whole steps of a delta of the wheel, away from zero; the trackpads, which are precise, have ten deltas in a
    step.
    */
    static int getWheelSteps(double delta, bool precise);

  private:
    CocoaSystem() = delete;

    static bool isAppKitFunction(unsigned int character);
    static bool isKeypad(int key);
    static char characterOf(unsigned int character);
    static char characterOfCommand(int key);
    static int keyOfCharacter(unsigned int character);
    static int buttonMask(int button);
    static int mouseModifiers(const CocoaEvent &event);
};

#endif
