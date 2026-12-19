#include <cstdlib>
#include <cstring>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XInput2.h>

#include "java/lang/String.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/gui/xlib/XlibKeyboard.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/WindowEvent.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowEvents.h"
#include "vsdk/toolkit/gui/window/xlib/XlibVideoDriver.h"

/**
The screen saver is held off unless SDL_VIDEO_ALLOW_SCREENSAVER is set, as
SDL_VideoInit does with SDL_DisableScreenSaver.
*/
XlibWindowEvents::XlibWindowEvents()
    : pendingFocus(PENDING_FOCUS_NONE), pendingFocusTime(0), lastFocusEventTime(0), lastConfigureX(0),
      lastConfigureY(0), lastConfigureW(0), lastConfigureH(0), suspendScreensaver(true), screensaverActivity(0),
      rawPreviousTime(0), rawPreviousX(0.0), rawPreviousY(0.0), repeatKeycode(0), repeatTime(0), repeatFound(false) {
    const char *allow = getenv("SDL_VIDEO_ALLOW_SCREENSAVER");
    if (allow != nullptr && *allow != '\0') {
        suspendScreensaver = *allow == '0' || java::String(allow).equalsIgnoreCase("false");
    }
}

/**
The state of a new window (SetupWindowData).
*/
void
XlibWindowEvents::reset() {
    pendingFocus = PENDING_FOCUS_NONE;
    pendingFocusTime = 0;
    lastFocusEventTime = 0;
    lastConfigureX = 0;
    lastConfigureY = 0;
    lastConfigureW = 0;
    lastConfigureH = 0;
}

int
XlibWindowEvents::isAnyEvent(_XDisplay *display, _XEvent *event, char *argument) {
    return True;
}

/**
Takes the next event that the connection has read, without reading more (X11_PollEvent).
*/
bool
XlibWindowEvents::pollEvent(_XDisplay *display, _XEvent &event) {
    return XCheckIfEvent(display, &event, isAnyEvent, nullptr) != 0;
}

/**
X11_KeyRepeatCheckIfEvent: a press of the same key within 2 ms; no event is taken.
*/
int
XlibWindowEvents::isKeyRepeat(_XDisplay *display, _XEvent *event, char *argument) {
    XlibWindowEvents *self = reinterpret_cast<XlibWindowEvents *>(argument);

    if (event->type == KeyPress && event->xkey.keycode == self->repeatKeycode &&
        event->xkey.time - self->repeatTime < 2) {
        self->repeatFound = true;
    }
    return False;
}

/**
The release of the key comes with a press, so it is a repeat (X11_KeyRepeat).
*/
bool
XlibWindowEvents::isRepeatedKey(_XDisplay *display, const _XEvent &event) {
    XEvent dummy;

    repeatKeycode = event.xkey.keycode;
    repeatTime = event.xkey.time;
    repeatFound = false;
    if (XPending(display) != 0) {
        XCheckIfEvent(display, &dummy, isKeyRepeat, reinterpret_cast<XPointer>(this));
    }
    return repeatFound;
}

int
XlibWindowEvents::isReparentOfUnmap(_XDisplay *display, _XEvent *event, char *argument) {
    const XUnmapEvent *unmap = reinterpret_cast<const XUnmapEvent *>(argument);

    return event->type == ReparentNotify && event->xreparent.window == unmap->window &&
           event->xreparent.serial == unmap->serial;
}

int
XlibWindowEvents::isMapOfUnmap(_XDisplay *display, _XEvent *event, char *argument) {
    const XUnmapEvent *unmap = reinterpret_cast<const XUnmapEvent *>(argument);

    return event->type == MapNotify && event->xmap.window == unmap->window && event->xmap.serial == unmap->serial;
}

/**
The keys that went down or up while the window did not have the keyboard (X11_ReconcileKeyboardState).
*/
void
XlibWindowEvents::sendPressedKeys(const XlibVideoDriver &driver, VideoWindow &video) {
    bool pressed[XlibKeyboard::KEYS];

    driver.getKeyboard().readPressedKeys(pressed);
    for (int key = 0; key < XlibKeyboard::KEYS; ++key) {
        if (pressed[key] != video.isKeyPressed(key)) {
            video.sendKeyboardKey(pressed[key], key);
        }
    }
}

/**
X11_DispatchFocusIn.
*/
void
XlibWindowEvents::dispatchFocusIn(XlibVideoDriver &driver, VideoWindow &video) {
    video.setKeyboardFocus(true);
    sendPressedKeys(driver, video);
    if (driver.getInputContext() != nullptr) {
        XSetICFocus(driver.getInputContext());
    }
}

/**
X11_DispatchFocusOut.
*/
void
XlibWindowEvents::dispatchFocusOut(XlibVideoDriver &driver, VideoWindow &video) {
    if (video.hasKeyboardFocus()) {
        video.setKeyboardFocus(false);
    }
    if (driver.getInputContext() != nullptr) {
        XUnsetICFocus(driver.getInputContext());
    }
}

/**
X11_DispatchMapNotify.
*/
void
XlibWindowEvents::dispatchMapNotify(VideoWindow &video) {
    video.sendWindowEvent(WindowEvent::WINDOW_RESTORED, 0, 0);
    video.sendWindowEvent(WindowEvent::WINDOW_SHOWN, 0, 0);
    if ((video.getWindowFlags() & VideoWindow::WINDOW_HIDDEN) == 0 &&
        (video.getWindowFlags() & VideoWindow::WINDOW_INPUT_FOCUS) != 0) {
        video.updateWindowGrab();
    }
}

/**
X11_DispatchUnmapNotify.
*/
void
XlibWindowEvents::dispatchUnmapNotify(VideoWindow &video) {
    video.sendWindowEvent(WindowEvent::WINDOW_HIDDEN, 0, 0);
    video.sendWindowEvent(WindowEvent::WINDOW_MINIMIZED, 0, 0);
}

/**
The raw motion of the mouse in the relative mode, without the duplicates
(X11_HandleXinput2Event); the valuators are cut to whole numbers, as SDL does.
*/
void
XlibWindowEvents::handleXinput2(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    XGenericEventCookie *cookie = &event.xcookie;

    if (!XGetEventData(driver.getDisplay(), cookie)) {
        return;
    }
    if (cookie->extension == driver.getXinput2Opcode() && cookie->evtype == XI_RawMotion && video.isRelativeMode() &&
        !video.isRelativeModeWarp()) {
        const XIRawEvent *raw = reinterpret_cast<const XIRawEvent *>(cookie->data);
        double coordinates[2] = {0.0, 0.0};
        const double *values = raw->raw_values;
        int top = raw->valuators.mask_len * 8;
        if (top > MAX_AXIS) {
            top = MAX_AXIS;
        }
        for (int i = 0, z = 0; i < top && z < 2; i++, z++) {
            if (XIMaskIsSet(raw->valuators.mask, i)) {
                coordinates[z] = static_cast<int>(*values);
                values++;
            }
        }

        if (!(raw->time == rawPreviousTime && coordinates[0] == rawPreviousX && coordinates[1] == rawPreviousY)) {
            video.sendMouseMotion(true, static_cast<int>(coordinates[0]), static_cast<int>(coordinates[1]));
            rawPreviousX = coordinates[0];
            rawPreviousY = coordinates[1];
            rawPreviousTime = raw->time;
        }
    }
    XFreeEventData(driver.getDisplay(), cookie);
}

/**
The events without the window: the keys, the keyboard map and its layout.
*/
void
XlibWindowEvents::dispatchWithoutWindow(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    const XkbEvent *xkbEvent = reinterpret_cast<const XkbEvent *>(&event);

    if (event.type == KeymapNotify) {
        if (video.hasKeyboardFocus()) {
            sendPressedKeys(driver, video);
        }
    } else if (event.type == MappingNotify ||
               (event.type == driver.getKeyboard().getXkbEventType() && xkbEvent->any.xkb_type == XkbStateNotify &&
                (xkbEvent->state.changed & XkbGroupStateMask) != 0)) {
        // Has the keyboard layout changed?
        if (event.type == MappingNotify &&
            (event.xmapping.request == MappingKeyboard || event.xmapping.request == MappingModifier)) {
            XRefreshKeyboardMapping(&event.xmapping);
        }
        driver.getKeyboard().updateLayout();
    }
}

/**
FocusIn and FocusOut: held back for a while after a change of mode.
*/
void
XlibWindowEvents::handleFocus(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event, bool in) {
    // Someone is handling a global hotkey, or a child has the focus
    if (event.xfocus.mode == NotifyGrab || event.xfocus.mode == NotifyUngrab || event.xfocus.detail == NotifyInferior ||
        event.xfocus.detail == NotifyPointer) {
        return;
    }
    if (driver.getLastModeChangeDeadline() == 0) {
        pendingFocus = PENDING_FOCUS_NONE;
        pendingFocusTime = 0;
        if (in) {
            dispatchFocusIn(driver, video);
        } else {
            dispatchFocusOut(driver, video);
        }
    } else {
        pendingFocus = in ? PENDING_FOCUS_IN : PENDING_FOCUS_OUT;
        pendingFocusTime = XlibVideoDriver::getTicks() + XlibVideoDriver::PENDING_FOCUS_TIME;
    }
    if (in) {
        lastFocusEventTime = XlibVideoDriver::getTicks();
    }
}

/**
A key goes down, with its text from the input method.
*/
void
XlibWindowEvents::handleKeyPress(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    KeySym keysym = NoSymbol;
    char text[WindowEvent::TEXT_SIZE];
    Status status = 0;

    memset(text, 0, sizeof(text));
    if (driver.getInputContext() != nullptr) {
        Xutf8LookupString(driver.getInputContext(), &event.xkey, text, sizeof(text), &keysym, &status);
    } else {
        XLookupString(&event.xkey, text, sizeof(text), &keysym, nullptr);
    }
    video.sendKeyboardKey(true, driver.getKeyboard().getKey(event.xkey.keycode));
    if (text[0] != '\0') {
        video.sendKeyboardText(text);
    }
    driver.updateUserTime(event.xkey.time);
}

/**
The window moved or changed its size: real events are relative to the parent, synthetic events are absolute.
*/
void
XlibWindowEvents::handleConfigure(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    if (!event.xconfigure.send_event) {
        unsigned int childCount;
        Window child, root, parent;
        Window *children = nullptr;

        XQueryTree(driver.getDisplay(), event.xconfigure.window, &root, &parent, &children, &childCount);
        if (children != nullptr) {
            XFree(children);
        }
        XTranslateCoordinates(event.xconfigure.display, parent, DefaultRootWindow(event.xconfigure.display),
                              event.xconfigure.x, event.xconfigure.y, &event.xconfigure.x, &event.xconfigure.y, &child);
    }
    if (event.xconfigure.x != lastConfigureX || event.xconfigure.y != lastConfigureY) {
        video.sendWindowEvent(WindowEvent::WINDOW_MOVED, event.xconfigure.x, event.xconfigure.y);
    }
    if (event.xconfigure.width != lastConfigureW || event.xconfigure.height != lastConfigureH) {
        video.sendWindowEvent(WindowEvent::WINDOW_RESIZED, event.xconfigure.width, event.xconfigure.height);
    }
    lastConfigureX = event.xconfigure.x;
    lastConfigureY = event.xconfigure.y;
    lastConfigureW = event.xconfigure.width;
    lastConfigureH = event.xconfigure.height;
}

/**
The messages of the window manager: the ping, the close and the focus.
*/
void
XlibWindowEvents::handleClientMessage(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    if (event.xclient.message_type != driver.getAtom(XlibVideoDriver::WM_PROTOCOLS) || event.xclient.format != 32) {
        return;
    }

    const unsigned long protocol = static_cast<unsigned long>(event.xclient.data.l[0]);
    if (protocol == driver.getAtom(XlibVideoDriver::NET_WM_PING)) {
        const Window root = DefaultRootWindow(driver.getDisplay());
        event.xclient.window = root;
        XSendEvent(driver.getDisplay(), root, False, SubstructureRedirectMask | SubstructureNotifyMask, &event);
    } else if (protocol == driver.getAtom(XlibVideoDriver::WM_DELETE_WINDOW)) {
        video.sendWindowEvent(WindowEvent::WINDOW_CLOSE, 0, 0);
    } else if (protocol == driver.getAtom(XlibVideoDriver::WM_TAKE_FOCUS)) {
        video.sendWindowEvent(WindowEvent::WINDOW_TAKE_FOCUS, 0, 0);
    }
}

/**
A button of the mouse: the buttons 4 to 7 are the wheels (only their presses
count), the ones over 7 are X1, X2...; the click that gives the focus is
ignored.
*/
void
XlibWindowEvents::handleButton(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event, bool pressed) {
    int button = static_cast<int>(event.xbutton.button);

    if (button >= 4 && button <= 7) {
        if (pressed) {
            const float xticks = button == 6 ? 1.0f : (button == 7 ? -1.0f : 0.0f);
            const float yticks = button == 4 ? 1.0f : (button == 5 ? -1.0f : 0.0f);
            video.sendMouseWheel(-xticks, yticks);
            driver.updateUserTime(event.xbutton.time);
        }
        return;
    }
    if (button > 7) {
        button -= 8 - WindowEvent::BUTTON_X1;
    }
    if (!pressed) {
        video.sendMouseButton(false, button);
        return;
    }

    bool ignoreClick = false;
    if (lastFocusEventTime != 0) {
        if (!XlibVideoDriver::ticksPassed(XlibVideoDriver::getTicks(), lastFocusEventTime + FOCUS_CLICK_TIMEOUT)) {
            ignoreClick = true;
        }
        lastFocusEventTime = 0;
    }
    if (!ignoreClick) {
        video.sendMouseButton(true, button);
    }
    driver.updateUserTime(event.xbutton.time);
}

/**
The changes of the properties of the window: its state set by the window
manager, the keyboard layout of Ubuntu and the borders of the frame.
*/
void
XlibWindowEvents::handleProperty(XlibVideoDriver &driver, VideoWindow &video, const _XEvent &event) {
    driver.initUserTime(event.xproperty.time);
    if (event.xproperty.atom == driver.getAtom(XlibVideoDriver::NET_WM_STATE)) {
        // Compositing window managers can alter visibility of windows without
        // ever mapping / unmapping them
        const int flags = driver.getNetWMState(event.xproperty.window);
        const int changed = flags ^ video.getWindowFlags();

        if ((changed & VideoWindow::WINDOW_HIDDEN) != 0 || (changed & VideoWindow::WINDOW_FULLSCREEN) != 0) {
            if ((flags & VideoWindow::WINDOW_HIDDEN) != 0) {
                dispatchUnmapNotify(video);
            } else {
                dispatchMapNotify(video);
            }
        }
        if ((changed & VideoWindow::WINDOW_MAXIMIZED) != 0) {
            video.sendWindowEvent((flags & VideoWindow::WINDOW_MAXIMIZED) != 0 ? WindowEvent::WINDOW_MAXIMIZED
                                                                               : WindowEvent::WINDOW_RESTORED,
                                  0, 0);
        }
    } else if (event.xproperty.atom == driver.getAtom(XlibVideoDriver::XKLAVIER_STATE)) {
        driver.getKeyboard().updateLayout();
    } else if (event.xproperty.atom == driver.getAtom(XlibVideoDriver::NET_FRAME_EXTENTS)) {
        Atom type;
        int format;
        unsigned long items, bytesAfter;
        unsigned char *property = nullptr;
        if (XGetWindowProperty(driver.getDisplay(), driver.getWindow(),
                               driver.getAtom(XlibVideoDriver::NET_FRAME_EXTENTS), 0, 16, 0, XA_CARDINAL, &type,
                               &format, &items, &bytesAfter, &property) == Success) {
            if (type != None && items == 4) {
                const long *borders = reinterpret_cast<const long *>(property);
                driver.setFrameBorders(static_cast<int>(borders[0]), static_cast<int>(borders[2]));
            }
            XFree(property);
        }
    }
}

/**
Handles an event of the server (X11_DispatchEvent).
*/
void
XlibWindowEvents::dispatch(XlibVideoDriver &driver, VideoWindow &video, _XEvent &event) {
    // The input method takes its events; the dead keys only go on with the
    // input methods of DBus
    if (XFilterEvent(&event, None) == True) {
        return;
    }
    if (event.type == GenericEvent) {
        handleXinput2(driver, video, event);
        return;
    }
    if (driver.getWindow() == 0 || event.xany.window != driver.getWindow()) {
        dispatchWithoutWindow(driver, video, event);
        return;
    }

    switch (event.type) {
    case EnterNotify:
        video.setMouseFocus(true);
        video.setLastMousePosition(event.xcrossing.x, event.xcrossing.y);
        if (!video.isRelativeMode()) {
            video.sendMouseMotion(false, event.xcrossing.x, event.xcrossing.y);
        }
        // We ungrab in LeaveNotify, so we may need to grab again here
        video.updateWindowGrab();
        break;
    case LeaveNotify:
        if (!video.isRelativeMode()) {
            video.sendMouseMotion(false, event.xcrossing.x, event.xcrossing.y);
        }
        if (event.xcrossing.mode != NotifyGrab && event.xcrossing.mode != NotifyUngrab &&
            event.xcrossing.detail != NotifyInferior) {
            // Ungrab the keyboard for the window decorations of Mutter
            if ((video.getWindowFlags() & VideoWindow::WINDOW_FULLSCREEN) == 0) {
                driver.ungrabKeyboard();
            }
            video.setMouseFocus(false);
        }
        break;
    case FocusIn:
        handleFocus(driver, video, event, true);
        break;
    case FocusOut:
        handleFocus(driver, video, event, false);
        break;
    case KeyPress:
        handleKeyPress(driver, video, event);
        break;
    case KeyRelease:
        // A repeated key down comes, so the key up is ignored
        if (!isRepeatedKey(driver.getDisplay(), event)) {
            video.sendKeyboardKey(false, driver.getKeyboard().getKey(event.xkey.keycode));
        }
        break;
    case UnmapNotify: {
        XEvent next;
        if (XCheckIfEvent(driver.getDisplay(), &next, isReparentOfUnmap, reinterpret_cast<XPointer>(&event.xunmap))) {
            XCheckIfEvent(driver.getDisplay(), &next, isMapOfUnmap, reinterpret_cast<XPointer>(&event.xunmap));
        } else {
            dispatchUnmapNotify(video);
        }
        break;
    }
    case MapNotify:
        dispatchMapNotify(video);
        break;
    case ConfigureNotify:
        handleConfigure(driver, video, event);
        break;
    case ClientMessage:
        handleClientMessage(driver, video, event);
        break;
    case Expose:
        video.sendWindowEvent(WindowEvent::WINDOW_EXPOSED, 0, 0);
        break;
    case MotionNotify:
        if (!video.isRelativeMode() || video.isRelativeModeWarp()) {
            video.sendMouseMotion(false, event.xmotion.x, event.xmotion.y);
        }
        break;
    case ButtonPress:
        handleButton(driver, video, event, true);
        break;
    case ButtonRelease:
        handleButton(driver, video, event, false);
        break;
    case PropertyNotify:
        handleProperty(driver, video, event);
        break;
    default:
        break;
    }
}

/**
X11_HandleFocusChanges: the focus that was held back after a change of mode.
*/
void
XlibWindowEvents::handleFocusChanges(XlibVideoDriver &driver, VideoWindow &video) {
    if (pendingFocus != PENDING_FOCUS_NONE && driver.getWindow() != 0 &&
        XlibVideoDriver::ticksPassed(XlibVideoDriver::getTicks(), pendingFocusTime)) {
        if (pendingFocus == PENDING_FOCUS_IN) {
            dispatchFocusIn(driver, video);
        } else {
            dispatchFocusOut(driver, video);
        }
        pendingFocus = PENDING_FOCUS_NONE;
    }
}

/**
Handles the events that the server has sent (X11_PumpEvents).
*/
void
XlibWindowEvents::pump(XlibVideoDriver &driver, VideoWindow &video) {
    XEvent event;

    if (driver.getLastModeChangeDeadline() != 0 &&
        XlibVideoDriver::ticksPassed(XlibVideoDriver::getTicks(), driver.getLastModeChangeDeadline())) {
        // assume we're done
        driver.setLastModeChangeDeadline(0);
    }

    // Update activity every 30 seconds to prevent screensaver
    if (suspendScreensaver) {
        const unsigned int now = XlibVideoDriver::getTicks();
        if (screensaverActivity == 0 || XlibVideoDriver::ticksPassed(now, screensaverActivity + SCREENSAVER_INTERVAL)) {
            XResetScreenSaver(driver.getDisplay());
            screensaverActivity = now;
        }
    }

    memset(&event, 0, sizeof(event));
    while (pollEvent(driver.getDisplay(), event)) {
        dispatch(driver, video, event);
    }
    handleFocusChanges(driver, video);
}
