#include <CoreGraphics/CoreGraphics.h>

#include "vsdk/toolkit/gui/cocoa/CocoaKeyboard.h"
#include "vsdk/toolkit/gui/cocoa/CocoaSystem.h"
#include "vsdk/toolkit/gui/cocoa/CocoaSystemShortcuts.h"
#include "vsdk/toolkit/gui/window/cocoa/CocoaVideoDriver.h"
#include "vsdk/toolkit/gui/window/NativeVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/cocoa/CocoaWindowSurface.h"

CocoaVideoDriver::CocoaVideoDriver()
    : bridge(), cursorHidden(false), relativeMouse(false), systemShortcuts(true), pendingMotionX(0.0),
      pendingMotionY(0.0)
{
}

CocoaVideoDriver::~CocoaVideoDriver()
{
    setSystemShortcuts(true);
    if (relativeMouse)
    {
        CGAssociateMouseAndMouseCursorPosition(true);
    }
    if (cursorHidden)
    {
        CGDisplayShowCursor(kCGDirectMainDisplay);
    }
}

int CocoaVideoDriver::styleOf(int flags)
{
    int style = 0;
    if ((flags & VideoWindow::WINDOW_BORDERLESS) != 0)
    {
        style |= CocoaWindowBridge::STYLE_BORDERLESS;
    }
    if ((flags & VideoWindow::WINDOW_RESIZABLE) != 0)
    {
        style |= CocoaWindowBridge::STYLE_RESIZABLE;
    }
    return style;
}

/**
The application and the displays (Cocoa_VideoInit).
*/
bool CocoaVideoDriver::init(VideoWindow &video)
{
    CocoaWindowBridge::initApplication();
    const int screens = CocoaWindowBridge::getScreenCount();
    for (int i = 0; i < screens; i++)
    {
        int x, y, w, h, refreshRate;
        CocoaWindowBridge::getScreenFrame(i, x, y, w, h, refreshRate);
        video.addDisplay(VideoDisplay(x, y, DisplayMode(w, h, refreshRate, 0), i, 0));
    }
    return video.getDisplayCount() > 0;
}

/**
Only the mode of the desktop: the driver does not change the modes of the displays.
*/
void CocoaVideoDriver::readDisplayModes(VideoDisplay &display)
{
    display.addMode(display.getDesktopMode());
}

bool CocoaVideoDriver::canSetDisplayMode() const
{
    return false;
}

bool CocoaVideoDriver::setDisplayMode(VideoDisplay &display, const DisplayMode &mode)
{
    return false;
}

/**
Cocoa_CreateWindow: the window, hidden, and its place and size as Cocoa made them.
*/
bool CocoaVideoDriver::createWindow(VideoWindow &video)
{
    int w, h;
    video.getWindowSize(w, h);
    if (!bridge.create(video.getX(), video.getY(), w, h, styleOf(video.getWindowFlags())))
    {
        return false;
    }
    int x, y;
    bridge.getContentRect(x, y, w, h);
    video.setWindowRect(x, y, w, h);
    return true;
}

void CocoaVideoDriver::destroyWindow(VideoWindow &video)
{
    setSystemShortcuts(true);
    bridge.destroy();
}

void CocoaVideoDriver::setWindowTitle(VideoWindow &video, const char *title)
{
    bridge.setTitle(title);
}

void CocoaVideoDriver::setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height)
{
    bridge.setIcon(argb, width, height);
}

void CocoaVideoDriver::setWindowMinimumSize(VideoWindow &video)
{
    bridge.setMinimumSize(video.getMinWidth(), video.getMinHeight());
}

/**
Cocoa_SetWindowSize: the new size with the same top left corner.
*/
void CocoaVideoDriver::setWindowSize(VideoWindow &video)
{
    int w, h;
    video.getWindowSize(w, h);
    bridge.setContentRect(video.getX(), video.getY(), w, h);
}

void CocoaVideoDriver::showWindow(VideoWindow &video)
{
    bridge.show();
}

void CocoaVideoDriver::hideWindow(VideoWindow &video)
{
    bridge.hide();
}

bool CocoaVideoDriver::canMinimize() const
{
    return true;
}

void CocoaVideoDriver::minimizeWindow(VideoWindow &video)
{
    bridge.minimize();
}

/**
The desktop full screen of SDL without the spaces of macOS (Cocoa_SetWindowFullscreen), and back to a window of the
windowed size in the middle of the screen.
*/
void CocoaVideoDriver::setWindowFullscreen(VideoWindow &video, const VideoDisplay &display, bool fullscreen)
{
    if (fullscreen)
    {
        bridge.enterFullscreen(display.getScreen());
    }
    else
    {
        bridge.leaveFullscreen(styleOf(video.getWindowFlags() & ~VideoWindow::WINDOW_FULLSCREEN_DESKTOP));
        int x, y, w, h;
        CocoaWindowBridge::getScreenVisibleFrame(display.getScreen(), x, y, w, h);
        const int windowW = video.getWindowedWidth();
        const int windowH = video.getWindowedHeight();
        bridge.setContentRect(x + (w - windowW) / 2, y + (h - windowH) / 2, windowW, windowH);
    }
    windowChanged(video);
}

/**
Nothing: the relative mode holds the mouse in the window by itself (Cocoa_SetWindowMouseGrab does the same).
*/
void CocoaVideoDriver::setWindowGrab(VideoWindow &video, bool mouseGrabbed)
{
}

void CocoaVideoDriver::pumpEvents(VideoWindow &video)
{
    CocoaEvent event;
    for (int status = bridge.poll(0, event); status != CocoaWindowBridge::NO_EVENT; status = bridge.poll(0, event))
    {
        if (status == CocoaWindowBridge::EVENT)
        {
            handleEvent(video, event);
        }
    }
}

bool CocoaVideoDriver::canWait() const
{
    return true;
}

int CocoaVideoDriver::waitEventTimeout(VideoWindow &video, int timeout)
{
    CocoaEvent event;
    const int status = bridge.poll(timeout, event);
    if (status == CocoaWindowBridge::NO_EVENT)
    {
        return 0;
    }
    if (status == CocoaWindowBridge::EVENT)
    {
        handleEvent(video, event);
    }
    return 1;
}

/**
The place and the size of the content of the window, read again after the window changed.
*/
void CocoaVideoDriver::windowChanged(VideoWindow &video)
{
    if (!bridge.isCreated())
    {
        return;
    }
    int x, y, w, h, currentW, currentH;
    bridge.getContentRect(x, y, w, h);
    video.getWindowSize(currentW, currentH);
    if (x != video.getX() || y != video.getY())
    {
        video.sendWindowEvent(WindowEvent::WINDOW_MOVED, x, y);
    }
    if (w != currentW || h != currentH)
    {
        video.sendWindowEvent(WindowEvent::WINDOW_RESIZED, w, h);
    }
}

void CocoaVideoDriver::setSystemShortcuts(bool enabled)
{
    if (enabled != systemShortcuts)
    {
        CocoaSystemShortcuts::setEnabled(enabled);
        systemShortcuts = enabled;
    }
}

void CocoaVideoDriver::handleEvent(VideoWindow &video, const CocoaEvent &event)
{
    switch (event.getType())
    {
        case CocoaEvent::KEY_DOWN:
            if ((event.getFlags() & CocoaEvent::FLAG_COMMAND) != 0 && event.getKeyCode() == KEY_CODE_Q)
            {
                video.sendWindowEvent(WindowEvent::WINDOW_CLOSE, 0, 0);
                return;
            }
            handleKey(video, event, true);
            break;
        case CocoaEvent::KEY_UP:
            handleKey(video, event, false);
            break;
        case CocoaEvent::MODIFIERS:
            setSystemShortcuts(!video.hasKeyboardFocus() || (event.getFlags() & CocoaEvent::FLAG_COMMAND) != 0);
            handleModifiers(video, event);
            break;
        case CocoaEvent::MOUSE_MOVED:
            handleMouseMotion(video, event);
            break;
        case CocoaEvent::MOUSE_DOWN:
            handleMouseButton(video, event, true);
            break;
        case CocoaEvent::MOUSE_UP:
            handleMouseButton(video, event, false);
            break;
        case CocoaEvent::WHEEL:
            handleWheel(video, event);
            break;
        case CocoaEvent::WINDOW_CHANGED:
            windowChanged(video);
            break;
        case CocoaEvent::FOCUS_GAINED:
            video.setKeyboardFocus(true);
            setSystemShortcuts((event.getFlags() & CocoaEvent::FLAG_COMMAND) != 0);
            if (event.isInside())
            {
                video.setMouseFocus(true);
            }
            break;
        case CocoaEvent::FOCUS_LOST:
            setSystemShortcuts(true);
            if (video.hasKeyboardFocus())
            {
                video.setKeyboardFocus(false);
            }
            if (video.hasMouseFocus() && !video.isRelativeMode())
            {
                video.setMouseFocus(false);
            }
            break;
        case CocoaEvent::CLOSE:
            video.sendWindowEvent(WindowEvent::WINDOW_CLOSE, 0, 0);
            break;
        case CocoaEvent::MINIMIZED:
            video.sendWindowEvent(WindowEvent::WINDOW_MINIMIZED, 0, 0);
            break;
        case CocoaEvent::RESTORED:
            video.sendWindowEvent(WindowEvent::WINDOW_RESTORED, 0, 0);
            break;
        case CocoaEvent::MOUSE_ENTERED:
            video.setMouseFocus(true);
            break;
        case CocoaEvent::MOUSE_EXITED:
            if (!video.isRelativeMode())
            {
                video.setMouseFocus(false);
            }
            break;
        default:
            break;
    }
}

/**
A key goes down or up, with the text that it types while the text input is on (Cocoa_HandleKeyEvent).  The keys that
repeat come again as keys that go down, as on X11.
*/
void CocoaVideoDriver::handleKey(VideoWindow &video, const CocoaEvent &event, bool pressed)
{
    if (!event.isInWindow())
    {
        return;
    }
    video.sendKeyboardKey(pressed, CocoaKeyboard::getKey(event.getKeyCode()));
    if (video.isTextInputActive() && CocoaSystem::isText(event))
    {
        video.sendKeyboardText(event.getText().c_str());
    }
}

/**
A modifier key went down or up (HandleModifiers of SDL).  Caps Lock goes down and up at once each time its light
changes.
*/
void CocoaVideoDriver::handleModifiers(VideoWindow &video, const CocoaEvent &event)
{
    const int key = CocoaKeyboard::getKey(event.getKeyCode());
    if (key == KeyEvent::KEY_CAPSLOCK)
    {
        video.sendKeyboardKey(true, key);
        video.sendKeyboardKey(false, key);
        return;
    }
    const bool pressed = CocoaSystem::isKeyPressed(event);
    if (CocoaSystem::getSideFlag(key) != 0 && pressed != video.isKeyPressed(key))
    {
        video.sendKeyboardKey(pressed, key);
    }
}

/**
The mouse moved: the deltas of the event in the relative mode (the fractions of a pixel are kept for the next
motion), else the place in the view.
*/
void CocoaVideoDriver::handleMouseMotion(VideoWindow &video, const CocoaEvent &event)
{
    if (video.isRelativeMode() && !video.isRelativeModeWarp())
    {
        if (!video.hasKeyboardFocus())
        {
            return;
        }
        pendingMotionX += event.getDeltaX();
        pendingMotionY += event.getDeltaY();
        const int motionX = static_cast<int>(pendingMotionX);
        const int motionY = static_cast<int>(pendingMotionY);
        pendingMotionX -= motionX;
        pendingMotionY -= motionY;
        if (motionX != 0 || motionY != 0)
        {
            video.sendMouseMotion(true, motionX, motionY);
        }
        return;
    }
    if (event.isInWindow())
    {
        video.sendMouseMotion(false, static_cast<int>(event.getX()), static_cast<int>(event.getY()));
    }
}

/**
A button of the mouse in the view.  The presses on the title bar are only for AppKit.
*/
void CocoaVideoDriver::handleMouseButton(VideoWindow &video, const CocoaEvent &event, bool pressed)
{
    if (!event.isInWindow() || (pressed && !event.isInside() && !video.isRelativeMode()))
    {
        return;
    }
    // The numbers of the buttons of WindowEvent are the ones of MouseEvent
    video.sendMouseButton(pressed, CocoaSystem::cocoa2vsdkMouseEvent(event).getButton());
}

/**
The wheel, in whole steps (Cocoa_HandleMouseWheel).
*/
void CocoaVideoDriver::handleWheel(VideoWindow &video, const CocoaEvent &event)
{
    if (!event.isInWindow())
    {
        return;
    }
    const int x = CocoaSystem::getWheelSteps(-event.getDeltaX(), event.isPrecise());
    const int y = CocoaSystem::getWheelSteps(event.getDeltaY(), event.isPrecise());
    if (x != 0 || y != 0)
    {
        video.sendMouseWheel(static_cast<float>(x), static_cast<float>(y));
    }
}

void CocoaVideoDriver::showCursor(VideoWindow &video, bool visible)
{
    if (visible && cursorHidden)
    {
        CGDisplayShowCursor(kCGDirectMainDisplay);
        cursorHidden = false;
    }
    else if (!visible && !cursorHidden)
    {
        CGDisplayHideCursor(kCGDirectMainDisplay);
        cursorHidden = true;
    }
}

bool CocoaVideoDriver::canWarp() const
{
    return true;
}

/**
The cursor goes to x, y of the view (Cocoa_WarpMouse): the coordinates of the desktop are the global ones of Quartz.
*/
void CocoaVideoDriver::warpMouse(VideoWindow &video, int x, int y)
{
    if (!bridge.isCreated())
    {
        return;
    }
    int contentX, contentY, w, h;
    bridge.getContentRect(contentX, contentY, w, h);
    CGWarpMouseCursorPosition(CGPointMake(contentX + x, contentY + y));
    // Without this the mouse stays still for a moment after the warp
    CGAssociateMouseAndMouseCursorPosition(!relativeMouse);
}

/**
Cocoa_SetRelativeMouseMode: the cursor stays in the middle of the window, apart from the mouse, whose motion comes as
the deltas of the events.
*/
bool CocoaVideoDriver::setRelativeMouseMode(bool enabled)
{
    relativeMouse = enabled;
    pendingMotionX = 0.0;
    pendingMotionY = 0.0;
    if (enabled && bridge.isCreated())
    {
        int x, y, w, h;
        bridge.getContentRect(x, y, w, h);
        CGWarpMouseCursorPosition(CGPointMake(x + w / 2.0, y + h / 2.0));
    }
    CGAssociateMouseAndMouseCursorPosition(!enabled);
    return true;
}

WindowSurface *CocoaVideoDriver::createSurface(VideoWindow &video)
{
    void *layer = bridge.getLayer();
    return layer != nullptr ? new CocoaWindowSurface(layer) : nullptr;
}

/**
The driver of Cocoa, the native driver of macOS.
*/
VideoDriver *NativeVideoDriver::create()
{
    return new CocoaVideoDriver();
}

const char *NativeVideoDriver::getName()
{
    return "cocoa";
}
