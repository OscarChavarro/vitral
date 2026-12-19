#ifndef __VITRAL_XLIB_WINDOW_EVENTS__
#define __VITRAL_XLIB_WINDOW_EVENTS__

struct _XDisplay;
union _XEvent;
class VideoWindow;
class XlibVideoDriver;

/**
The events of the X11 driver of SDL 2.0.20 for its window
(video/x11/SDL_x11events.c and the raw motion of SDL_x11xinput2.c): the keys
and the text, the focus (held back for a while after a change of mode), the
map, the place and the size, the messages of the window manager, the mouse,
the state of the window manager and the changes of the keyboard layout; and
the reset of the screen saver every 30 seconds.  It does not have the drop of
files, the clipboard nor the hit test.
*/
class XlibWindowEvents {
private:
    static constexpr int PENDING_FOCUS_NONE = 0;
    static constexpr int PENDING_FOCUS_IN = 1;
    static constexpr int PENDING_FOCUS_OUT = 2;
    static constexpr unsigned int FOCUS_CLICK_TIMEOUT = 10;
    static constexpr unsigned int SCREENSAVER_INTERVAL = 30000;
    static constexpr int MAX_AXIS = 16;

    // The window (SDL_WindowData)
    int pendingFocus;
    unsigned int pendingFocusTime;
    unsigned int lastFocusEventTime;
    int lastConfigureX;
    int lastConfigureY;
    int lastConfigureW;
    int lastConfigureH;

    bool suspendScreensaver;
    unsigned int screensaverActivity;

    // The last raw motion, to drop the duplicates
    unsigned long rawPreviousTime;
    double rawPreviousX;
    double rawPreviousY;

    // The key release whose repeat is looked for
    unsigned int repeatKeycode;
    unsigned long repeatTime;
    bool repeatFound;

    static int isAnyEvent(_XDisplay *display, _XEvent *event, char *argument);
    static int isKeyRepeat(_XDisplay *display, _XEvent *event, char *argument);
    static int isReparentOfUnmap(_XDisplay *display, _XEvent *event, char *argument);
    static int isMapOfUnmap(_XDisplay *display, _XEvent *event, char *argument);

    bool isRepeatedKey(_XDisplay *display, const _XEvent &event);
    static void sendPressedKeys(const XlibVideoDriver &driver, VideoWindow &video);
    void dispatchFocusIn(XlibVideoDriver &driver, VideoWindow &video);
    void dispatchFocusOut(XlibVideoDriver &driver, VideoWindow &video);
    void dispatchMapNotify(VideoWindow &video);
    void dispatchUnmapNotify(VideoWindow &video);
    void dispatchWithoutWindow(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);
    void handleXinput2(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);
    void handleFocus(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event, bool in);
    void handleKeyPress(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);
    void handleConfigure(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);
    void handleClientMessage(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);
    void handleButton(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event, bool pressed);
    void handleProperty(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event);
    void handleFocusChanges(XlibVideoDriver &driver, VideoWindow &video);

public:
    XlibWindowEvents();

    void reset();

    static bool pollEvent(_XDisplay *display, _XEvent &event);

    void dispatch(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event);

    void pump(XlibVideoDriver &driver, VideoWindow &video);
};

#endif
