#include <sys/select.h>
#include <sys/time.h>
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibFramebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibInput.h"
#include "vsdk/toolkit/gui/xlib/XlibSystem.h"

// The longest time between the presses of a double click, and how far apart they may be.
static constexpr Time MULTIPLE_CLICK_TIME = 400;
static constexpr int MULTIPLE_CLICK_DISTANCE = 4;

XlibInput::XlibInput(XlibFramebuffer &target)
    : surface(target), deleteWindow(None), protocols(None), closed(false), warped(false), warpX(0), warpY(0),
      clickButton(0), clickTime(0), clickX(0), clickY(0), clicks(0) {
    if (surface.getDisplay()) {
        deleteWindow = XInternAtom(surface.getDisplay(), "WM_DELETE_WINDOW", False);
        protocols = XInternAtom(surface.getDisplay(), "WM_PROTOCOLS", False);
    }
}

bool
XlibInput::translate(XEvent &native, FramebufferEvent &event) {
    Display *display = surface.getDisplay();
    event = FramebufferEvent();
    switch (native.type) {
    case Expose:
        surface.expose(native.xexpose.x, native.xexpose.y, native.xexpose.width, native.xexpose.height);
        return false;
    case ConfigureNotify: {
        // Only the last of a burst of new sizes matters.
        XEvent later;
        while (XCheckTypedWindowEvent(display, surface.getWindow(), ConfigureNotify, &later)) {
            native = later;
        }
        if (!surface.resize(native.xconfigure.width, native.xconfigure.height)) {
            return false;
        }
        event.setType(FramebufferEvent::Type::Resized);
        return true;
    }
    case ClientMessage:
        if (native.xclient.message_type == protocols && (Atom)native.xclient.data.l[0] == deleteWindow) {
            closed = true;
        }
        return false;
    case KeyPress:
        event.setType(FramebufferEvent::Type::KeyPressed);
        event.setKey(XlibSystem::xlib2vsdkKeyEvent(native.xkey));
        return true;
    case KeyRelease:
        if (XlibSystem::isAutoRepeatRelease(native.xkey)) {
            return false;
        }
        event.setType(FramebufferEvent::Type::KeyReleased);
        event.setKey(XlibSystem::xlib2vsdkKeyEvent(native.xkey));
        return true;
    case ButtonPress:
    case ButtonRelease: {
        bool press = native.type == ButtonPress;
        if (XlibSystem::isWheelButton(native)) {
            // Releases and the horizontal wheel are ignored.
            event.setType(FramebufferEvent::Type::MouseWheel);
            event.setMouse(XlibSystem::xlib2vsdkWheelEvent(native));
            return press && event.getMouse().getClicks() != 0;
        }
        unsigned int button = native.xbutton.button;
        if (press) {
            int dx = native.xbutton.x - clickX;
            int dy = native.xbutton.y - clickY;
            bool again = button == clickButton && native.xbutton.time - clickTime <= MULTIPLE_CLICK_TIME &&
                         dx * dx + dy * dy <= MULTIPLE_CLICK_DISTANCE * MULTIPLE_CLICK_DISTANCE;
            clicks = again ? clicks + 1 : 1;
            clickButton = button;
            clickTime = native.xbutton.time;
            clickX = native.xbutton.x;
            clickY = native.xbutton.y;
        }
        event.setType(press ? FramebufferEvent::Type::MousePressed : FramebufferEvent::Type::MouseReleased);
        event.setMouse(XlibSystem::xlib2vsdkMouseEvent(native));
        event.getMouse().setClicks(button == clickButton && clicks > 0 ? clicks : 1);
        return true;
    }
    case MotionNotify: {
        XEvent later;
        while (XCheckTypedWindowEvent(display, surface.getWindow(), MotionNotify, &later)) {
            native = later;
        }
        if (warped) {
            warped = false;
            if (native.xmotion.x == warpX && native.xmotion.y == warpY) {
                return false;
            }
        }
        event.setType(FramebufferEvent::Type::MouseMoved);
        event.setMouse(XlibSystem::xlib2vsdkMouseEvent(native));
        return true;
    }
    case EnterNotify:
        event.setType(FramebufferEvent::Type::MouseMoved);
        event.setMouse(XlibSystem::xlib2vsdkMouseEvent(native));
        return true;
    default:
        return false;
    }
}

bool
XlibInput::waitEvent(FramebufferEvent &event) {
    Display *display = surface.getDisplay();
    while (display && !closed) {
        if (!XPending(display)) {
            surface.flush();
        }
        XEvent native;
        XNextEvent(display, &native);
        if (translate(native, event)) {
            return true;
        }
    }
    return false;
}

bool
XlibInput::hasPendingEvent() {
    Display *display = surface.getDisplay();
    return display && !closed && XPending(display) > 0;
}

bool
XlibInput::waitEventWithTimeout(FramebufferEvent &event, int timeoutMilliseconds) {
    Display *display = surface.getDisplay();
    while (display && !closed) {
        if (!XPending(display)) {
            surface.flush();
            int connection = ConnectionNumber(display);
            fd_set in;
            FD_ZERO(&in);
            FD_SET(connection, &in);
            timeval timeout;
            timeout.tv_sec = timeoutMilliseconds / 1000;
            timeout.tv_usec = (timeoutMilliseconds % 1000) * 1000;
            if (select(connection + 1, &in, nullptr, nullptr, &timeout) <= 0 || !XPending(display)) {
                event = FramebufferEvent();
                return true;
            }
        }
        XEvent native;
        XNextEvent(display, &native);
        if (translate(native, event)) {
            return true;
        }
    }
    return false;
}

bool
XlibInput::warpPointer(int x, int y) {
    Display *display = surface.getDisplay();
    if (!display) {
        return false;
    }
    XWarpPointer(display, None, surface.getWindow(), 0, 0, 0, 0, x, y);
    warped = true;
    warpX = x;
    warpY = y;
    return true;
}
