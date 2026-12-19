#ifndef __VSDK_COCOA_VIDEO_DRIVER__
#define __VSDK_COCOA_VIDEO_DRIVER__

#include "vsdk/toolkit/gui/window/cocoa/CocoaWindowBridge.h"
#include "vsdk/toolkit/gui/window/VideoDriver.h"

/**
The video driver of macOS, as the Cocoa driver of SDL 2.0.20 (video/cocoa), in C++ over CocoaWindowBridge, which holds
the Objective-C: the screens as the displays (only their desktop mode), one window whose layer shows the frames
(CocoaWindowSurface), and the events of the application, read by pumpEvents on the main thread.  The keys are the
virtual key codes of the Mac keyboards (CocoaKeyboard), with the characters of the US layout; the relative mouse
separates the cursor from the mouse (CGAssociateMouseAndMouseCursorPosition) and gives the deltas of the events.
The desktop full screen is a borderless window over the screen, with the menu bar and the Dock hidden; the modes of
the displays do not change.

While the window has the keyboard, the shortcuts of the system are off (CocoaSystemShortcuts), so that the arrows come
while Control is down. They are on while the command key is down, so that Command and Tab always leaves the window.
*/
class CocoaVideoDriver : public VideoDriver
{
  private:
    // The command key and Q, which ask the window to close
    static constexpr unsigned int KEY_CODE_Q = 12;

    CocoaWindowBridge bridge;
    bool cursorHidden;
    bool relativeMouse;
    bool systemShortcuts;
    // The parts of a pixel of the relative motion that were not sent yet
    double pendingMotionX;
    double pendingMotionY;

    static int styleOf(int flags);

    void handleEvent(VideoWindow &video, const CocoaEvent &event);
    void handleKey(VideoWindow &video, const CocoaEvent &event, bool pressed);
    void handleModifiers(VideoWindow &video, const CocoaEvent &event);
    void handleMouseMotion(VideoWindow &video, const CocoaEvent &event);
    void handleMouseButton(VideoWindow &video, const CocoaEvent &event, bool pressed);
    void handleWheel(VideoWindow &video, const CocoaEvent &event);
    void windowChanged(VideoWindow &video);
    void setSystemShortcuts(bool enabled);

  public:
    CocoaVideoDriver();
    ~CocoaVideoDriver() override;
    CocoaVideoDriver(const CocoaVideoDriver &) = delete;
    CocoaVideoDriver &operator=(const CocoaVideoDriver &) = delete;

    bool init(VideoWindow &video) override;
    void readDisplayModes(VideoDisplay &display) override;
    bool canSetDisplayMode() const override;
    bool setDisplayMode(VideoDisplay &display, const DisplayMode &mode) override;
    bool createWindow(VideoWindow &video) override;
    void destroyWindow(VideoWindow &video) override;
    void setWindowTitle(VideoWindow &video, const char *title) override;
    void setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height) override;
    void setWindowMinimumSize(VideoWindow &video) override;
    void setWindowSize(VideoWindow &video) override;
    void showWindow(VideoWindow &video) override;
    void hideWindow(VideoWindow &video) override;
    bool canMinimize() const override;
    void minimizeWindow(VideoWindow &video) override;
    void setWindowFullscreen(VideoWindow &video, const VideoDisplay &display, bool fullscreen) override;
    void setWindowGrab(VideoWindow &video, bool mouseGrabbed) override;
    void pumpEvents(VideoWindow &video) override;
    bool canWait() const override;
    int waitEventTimeout(VideoWindow &video, int timeout) override;
    void showCursor(VideoWindow &video, bool visible) override;
    bool canWarp() const override;
    void warpMouse(VideoWindow &video, int x, int y) override;
    bool setRelativeMouseMode(bool enabled) override;
    WindowSurface *createSurface(VideoWindow &video) override;
};

#endif
