#ifndef __VSDK_COCOA_KEYBOARD__
#define __VSDK_COCOA_KEYBOARD__

/**
The keys of macOS as the ones of VITRAL (KeyEvent), by their position on a US keyboard: the table of the virtual key
codes of the Mac keyboards (kVK_*, the keyCode of an NSEvent).
*/
class CocoaKeyboard
{
  private:
    static constexpr int KEY_CODES = 128;
    static const int KEYS[KEY_CODES];

  public:
    /**
    The key of a virtual key code, or KeyEvent::KEY_NONE.
    */
    static int getKey(unsigned int keyCode);
};

#endif
