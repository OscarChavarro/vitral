#include <cerrno>
#include <clocale>
#include <cstdlib>
#include <cstring>
#include <poll.h>
#include <unistd.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XInput2.h>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/gui/xlib/XlibKeyboard.h"
#include "vsdk/toolkit/gui/window/NativeVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/xlib/XlibDisplays.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowEvents.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowTitle.h"
#include "vsdk/toolkit/gui/window/xlib/XlibVideoDriver.h"
#include "vsdk/toolkit/gui/window/xlib/XcbWindowSurface.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowState.h"

const char *const XlibVideoDriver::ATOM_NAMES[ATOM_COUNT] = {"WM_PROTOCOLS",
                                                             "WM_DELETE_WINDOW",
                                                             "WM_TAKE_FOCUS",
                                                             "_NET_WM_STATE",
                                                             "_NET_WM_STATE_HIDDEN",
                                                             "_NET_WM_STATE_FOCUSED",
                                                             "_NET_WM_STATE_MAXIMIZED_VERT",
                                                             "_NET_WM_STATE_MAXIMIZED_HORZ",
                                                             "_NET_WM_STATE_FULLSCREEN",
                                                             "_NET_WM_ICON",
                                                             "_NET_WM_PING",
                                                             "_NET_WM_USER_TIME",
                                                             "_NET_FRAME_EXTENTS",
                                                             "XKLAVIER_STATE"};

/**
Opens the connection to the X server of DISPLAY (X11_CreateDevice); isConnected() tells whether it worked.
*/
XlibVideoDriver::XlibVideoDriver()
    : display(XOpenDisplay(nullptr)), classname(), processId(0), atoms(), netWm(false), xinput2Opcode(-1),
      keyboard(nullptr), inputMethod(nullptr), events(nullptr), lastModeChangeDeadline(0), emptyCursor(0),
      brokenPointerGrab(false), window(0), inputContext(nullptr), colormap(0), directColor(false), fswindow(0),
      borderLeft(0), borderTop(0), userTime(0) {
}

/**
Closes the keyboard, the cursor and the connection (X11_VideoQuit and X11_DeleteDevice).
*/
XlibVideoDriver::~XlibVideoDriver() {
    if (display == nullptr) {
        return;
    }
    delete events;
    delete keyboard;
    if (inputMethod != nullptr) {
        XCloseIM(inputMethod);
    }
    if (emptyCursor != 0) {
        XFreeCursor(display, emptyCursor);
    }
    XCloseDisplay(display);
}

unsigned int
XlibVideoDriver::getTicks() {
    return static_cast<unsigned int>(java::System::nanoTime() / 1000000);
}

/**
Reads the name of the program, the atoms, the window manager, the displays,
XInput 2 and the keyboard (X11_VideoInit).
*/
bool
XlibVideoDriver::init(VideoWindow &video) {
    const char *wmClass = getenv("SDL_VIDEO_X11_WMCLASS");
    if (wmClass != nullptr) {
        classname = wmClass;
    } else {
        char link[1024];
        const ssize_t size = readlink("/proc/self/exe", link, sizeof(link) - 1);
        if (size > 0) {
            link[size] = '\0';
            const java::String path(link);
            classname = path.substring(path.lastIndexOf('/') + 1);
        } else {
            classname = "SDL_App";
        }
    }
    processId = static_cast<long>(getpid());

    for (int i = 0; i < ATOM_COUNT; i++) {
        atoms[i] = XInternAtom(display, ATOM_NAMES[i], False);
    }
    netWm = XlibWindowState::hasWindowManager(display);
    XlibDisplays::readDisplays(display, video);
    if (video.getDisplayCount() == 0) {
        return false;
    }
    initXinput2();

    keyboard = new XlibKeyboard(display);
    openInputMethod();
    events = new XlibWindowEvents();
    return true;
}

/**
The repeat of the keys on, and the input method of the text as X11_InitKeyboard: opened with the locale of the
environment and the modifiers of XMODIFIERS, without the IBus and fcitx ones, which SDL uses through DBus.
*/
void
XlibVideoDriver::openInputMethod() {
    XKeyboardState values;
    memset(&values, 0, sizeof(values));
    values.global_auto_repeat = AutoRepeatModeOff;
    XGetKeyboardControl(display, &values);
    if (values.global_auto_repeat != AutoRepeatModeOn) {
        XAutoRepeatOn(display);
    }
    Bool detectableRepeat = False;
    XkbSetDetectableAutoRepeat(display, True, &detectableRepeat);

    // Set the locale, and call XSetLocaleModifiers before XOpenIM so that
    // Compose keys will work correctly
    const char *previousLocale = setlocale(LC_ALL, nullptr);
    const java::String savedLocale = previousLocale != nullptr ? previousLocale : "";
    const char *previousModifiers = XSetLocaleModifiers(nullptr);
    const java::String savedModifiers = previousModifiers != nullptr ? previousModifiers : "";
    const char *envModifiers = getenv("XMODIFIERS");
    const java::String modifiers = envModifiers != nullptr ? envModifiers : "";
    const bool dbusInputMethod = modifiers.contains("@im=ibus") || modifiers.contains("@im=fcitx");

    setlocale(LC_ALL, "");
    XSetLocaleModifiers(dbusInputMethod || !detectableRepeat ? "@im=none" : "");
    inputMethod =
        XOpenIM(display, nullptr, const_cast<char *>(classname.c_str()), const_cast<char *>(classname.c_str()));

    // Reset the locale and the modifiers of X back to how they were, locale
    // first because the modifiers depend on it
    setlocale(LC_ALL, previousLocale != nullptr ? savedLocale.c_str() : nullptr);
    XSetLocaleModifiers(previousModifiers != nullptr ? savedModifiers.c_str() : nullptr);
}

unsigned int
XlibVideoDriver::getKeyCharacter(int key) const {
    return keyboard != nullptr ? keyboard->getCharacter(key) : VideoDriver::getKeyCharacter(key);
}

/**
XInput 2.2, with the raw motion and buttons of all the master devices (X11_InitXinput2).
*/
void
XlibVideoDriver::initXinput2() {
    int opcode, event, error;
    int major = 2;
    int minor = 2;

    if (!XQueryExtension(display, "XInputExtension", &opcode, &event, &error) ||
        XIQueryVersion(display, &major, &minor) != Success || major < 2) {
        return;
    }
    xinput2Opcode = opcode;

    unsigned char mask[3] = {0, 0, 0};
    XIEventMask eventMask;
    eventMask.deviceid = XIAllMasterDevices;
    eventMask.mask_len = sizeof(mask);
    eventMask.mask = mask;
    XISetMask(mask, XI_RawMotion);
    XISetMask(mask, XI_RawButtonPress);
    XISetMask(mask, XI_RawButtonRelease);
    XISelectEvents(display, DefaultRootWindow(display), &eventMask, 1);
}

void
XlibVideoDriver::readDisplayModes(VideoDisplay &videoDisplay) {
    XlibDisplays::readModes(display, videoDisplay);
}

bool
XlibVideoDriver::canSetDisplayMode() const {
    return true;
}

/**
The focus events wait a while after a change of mode (X11_SetDisplayMode).
*/
bool
XlibVideoDriver::setDisplayMode(VideoDisplay &videoDisplay, const DisplayMode &mode) {
    lastModeChangeDeadline = getTicks() + PENDING_FOCUS_TIME * 2;
    return XlibDisplays::setMode(display, videoDisplay, mode);
}

int
XlibVideoDriver::isMapNotify(_XDisplay *eventDisplay, _XEvent *event, char *window) {
    return event->type == MapNotify && event->xmap.window == *reinterpret_cast<Window *>(window);
}

int
XlibVideoDriver::isUnmapNotify(_XDisplay *eventDisplay, _XEvent *event, char *window) {
    return event->type == UnmapNotify && event->xunmap.window == *reinterpret_cast<Window *>(window);
}

bool
XlibVideoDriver::isMapped() const {
    XWindowAttributes attributes;
    XGetWindowAttributes(display, window, &attributes);
    return attributes.map_state != IsUnmapped;
}

/**
Creates the X window as X11_CreateWindow and SetupWindowData: the visual of the
display (a writable linear colormap for direct color), the hints of the size,
the position, the input, the class and the group, the process, the state, the
type, the bypass of the compositor, the protocols, the input context of the
text and the events.
*/
bool
XlibVideoDriver::createWindow(VideoWindow &video) {
    const int index = video.getWindowDisplayIndex();
    const VideoDisplay &videoDisplay = video.getDisplay(index >= 0 ? index : 0);
    const int screen = videoDisplay.getScreen();
    int windowW, windowH;
    video.getWindowSize(windowW, windowH);
    const int flags = video.getWindowFlags();

    XVisualInfo info;
    if (!XMatchVisualInfo(display, screen, DefaultDepth(display, screen),
                          XlibDisplays::screenVisualClass(display, screen), &info)) {
        return false;
    }
    Visual *visual = info.visual;

    XSetWindowAttributes attributes;
    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = False;
    attributes.backing_store = NotUseful;
    attributes.background_pixmap = None;
    attributes.border_pixel = 0;
    directColor = info.c_class == DirectColor;
    if (directColor) {
        const int colors = visual->map_entries;
        XColor *cells = new XColor[colors];
        unsigned long masks[3] = {visual->red_mask, visual->green_mask, visual->blue_mask};
        int shifts[3] = {0, 0, 0};

        attributes.colormap = XCreateColormap(display, RootWindow(display, screen), visual, AllocAll);
        for (int c = 0; c < 3; c++) {
            while ((masks[c] & 1) == 0) {
                shifts[c]++;
                masks[c] >>= 1;
            }
        }
        for (int i = 0; i < colors; i++) {
            const unsigned long rbits = (masks[0] * i) / (colors - 1);
            const unsigned long gbits = (masks[1] * i) / (colors - 1);
            const unsigned long bbits = (masks[2] * i) / (colors - 1);
            cells[i].pixel = (rbits << shifts[0]) | (gbits << shifts[1]) | (bbits << shifts[2]);
            cells[i].red = static_cast<unsigned short>((0xffff * i) / (colors - 1));
            cells[i].green = static_cast<unsigned short>((0xffff * i) / (colors - 1));
            cells[i].blue = static_cast<unsigned short>((0xffff * i) / (colors - 1));
            cells[i].flags = DoRed | DoGreen | DoBlue;
        }
        XStoreColors(display, attributes.colormap, cells, colors);
        delete[] cells;
    } else {
        attributes.colormap = XCreateColormap(display, RootWindow(display, screen), visual, AllocNone);
    }
    colormap = attributes.colormap;

    window = XCreateWindow(
        display, RootWindow(display, screen), video.getX(), video.getY(), windowW, windowH, 0, info.depth, InputOutput,
        visual, CWOverrideRedirect | CWBackPixmap | CWBorderPixel | CWBackingStore | CWColormap, &attributes);
    if (window == 0) {
        return false;
    }
    XlibWindowState::setBordered(display, window, (flags & VideoWindow::WINDOW_BORDERLESS) == 0);

    XSizeHints *sizeHints = XAllocSizeHints();
    sizeHints->flags = 0;
    if ((flags & VideoWindow::WINDOW_RESIZABLE) == 0) {
        sizeHints->min_width = sizeHints->max_width = windowW;
        sizeHints->min_height = sizeHints->max_height = windowH;
        sizeHints->flags |= PMaxSize | PMinSize;
    }
    sizeHints->x = video.getX();
    sizeHints->y = video.getY();
    sizeHints->flags |= USPosition;

    XWMHints *wmHints = XAllocWMHints();
    wmHints->input = True;
    wmHints->window_group =
        static_cast<XID>(static_cast<unsigned long>(processId) ^ reinterpret_cast<unsigned long>(this));
    wmHints->flags = InputHint | WindowGroupHint;

    XClassHint *classHints = XAllocClassHint();
    classHints->res_name = const_cast<char *>(classname.c_str());
    classHints->res_class = const_cast<char *>(classname.c_str());

    XSetWMProperties(display, window, nullptr, nullptr, nullptr, 0, sizeHints, wmHints, classHints);
    XFree(sizeHints);
    XFree(wmHints);
    XFree(classHints);

    if (processId > 0) {
        const long pidValue = processId;
        XChangeProperty(display, window, XInternAtom(display, "_NET_WM_PID", False), XA_CARDINAL, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char *>(&pidValue), 1);
    }
    XlibWindowState::setNetWMState(display, window, atoms, flags);

    const Atom windowType = XInternAtom(display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
    XChangeProperty(display, window, XInternAtom(display, "_NET_WM_WINDOW_TYPE", False), XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&windowType), 1);

    // Disable compositing for "normal" windows
    const long compositor = 1;
    XChangeProperty(display, window, XInternAtom(display, "_NET_WM_BYPASS_COMPOSITOR", False), XA_CARDINAL, 32,
                    PropModeReplace, reinterpret_cast<const unsigned char *>(&compositor), 1);

    Atom protocols[3] = {atoms[WM_DELETE_WINDOW], atoms[WM_TAKE_FOCUS], atoms[NET_WM_PING]};
    XSetWMProtocols(display, window, protocols, 3);

    // SetupWindowData
    if (inputMethod != nullptr) {
        inputContext = XCreateIC(inputMethod, XNClientWindow, window, XNFocusWindow, window, XNInputStyle,
                                 XIMPreeditNothing | XIMStatusNothing, nullptr);
    }
    XWindowAttributes current;
    XGetWindowAttributes(display, window, &current);
    video.setWindowRect(current.x, current.y, current.width, current.height);
    if (current.map_state != IsUnmapped) {
        video.addWindowFlags(VideoWindow::WINDOW_SHOWN);
    }
    video.addWindowFlags(XlibWindowState::getNetWMState(display, window, atoms));
    Window focal;
    int revertTo = 0;
    XGetInputFocus(display, &focal, &revertTo);
    if (focal == window) {
        video.addWindowFlags(VideoWindow::WINDOW_INPUT_FOCUS);
    }
    if ((video.getWindowFlags() & VideoWindow::WINDOW_INPUT_FOCUS) != 0) {
        video.setKeyboardFocus(true);
    }

    long filterEvents = 0;
    if (inputContext != nullptr) {
        XGetICValues(inputContext, XNFilterEvents, &filterEvents, nullptr);
    }
    XSelectInput(display, window,
                 FocusChangeMask | EnterWindowMask | LeaveWindowMask | ExposureMask | ButtonPressMask |
                     ButtonReleaseMask | PointerMotionMask | KeyPressMask | KeyReleaseMask | PropertyChangeMask |
                     StructureNotifyMask | KeymapStateMask | filterEvents);
    XSelectInput(display, RootWindow(display, screen), PropertyChangeMask);
    XkbSelectEvents(display, XkbUseCoreKbd, XkbStateNotifyMask, XkbStateNotifyMask);
    XFlush(display);
    events->reset();
    return true;
}

/**
X11_DestroyWindow.
*/
void
XlibVideoDriver::destroyWindow(VideoWindow &video) {
    if (inputContext != nullptr) {
        XDestroyIC(inputContext);
        inputContext = nullptr;
    }
    if (window != 0) {
        XDestroyWindow(display, window);
        XFlush(display);
        window = 0;
    }
    if (colormap != 0) {
        XFreeColormap(display, colormap);
        colormap = 0;
    }
}

void
XlibVideoDriver::setWindowTitle(VideoWindow &video, const char *title) {
    XlibWindowTitle::set(display, window, title);
}

/**
_NET_WM_ICON: the width, the height and the pixels 0xAARRGGBB, one per long (X11_SetWindowIcon).
*/
void
XlibVideoDriver::setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height) {
    const int size = 2 + width * height;
    long *data = new long[size];

    data[0] = width;
    data[1] = height;
    for (int i = 0; i < width * height; ++i) {
        data[2 + i] = static_cast<long>(argb[i]);
    }
    XChangeProperty(display, window, atoms[NET_WM_ICON], XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<unsigned char *>(data), size);
    delete[] data;
    XFlush(display);
}

/**
X11_SetWindowMinimumSize: the hints of a resizable window, then a resize and a
move that make the window managers apply them.
*/
void
XlibVideoDriver::setWindowMinimumSize(VideoWindow &video) {
    if ((video.getWindowFlags() & VideoWindow::WINDOW_RESIZABLE) != 0) {
        int windowW, windowH;
        long userHints;
        XSizeHints *sizeHints = XAllocSizeHints();

        XGetWMNormalHints(display, window, sizeHints, &userHints);
        sizeHints->min_width = video.getMinWidth();
        sizeHints->min_height = video.getMinHeight();
        sizeHints->flags |= PMinSize;
        XSetWMNormalHints(display, window, sizeHints);
        XFree(sizeHints);

        video.getWindowSize(windowW, windowH);
        XResizeWindow(display, window, windowW, windowH);
        XMoveWindow(display, window, video.getX() - borderLeft, video.getY() - borderTop);
        XRaiseWindow(display, window);
    }
    XFlush(display);
}

/**
X11_SetWindowSize: resizes the window, and waits up to 100 ms to see whether
the window manager lets it change.
*/
void
XlibVideoDriver::setWindowSize(VideoWindow &video) {
    XWindowAttributes attributes;
    int windowW, windowH;

    video.getWindowSize(windowW, windowH);
    XSync(display, False);
    XGetWindowAttributes(display, window, &attributes);
    const int originalW = attributes.width;
    const int originalH = attributes.height;

    if ((video.getWindowFlags() & VideoWindow::WINDOW_RESIZABLE) == 0) {
        long userHints;
        XSizeHints *sizeHints = XAllocSizeHints();
        XGetWMNormalHints(display, window, sizeHints, &userHints);
        sizeHints->min_width = sizeHints->max_width = windowW;
        sizeHints->min_height = sizeHints->max_height = windowH;
        sizeHints->flags |= PMinSize | PMaxSize;
        XSetWMNormalHints(display, window, sizeHints);
        XFree(sizeHints);

        XResizeWindow(display, window, windowW, windowH);
        XMoveWindow(display, window, video.getX() - borderLeft, video.getY() - borderTop);
        XRaiseWindow(display, window);
    } else {
        XResizeWindow(display, window, windowW, windowH);
    }

    const unsigned int timeout = getTicks() + 100;
    for (;;) {
        XSync(display, False);
        XGetWindowAttributes(display, window, &attributes);
        if (attributes.width != originalW || attributes.height != originalH) {
            video.setWindowSizeValue(attributes.width, attributes.height);
            break;
        }
        if (attributes.width == windowW && attributes.height == windowH) {
            break;
        }
        if (ticksPassed(getTicks(), timeout)) {
            break;
        }
        java::Thread::sleep(10);
    }
}

/**
Maps the window and waits for it (X11_ShowWindow); without a window manager, takes the focus.
*/
void
XlibVideoDriver::showWindow(VideoWindow &video) {
    if (!isMapped()) {
        XEvent event;
        XMapRaised(display, window);
        XIfEvent(display, &event, isMapNotify, reinterpret_cast<XPointer>(&window));
        XFlush(display);
    }
    if (!netWm) {
        XSync(display, False);
        XSetInputFocus(display, window, RevertToNone, CurrentTime);
        XFlush(display);
    }
}

/**
X11_HideWindow.
*/
void
XlibVideoDriver::hideWindow(VideoWindow &video) {
    if (isMapped()) {
        XEvent event;
        const int index = video.getWindowDisplayIndex();
        XWithdrawWindow(display, window, video.getDisplay(index >= 0 ? index : 0).getScreen());
        XIfEvent(display, &event, isUnmapNotify, reinterpret_cast<XPointer>(&window));
        XFlush(display);
    }
}

bool
XlibVideoDriver::canMinimize() const {
    return true;
}

void
XlibVideoDriver::minimizeWindow(VideoWindow &video) {
    const int index = video.getWindowDisplayIndex();
    XIconifyWindow(display, window, video.getDisplay(index >= 0 ? index : 0).getScreen());
    XFlush(display);
}

/**
Full screen through the window manager, with a message of _NET_WM_STATE when
the window is mapped and the property when not (X11_SetWindowFullscreenViaWM);
by hand without a window manager or with SDL_VIDEO_X11_LEGACY_FULLSCREEN
(X11_SetWindowFullscreen).
*/
void
XlibVideoDriver::setWindowFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay, bool fullscreen) {
    const char *legacyEnv = getenv("SDL_VIDEO_X11_LEGACY_FULLSCREEN");
    const bool legacy = legacyEnv != nullptr ? atoi(legacyEnv) != 0 : !netWm;

    if (legacy) {
        if (fullscreen) {
            beginLegacyFullscreen(video, videoDisplay);
        } else {
            endLegacyFullscreen(video, videoDisplay);
        }
        return;
    }

    const int flags = video.getWindowFlags();
    const Window root = RootWindow(display, videoDisplay.getScreen());
    if (isMapped()) {
        if ((flags & VideoWindow::WINDOW_RESIZABLE) == 0) {
            // Compiz refuses fullscreen toggle if we're not resizable
            long hintFlags = 0;
            XSizeHints *sizeHints = XAllocSizeHints();
            XGetWMNormalHints(display, window, sizeHints, &hintFlags);
            if (fullscreen) {
                sizeHints->flags &= ~(PMinSize | PMaxSize);
            } else {
                sizeHints->flags |= PMinSize | PMaxSize;
                sizeHints->min_width = sizeHints->max_width = video.getWindowedWidth();
                sizeHints->min_height = sizeHints->max_height = video.getWindowedHeight();
            }
            XSetWMNormalHints(display, window, sizeHints);
            XFree(sizeHints);
        }

        XEvent event;
        memset(&event, 0, sizeof(event));
        event.xany.type = ClientMessage;
        event.xclient.message_type = atoms[NET_WM_STATE];
        event.xclient.format = 32;
        event.xclient.window = window;
        event.xclient.data.l[0] = fullscreen ? 1 : 0;
        event.xclient.data.l[1] = static_cast<long>(atoms[NET_WM_STATE_FULLSCREEN]);
        event.xclient.data.l[3] = 0L;
        XSendEvent(display, root, 0, SubstructureNotifyMask | SubstructureRedirectMask, &event);

        // Fullscreen windows sometimes end up being marked maximized by
        // window managers. Force it back to how we expect it to be.
        if (!fullscreen && (flags & VideoWindow::WINDOW_MAXIMIZED) == 0) {
            memset(&event, 0, sizeof(event));
            event.xany.type = ClientMessage;
            event.xclient.message_type = atoms[NET_WM_STATE];
            event.xclient.format = 32;
            event.xclient.window = window;
            event.xclient.data.l[0] = 0;
            event.xclient.data.l[1] = static_cast<long>(atoms[NET_WM_STATE_MAXIMIZED_VERT]);
            event.xclient.data.l[2] = static_cast<long>(atoms[NET_WM_STATE_MAXIMIZED_HORZ]);
            event.xclient.data.l[3] = 0L;
            XSendEvent(display, root, 0, SubstructureNotifyMask | SubstructureRedirectMask, &event);
        }
    } else {
        const int netFlags =
            fullscreen ? (flags | VideoWindow::WINDOW_FULLSCREEN) : (flags & ~VideoWindow::WINDOW_FULLSCREEN);
        XlibWindowState::setNetWMState(display, window, atoms, netFlags);
    }

    if (directColor) {
        if (fullscreen) {
            XInstallColormap(display, colormap);
        } else {
            XUninstallColormap(display, colormap);
        }
    }
    XFlush(display);
}

/**
X11_BeginWindowFullscreenLegacy: the window goes into a black window of the
size of the display, without the window manager.
*/
void
XlibVideoDriver::beginLegacyFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay) {
    if (fswindow != 0) {
        return;
    }

    const int screen = videoDisplay.getScreen();
    const Window root = RootWindow(display, screen);
    XWindowAttributes current;
    XGetWindowAttributes(display, window, &current);
    const bool defaultVisual = current.visual == DefaultVisual(display, screen);
    int rectX = videoDisplay.getX();
    int rectY = videoDisplay.getY();
    const int rectW = videoDisplay.getCurrentMode().getWidth();
    const int rectH = videoDisplay.getCurrentMode().getHeight();
    int windowW, windowH;
    video.getWindowSize(windowW, windowH);

    XSetWindowAttributes attributes;
    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = True;
    attributes.background_pixel = defaultVisual ? BlackPixel(display, screen) : 0;
    attributes.border_pixel = 0;
    attributes.colormap = colormap;
    fswindow = XCreateWindow(display, root, rectX, rectY, rectW, rectH, 0, current.depth, InputOutput, current.visual,
                             CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWColormap, &attributes);

    XEvent event;
    XSelectInput(display, fswindow, StructureNotifyMask);
    XSetWindowBackground(display, fswindow, 0);
    XInstallColormap(display, colormap);
    XClearWindow(display, fswindow);
    XMapRaised(display, fswindow);

    // Make sure the fswindow is in view by warping mouse to the corner
    XUngrabPointer(display, CurrentTime);
    XWarpPointer(display, None, root, 0, 0, 0, 0, rectX, rectY);

    // Wait to be mapped, filter Unmap event out if it arrives
    XIfEvent(display, &event, isMapNotify, reinterpret_cast<XPointer>(&fswindow));
    XCheckIfEvent(display, &event, isUnmapNotify, reinterpret_cast<XPointer>(&fswindow));

    XlibWindowState::setBordered(display, window, false);

    // Center actual window within our cover-the-screen window
    XReparentWindow(display, window, fswindow, (rectW - windowW) / 2, (rectH - windowH) / 2);

    // Move the mouse to the upper left to make sure it's on-screen, then
    // center it
    XWarpPointer(display, None, root, 0, 0, 0, 0, rectX, rectY);
    rectX += rectW / 2;
    rectY += rectH / 2;
    XWarpPointer(display, None, root, 0, 0, 0, 0, rectX, rectY);

    // Wait to be mapped, filter Unmap event out if it arrives
    XIfEvent(display, &event, isMapNotify, reinterpret_cast<XPointer>(&window));
    XCheckIfEvent(display, &event, isUnmapNotify, reinterpret_cast<XPointer>(&window));

    video.updateWindowGrab();
}

/**
X11_EndWindowFullscreenLegacy.
*/
void
XlibVideoDriver::endLegacyFullscreen(VideoWindow &video, const VideoDisplay &videoDisplay) {
    if (fswindow == 0) {
        return;
    }

    const int screen = videoDisplay.getScreen();
    const Window root = RootWindow(display, screen);
    Window oldFswindow = fswindow;
    XEvent event;

    fswindow = 0;
    video.updateWindowGrab();
    XReparentWindow(display, window, root, video.getX(), video.getY());
    XSync(display, False);
    XCheckIfEvent(display, &event, isMapNotify, reinterpret_cast<XPointer>(&window));
    XCheckIfEvent(display, &event, isUnmapNotify, reinterpret_cast<XPointer>(&window));

    XlibWindowState::setBordered(display, window, (video.getWindowFlags() & VideoWindow::WINDOW_BORDERLESS) == 0);

    XWithdrawWindow(display, oldFswindow, screen);
    XIfEvent(display, &event, isUnmapNotify, reinterpret_cast<XPointer>(&oldFswindow));
    XDestroyWindow(display, oldFswindow);
}

/**
X11_SetWindowKeyboardGrab.
*/
void
XlibVideoDriver::setKeyboardGrab(bool grabbed) {
    if (grabbed) {
        XGrabKeyboard(display, window, True, GrabModeAsync, GrabModeAsync, CurrentTime);
    } else {
        XUngrabKeyboard(display, CurrentTime);
    }
    XSync(display, False);
}

void
XlibVideoDriver::ungrabKeyboard() {
    setKeyboardGrab(false);
}

/**
The grab of the mouse in the window (X11_SetWindowMouseGrab, up to 100 tries),
always in the legacy full screen; then the keyboard is let go, as
SDL_UpdateWindowGrab does without SDL_WINDOW_KEYBOARD_GRABBED.
*/
void
XlibVideoDriver::setWindowGrab(VideoWindow &video, bool mouseGrabbed) {
    const bool oldstyleFullscreen = fswindow != 0;

    if (oldstyleFullscreen || mouseGrabbed) {
        // If the window is unmapped, XGrab calls return GrabNotViewable
        if ((video.getWindowFlags() & VideoWindow::WINDOW_HIDDEN) == 0) {
            if (!brokenPointerGrab) {
                const unsigned int mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask | FocusChangeMask;
                int result = 0;
                for (int attempts = 0; attempts < 100; attempts++) {
                    result = XGrabPointer(display, window, True, mask, GrabModeAsync, GrabModeAsync, window, None,
                                          CurrentTime);
                    if (result == GrabSuccess) {
                        break;
                    }
                    java::Thread::sleep(50);
                }
                if (result != GrabSuccess) {
                    // The X server refused to let us grab the mouse: don't try again
                    brokenPointerGrab = true;
                }
            }
            XRaiseWindow(display, window);
            if (oldstyleFullscreen) {
                setKeyboardGrab(true);
            }
            XSync(display, False);
        }
    } else {
        XUngrabPointer(display, CurrentTime);
        XSync(display, False);
    }
    setKeyboardGrab(false);
}

void
XlibVideoDriver::pumpEvents(VideoWindow &video) {
    events->pump(*this, video);
}

bool
XlibVideoDriver::canWait() const {
    return true;
}

/**
X11_WaitEventTimeout: handles the next event of the server, waiting for it on the connection up to timeout ms.
*/
int
XlibVideoDriver::waitEventTimeout(VideoWindow &video, int timeout) {
    XEvent event;

    memset(&event, 0, sizeof(event));
    XFlush(display);
    if (!XlibWindowEvents::pollEvent(display, event)) {
        if (timeout == 0) {
            return 0;
        }

        struct pollfd descriptor;
        descriptor.fd = ConnectionNumber(display);
        descriptor.events = POLLIN;
        descriptor.revents = 0;
        const int result = poll(&descriptor, 1, timeout);
        if (result > 0) {
            if (!XlibWindowEvents::pollEvent(display, event)) {
                // Someone may have beat us to reading the fd
                return 1;
            }
        } else if (result == 0) {
            return 0;
        } else {
            return errno == EINTR ? 1 : result;
        }
    }
    events->dispatch(*this, video, event);
    return 1;
}

/**
The cursor of the system, or an empty one (X11_ShowCursor).
*/
void
XlibVideoDriver::showCursor(VideoWindow &video, bool visible) {
    if (!visible && emptyCursor == 0) {
        char data[1] = {0};
        XColor color;
        memset(&color, 0, sizeof(color));
        Pixmap pixmap = XCreateBitmapFromData(display, DefaultRootWindow(display), data, 1, 1);
        if (pixmap != 0) {
            emptyCursor = XCreatePixmapCursor(display, pixmap, pixmap, &color, &color, 0, 0);
            XFreePixmap(display, pixmap);
        }
    }
    if (window != 0) {
        if (!visible && emptyCursor != 0) {
            XDefineCursor(display, window, emptyCursor);
        } else {
            XUndefineCursor(display, window);
        }
    }
    XFlush(display);
}

bool
XlibVideoDriver::canWarp() const {
    return true;
}

/**
X11_WarpMouse.
*/
void
XlibVideoDriver::warpMouse(VideoWindow &video, int x, int y) {
    XWarpPointer(display, None, window, 0, 0, 0, 0, x, y);
    XSync(display, False);
}

/**
The relative mode of XInput 2 (X11_SetRelativeMouseMode).
*/
bool
XlibVideoDriver::setRelativeMouseMode(bool enabled) {
    return xinput2Opcode >= 0;
}

unsigned long
XlibVideoDriver::getWindow() const {
    return window;
}

WindowSurface *
XlibVideoDriver::createSurface(VideoWindow &video) {
    return window != 0 ? new XcbWindowSurface(window) : nullptr;
}

/**
The driver of X11, or nullptr when the X server cannot be reached.
*/
VideoDriver *
NativeVideoDriver::create() {
    XlibVideoDriver *x11 = new XlibVideoDriver();
    if (x11->isConnected()) {
        return x11;
    }
    delete x11;
    return nullptr;
}

const char *
NativeVideoDriver::getName() {
    return "x11";
}

/**
The time of the last action of the user in the window, for the window manager (X11_UpdateUserTime).
*/
void
XlibVideoDriver::updateUserTime(unsigned long time) {
    if (time != CurrentTime && userTime != time) {
        XChangeProperty(display, window, atoms[NET_WM_USER_TIME], XA_CARDINAL, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char *>(&time), 1);
        userTime = time;
    }
}
