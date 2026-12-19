#ifndef __VSDK_COCOA_WINDOW_BRIDGE__
#define __VSDK_COCOA_WINDOW_BRIDGE__

#include "vsdk/toolkit/gui/cocoa/CocoaEvent.h"

/**
The only Objective-C of the Cocoa driver (CocoaWindowBridge.mm): the application and its menu, the screens, one
NSWindow with its view (whose Core Animation layer shows the frames) and its delegate, and the events of
NSApplication, given as CocoaEvent.  CocoaVideoDriver, in C++, makes the VideoWindow with it.

The coordinates are the ones of the desktop of VideoWindow: the origin at the top left corner of the first screen,
as X11 and as the global coordinates of Quartz (CGWarpMouseCursorPosition).  The objects of Cocoa are kept as
pointers without a type, retained by the bridge, so that the C++ code that includes this header does not see
Objective-C.
*/
class CocoaWindowBridge
{
  public:
    // The styles of the window
    static constexpr int STYLE_BORDERLESS = 1;
    static constexpr int STYLE_RESIZABLE = 2;

    // The results of poll
    static constexpr int NO_EVENT = 0;
    static constexpr int EVENT = 1;
    static constexpr int OTHER_EVENT = 2;

  private:
    static constexpr int QUEUE_SIZE = 64;

    // The NSWindow, its view and its delegate
    void *window;
    void *view;
    void *delegate;

    // The notifications of the window that are not read yet
    CocoaEvent queue[QUEUE_SIZE];
    int queueHead;
    int queueCount;

    static double primaryScreenHeight();
    static int styleMask(int style);

    bool takeQueued(CocoaEvent &out);

  public:
    CocoaWindowBridge();

    ~CocoaWindowBridge();

    CocoaWindowBridge(const CocoaWindowBridge &) = delete;
    CocoaWindowBridge &operator=(const CocoaWindowBridge &) = delete;

    /**
    The application, a regular one with the Dock icon, and its menu with Quit (Cocoa_RegisterApp).
    */
    static void initApplication();

    /**
    A modal NSAlert with the title, the message and an OK button; it waits until it is closed.
    */
    static bool showMessage(const char *title, const char *message);

    /**
    The data of an NSEvent as a CocoaEvent, for CocoaSystem, with the places in the view of the window (an NSEvent *, an
    NSWindow * and an NSView *, which may be nullptr); false for the events that are not of the keyboard nor the mouse.
    It also serves the programs that have a window of their own.
    */
    static bool readEvent(void *nsEvent, void *nsWindow, void *nsView, CocoaEvent &out);

    static int getScreenCount();

    /**
    The place and the size of the screen in points, and its refresh rate (0 when unknown).
    */
    static void getScreenFrame(int index, int &x, int &y, int &w, int &h, int &refreshRate);

    /**
    The part of the screen without the menu bar and the Dock.
    */
    static void getScreenVisibleFrame(int index, int &x, int &y, int &w, int &h);

    /**
    The window with the content at x, y of w x h points, hidden; false when Cocoa does not make it.
    */
    bool create(int x, int y, int w, int h, int style);

    void destroy();

    bool isCreated() const;

    void setTitle(const char *title);

    /**
    The icon of the application in the Dock, from the pixels 0xAARRGGBB.
    */
    void setIcon(const unsigned int *argb, int width, int height);

    void setMinimumSize(int w, int h);

    void setContentRect(int x, int y, int w, int h);

    void getContentRect(int &x, int &y, int &w, int &h) const;

    /**
    The window in front, with the keyboard, and the application active.
    */
    void show();

    void hide();

    void minimize();

    /**
    A borderless window over the whole screen, without the menu bar and the Dock.
    */
    void enterFullscreen(int screen);

    /**
    The style of before and the menu bar and the Dock back; the caller sets the place and the size.
    */
    void leaveFullscreen(int style);

    /**
    The CALayer of the view (a CALayer *), or nullptr without a window.
    */
    void *getLayer() const;

    /**
    The next event: a notification of the window that was not read yet, or an event of the application that comes
    within timeoutMs (-1 forever).  EVENT when 'out' has it; OTHER_EVENT when an event came that is not for the
    driver (AppKit got it); NO_EVENT when the time ran out.  The events that are not keys go to AppKit too, which
    moves the window and runs the menu; the keys do not, since AppKit would beep for them.
    */
    int poll(int timeoutMs, CocoaEvent &out);

    /**
    Adds a notification of the window (for the delegate and the view); dropped when the queue is full.
    */
    void post(const CocoaEvent &event);
};

#endif
