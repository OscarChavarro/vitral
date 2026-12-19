#ifndef __VITRAL_XLIB_VIDEO_DRIVER__
#define __VITRAL_XLIB_VIDEO_DRIVER__

#include "java/lang/String.h"

#include "vsdk/toolkit/gui/window/VideoDriver.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowState.h"

struct _XDisplay;
struct _XIC;
struct _XIM;
union _XEvent;
class XlibWindowEvents;
class XlibKeyboard;

/**
The X11 video driver of SDL 2.0.20 (video/x11): its own connection to the X
server, the displays of XRandR, one window with the properties that SDL gives
it, full screen through the window manager (or by hand without one), the grab
and the relative motion of the mouse with XInput 2, and the events
(XlibWindowEvents).  It does not have the clipboard, the drop of files, the touch
screens, the pointer barriers of XFixes, Xinerama, XVidMode nor the input
methods of DBus; the text goes through XIM.
*/
class XlibVideoDriver : public VideoDriver {
public:
    // The atoms
    static constexpr int WM_PROTOCOLS = 0;
    static constexpr int WM_DELETE_WINDOW = 1;
    static constexpr int WM_TAKE_FOCUS = 2;
    static constexpr int NET_WM_STATE = 3;
    static constexpr int NET_WM_STATE_HIDDEN = 4;
    static constexpr int NET_WM_STATE_FOCUSED = 5;
    static constexpr int NET_WM_STATE_MAXIMIZED_VERT = 6;
    static constexpr int NET_WM_STATE_MAXIMIZED_HORZ = 7;
    static constexpr int NET_WM_STATE_FULLSCREEN = 8;
    static constexpr int NET_WM_ICON = 9;
    static constexpr int NET_WM_PING = 10;
    static constexpr int NET_WM_USER_TIME = 11;
    static constexpr int NET_FRAME_EXTENTS = 12;
    static constexpr int XKLAVIER_STATE = 13;
    static constexpr int ATOM_COUNT = 14;

    // The time after a change of mode when the focus events wait
    static constexpr unsigned int PENDING_FOCUS_TIME = 200;

private:
    static const char *const ATOM_NAMES[ATOM_COUNT];

    _XDisplay *display;
    java::String classname;
    long processId;
    unsigned long atoms[ATOM_COUNT];
    bool netWm;
    int xinput2Opcode;
    // The keys of VITRAL by their X key codes
    XlibKeyboard *keyboard;
    // The input method of the text, or nullptr
    _XIM *inputMethod;
    XlibWindowEvents *events;
    unsigned int lastModeChangeDeadline;
    unsigned long emptyCursor;
    bool brokenPointerGrab;

    // The window
    unsigned long window;
    _XIC *inputContext;
    unsigned long colormap;
    bool directColor;
    unsigned long fswindow;
    int borderLeft;
    int borderTop;
    unsigned long userTime;

    static int isMapNotify(_XDisplay *eventDisplay, _XEvent *event, char *window);
    static int isUnmapNotify(_XDisplay *eventDisplay, _XEvent *event, char *window);

    void initXinput2();
    void openInputMethod();
    bool isMapped() const;
    void beginLegacyFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay);
    void endLegacyFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay);
    void setKeyboardGrab(bool grabbed);

public:
    XlibVideoDriver();
    ~XlibVideoDriver() override;
    XlibVideoDriver(const XlibVideoDriver &) = delete;
    XlibVideoDriver &operator=(const XlibVideoDriver &) = delete;

    bool isConnected() const;

    bool init(VideoWindow &video) override;
    void readDisplayModes(VideoDisplay &videoDisplay) override;
    bool canSetDisplayMode() const override;
    bool setDisplayMode(VideoDisplay &videoDisplay, const DisplayMode &mode) override;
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
    void setWindowFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay, bool fullscreen) override;
    void setWindowGrab(VideoWindow &video, bool mouseGrabbed) override;
    unsigned int getKeyCharacter(int key) const override;
    void pumpEvents(VideoWindow &video) override;
    bool canWait() const override;
    int waitEventTimeout(VideoWindow &video, int timeout) override;
    void showCursor(VideoWindow &video, bool visible) override;
    bool canWarp() const override;
    void warpMouse(VideoWindow &video, int x, int y) override;
    bool setRelativeMouseMode(bool enabled) override;
    WindowSurface *createSurface(VideoWindow &video) override;

    unsigned long getWindow() const;

    // For the events
    static unsigned int getTicks();
    static bool ticksPassed(unsigned int now, unsigned int deadline);
    _XDisplay *getDisplay() const;
    unsigned long getAtom(int atom) const;
    _XIC *getInputContext() const;
    XlibKeyboard &getKeyboard() const;
    int getXinput2Opcode() const;
    unsigned int getLastModeChangeDeadline() const;
    void setLastModeChangeDeadline(unsigned int deadline);
    int getNetWMState(unsigned long window) const;
    void setFrameBorders(int left, int top);
    void updateUserTime(unsigned long time);
    void initUserTime(unsigned long time);
    void ungrabKeyboard();
};

inline bool
XlibVideoDriver::isConnected() const {
    return display != nullptr;
}

/**
SDL_TICKS_PASSED: the time is at the deadline or past it.
*/
inline bool
XlibVideoDriver::ticksPassed(unsigned int now, unsigned int deadline) {
    return static_cast<int>(deadline - now) <= 0;
}

inline _XDisplay *
XlibVideoDriver::getDisplay() const {
    return display;
}

/**
The flags of the window from its _NET_WM_STATE, and hidden when it is not mapped (X11_GetNetWMState).
*/
inline int
XlibVideoDriver::getNetWMState(unsigned long window) const {
    return XlibWindowState::getNetWMState(display, window, atoms);
}

inline unsigned long
XlibVideoDriver::getAtom(int atom) const {
    return atoms[atom];
}

inline _XIC *
XlibVideoDriver::getInputContext() const {
    return inputContext;
}

inline XlibKeyboard &
XlibVideoDriver::getKeyboard() const {
    return *keyboard;
}

/**
The major opcode of XInput 2, or -1 when the server does not have the version 2.2.
*/
inline int
XlibVideoDriver::getXinput2Opcode() const {
    return xinput2Opcode;
}

inline unsigned int
XlibVideoDriver::getLastModeChangeDeadline() const {
    return lastModeChangeDeadline;
}

inline void
XlibVideoDriver::setLastModeChangeDeadline(unsigned int deadline) {
    lastModeChangeDeadline = deadline;
}

/**
The size of the left and top borders of the frame of the window manager (_NET_FRAME_EXTENTS).
*/
inline void
XlibVideoDriver::setFrameBorders(int left, int top) {
    borderLeft = left;
    borderTop = top;
}

/**
A valid time from the server before the user acts on the window.
*/
inline void
XlibVideoDriver::initUserTime(unsigned long time) {
    if (userTime == 0) {
        userTime = time;
    }
}

#endif
