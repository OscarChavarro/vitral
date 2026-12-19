#ifndef __VSDK_COCOA_SYSTEM_SHORTCUTS__
#define __VSDK_COCOA_SYSTEM_SHORTCUTS__

/**
The keyboard shortcuts of macOS, such as Control and an arrow (Mission Control and its spaces), Control and a function
key or Command and Tab. The window server takes them before any application sees them, so a program that uses Control
as one more key, such as a game, does not get the arrows while Control is down.

There is no public function to turn them off without the permissions of accessibility. These are the private ones of
the window server that SDL uses (Cocoa_SetWindowKeyboardGrab), looked up when the program runs: without them, the
shortcuts stay as they are. They only count for this process, and end with it: the settings of the user do not change.
*/
class CocoaSystemShortcuts
{
  public:
    /**
    Turns the shortcuts on or off while this process has the keyboard; false when macOS does not let.
    */
    static bool setEnabled(bool enabled);

  private:
    CocoaSystemShortcuts() = delete;

    static constexpr int MODE_ENABLE = 0;
    static constexpr int MODE_DISABLE = 1;
};

#endif
