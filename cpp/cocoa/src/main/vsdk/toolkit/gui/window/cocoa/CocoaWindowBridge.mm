#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>

#include "vsdk/toolkit/gui/window/cocoa/CocoaWindowBridge.h"

/**
The window of the bridge: a borderless window can take the keyboard too (SDLWindow of SDL).
*/
@interface CocoaBridgeNSWindow : NSWindow
@end

@implementation CocoaBridgeNSWindow
- (BOOL)canBecomeKeyWindow
{
    return YES;
}

- (BOOL)canBecomeMainWindow
{
    return YES;
}
@end

/**
The content view: a layer for the frames, and the mouse entering and leaving it.
*/
@interface CocoaBridgeView : NSView
{
    CocoaWindowBridge *bridge;
}
- (instancetype)initWithFrame:(NSRect)frame bridge:(CocoaWindowBridge *)inBridge;
@end

@implementation CocoaBridgeView
- (instancetype)initWithFrame:(NSRect)frame bridge:(CocoaWindowBridge *)inBridge
{
    self = [super initWithFrame:frame];
    if (self != nil)
    {
        bridge = inBridge;
        self.wantsLayer = YES;
        self.layerContentsRedrawPolicy = NSViewLayerContentsRedrawNever;
        self.layer.opaque = YES;
        self.layer.backgroundColor = [NSColor blackColor].CGColor;
        self.layer.contentsGravity = kCAGravityResize;
        self.layer.magnificationFilter = kCAFilterNearest;
        self.layer.minificationFilter = kCAFilterNearest;
        NSTrackingArea *area = [[NSTrackingArea alloc]
            initWithRect:NSZeroRect
                 options:NSTrackingMouseEnteredAndExited | NSTrackingActiveAlways | NSTrackingInVisibleRect
                   owner:self
                userInfo:nil];
        [self addTrackingArea:area];
    }
    return self;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event
{
    return YES;
}

- (BOOL)isOpaque
{
    return YES;
}

- (void)mouseEntered:(NSEvent *)event
{
    bridge->post(CocoaEvent(CocoaEvent::MOUSE_ENTERED));
}

- (void)mouseExited:(NSEvent *)event
{
    bridge->post(CocoaEvent(CocoaEvent::MOUSE_EXITED));
}
@end

/**
The notifications of the window, and the item Quit of the menu, as events of the bridge (Cocoa_WindowListener).
*/
@interface CocoaBridgeDelegate : NSObject <NSWindowDelegate>
{
    CocoaWindowBridge *bridge;
}
- (instancetype)initWithBridge:(CocoaWindowBridge *)inBridge;
@end

@implementation CocoaBridgeDelegate
- (instancetype)initWithBridge:(CocoaWindowBridge *)inBridge
{
    self = [super init];
    if (self != nil)
    {
        bridge = inBridge;
    }
    return self;
}

- (BOOL)windowShouldClose:(NSWindow *)sender
{
    bridge->post(CocoaEvent(CocoaEvent::CLOSE));
    return NO;
}

- (void)windowDidResize:(NSNotification *)notification
{
    bridge->post(CocoaEvent(CocoaEvent::WINDOW_CHANGED));
}

- (void)windowDidMove:(NSNotification *)notification
{
    bridge->post(CocoaEvent(CocoaEvent::WINDOW_CHANGED));
}

- (void)windowDidBecomeKey:(NSNotification *)notification
{
    NSWindow *window = notification.object;
    const NSPoint point = [window mouseLocationOutsideOfEventStream];
    const bool inside = NSPointInRect(point, window.contentView.frame);
    bridge->post(CocoaEvent(CocoaEvent::FOCUS_GAINED, true, inside, 0.0, 0.0, 0.0, 0.0, 0, false,
                            static_cast<unsigned long>([NSEvent modifierFlags]), 0));
}

- (void)windowDidResignKey:(NSNotification *)notification
{
    bridge->post(CocoaEvent(CocoaEvent::FOCUS_LOST));
}

- (void)windowDidMiniaturize:(NSNotification *)notification
{
    bridge->post(CocoaEvent(CocoaEvent::MINIMIZED));
}

- (void)windowDidDeminiaturize:(NSNotification *)notification
{
    bridge->post(CocoaEvent(CocoaEvent::RESTORED));
}

- (void)quit:(id)sender
{
    bridge->post(CocoaEvent(CocoaEvent::CLOSE));
}
@end

CocoaWindowBridge::CocoaWindowBridge()
    : window(nullptr), view(nullptr), delegate(nullptr), queue(), queueHead(0), queueCount(0)
{
}

CocoaWindowBridge::~CocoaWindowBridge()
{
    destroy();
}

/**
The height of the first screen, whose bottom left corner is the origin of the coordinates of Cocoa.
*/
double CocoaWindowBridge::primaryScreenHeight()
{
    NSArray<NSScreen *> *screens = [NSScreen screens];
    return screens.count > 0 ? screens[0].frame.size.height : 0.0;
}

int CocoaWindowBridge::styleMask(int style)
{
    if ((style & STYLE_BORDERLESS) != 0)
    {
        return NSWindowStyleMaskBorderless;
    }
    int mask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable;
    if ((style & STYLE_RESIZABLE) != 0)
    {
        mask |= NSWindowStyleMaskResizable;
    }
    return mask;
}

void CocoaWindowBridge::initApplication()
{
    @autoreleasepool
    {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        if (NSApp.mainMenu == nil)
        {
            NSMenu *bar = [[NSMenu alloc] init];
            NSMenuItem *appItem = [[NSMenuItem alloc] init];
            [bar addItem:appItem];
            NSMenu *appMenu = [[NSMenu alloc] init];
            NSString *name = [[NSProcessInfo processInfo] processName];
            [appMenu addItem:[[NSMenuItem alloc] initWithTitle:[@"Quit " stringByAppendingString:name]
                                                        action:@selector(quit:)
                                                 keyEquivalent:@"q"]];
            appItem.submenu = appMenu;
            NSApp.mainMenu = bar;
        }
        [NSApp finishLaunching];
    }
}

bool CocoaWindowBridge::showMessage(const char *title, const char *message)
{
    @autoreleasepool
    {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSAlert *alert = [[NSAlert alloc] init];
        alert.alertStyle = NSAlertStyleCritical;
        alert.messageText = [NSString stringWithUTF8String:title != nullptr ? title : ""];
        alert.informativeText = [NSString stringWithUTF8String:message != nullptr ? message : ""];
        [alert addButtonWithTitle:@"OK"];
        [NSApp activateIgnoringOtherApps:YES];
        [alert runModal];
    }
    return true;
}

int CocoaWindowBridge::getScreenCount()
{
    return static_cast<int>([NSScreen screens].count);
}

void CocoaWindowBridge::getScreenFrame(int index, int &x, int &y, int &w, int &h, int &refreshRate)
{
    NSScreen *screen = [NSScreen screens][static_cast<NSUInteger>(index)];
    const NSRect frame = screen.frame;
    x = static_cast<int>(frame.origin.x);
    y = static_cast<int>(primaryScreenHeight() - frame.origin.y - frame.size.height);
    w = static_cast<int>(frame.size.width);
    h = static_cast<int>(frame.size.height);
    refreshRate = static_cast<int>(screen.maximumFramesPerSecond);
}

void CocoaWindowBridge::getScreenVisibleFrame(int index, int &x, int &y, int &w, int &h)
{
    NSArray<NSScreen *> *screens = [NSScreen screens];
    NSScreen *screen = static_cast<NSUInteger>(index) < screens.count ? screens[static_cast<NSUInteger>(index)]
                                                                       : [NSScreen mainScreen];
    const NSRect frame = screen.visibleFrame;
    x = static_cast<int>(frame.origin.x);
    y = static_cast<int>(primaryScreenHeight() - frame.origin.y - frame.size.height);
    w = static_cast<int>(frame.size.width);
    h = static_cast<int>(frame.size.height);
}

bool CocoaWindowBridge::create(int x, int y, int w, int h, int style)
{
    @autoreleasepool
    {
        const NSRect content = NSMakeRect(x, primaryScreenHeight() - y - h, w, h);
        CocoaBridgeNSWindow *nsWindow = [[CocoaBridgeNSWindow alloc] initWithContentRect:content
                                                                              styleMask:styleMask(style)
                                                                                backing:NSBackingStoreBuffered
                                                                                  defer:NO];
        if (nsWindow == nil)
        {
            return false;
        }
        nsWindow.releasedWhenClosed = NO;
        nsWindow.acceptsMouseMovedEvents = YES;
        nsWindow.backgroundColor = [NSColor blackColor];
        nsWindow.tabbingMode = NSWindowTabbingModeDisallowed;

        CocoaBridgeView *contentView = [[CocoaBridgeView alloc] initWithFrame:NSMakeRect(0, 0, w, h) bridge:this];
        nsWindow.contentView = contentView;
        CocoaBridgeDelegate *windowDelegate = [[CocoaBridgeDelegate alloc] initWithBridge:this];
        nsWindow.delegate = windowDelegate;
        [nsWindow makeFirstResponder:contentView];

        // The item Quit of the menu goes to the delegate of this window
        NSMenuItem *appItem = NSApp.mainMenu.itemArray.count > 0 ? NSApp.mainMenu.itemArray[0] : nil;
        for (NSMenuItem *item in appItem.submenu.itemArray)
        {
            if (item.action == @selector(quit:))
            {
                item.target = windowDelegate;
            }
        }

        window = (void *)CFBridgingRetain(nsWindow);
        view = (void *)CFBridgingRetain(contentView);
        delegate = (void *)CFBridgingRetain(windowDelegate);
    }
    return true;
}

void CocoaWindowBridge::destroy()
{
    @autoreleasepool
    {
        if (window != nullptr)
        {
            NSWindow *nsWindow = (NSWindow *)CFBridgingRelease(window);
            window = nullptr;
            nsWindow.delegate = nil;
            [nsWindow orderOut:nil];
            [nsWindow close];
        }
        if (view != nullptr)
        {
            CFBridgingRelease(view);
            view = nullptr;
        }
        if (delegate != nullptr)
        {
            CFBridgingRelease(delegate);
            delegate = nullptr;
        }
    }
    queueCount = 0;
}

bool CocoaWindowBridge::isCreated() const
{
    return window != nullptr;
}

void CocoaWindowBridge::setTitle(const char *title)
{
    @autoreleasepool
    {
        NSString *text = [NSString stringWithUTF8String:title != nullptr ? title : ""];
        ((__bridge NSWindow *)window).title = text != nil ? text : @"";
    }
}

void CocoaWindowBridge::setIcon(const unsigned int *argb, int width, int height)
{
    @autoreleasepool
    {
        NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
                                                                           pixelsWide:width
                                                                           pixelsHigh:height
                                                                        bitsPerSample:8
                                                                      samplesPerPixel:4
                                                                             hasAlpha:YES
                                                                             isPlanar:NO
                                                                       colorSpaceName:NSDeviceRGBColorSpace
                                                                          bytesPerRow:width * 4
                                                                         bitsPerPixel:32];
        unsigned char *pixels = bitmap.bitmapData;
        for (int i = 0; i < width * height; i++)
        {
            pixels[i * 4] = static_cast<unsigned char>(argb[i] >> 16);
            pixels[i * 4 + 1] = static_cast<unsigned char>(argb[i] >> 8);
            pixels[i * 4 + 2] = static_cast<unsigned char>(argb[i]);
            pixels[i * 4 + 3] = static_cast<unsigned char>(argb[i] >> 24);
        }
        NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize(width, height)];
        [image addRepresentation:bitmap];
        NSApp.applicationIconImage = image;
    }
}

void CocoaWindowBridge::setMinimumSize(int w, int h)
{
    ((__bridge NSWindow *)window).contentMinSize = NSMakeSize(w, h);
}

void CocoaWindowBridge::setContentRect(int x, int y, int w, int h)
{
    NSWindow *nsWindow = (__bridge NSWindow *)window;
    const NSRect content = NSMakeRect(x, primaryScreenHeight() - y - h, w, h);
    [nsWindow setFrame:[nsWindow frameRectForContentRect:content] display:YES];
}

void CocoaWindowBridge::getContentRect(int &x, int &y, int &w, int &h) const
{
    NSWindow *nsWindow = (__bridge NSWindow *)window;
    const NSRect content = [nsWindow contentRectForFrameRect:nsWindow.frame];
    x = static_cast<int>(content.origin.x);
    y = static_cast<int>(primaryScreenHeight() - content.origin.y - content.size.height);
    w = static_cast<int>(content.size.width);
    h = static_cast<int>(content.size.height);
}

void CocoaWindowBridge::show()
{
    NSWindow *nsWindow = (__bridge NSWindow *)window;
    [NSApp activateIgnoringOtherApps:YES];
    [nsWindow makeKeyAndOrderFront:nil];
    [nsWindow makeFirstResponder:nsWindow.contentView];
}

void CocoaWindowBridge::hide()
{
    [(__bridge NSWindow *)window orderOut:nil];
}

void CocoaWindowBridge::minimize()
{
    [(__bridge NSWindow *)window miniaturize:nil];
}

void CocoaWindowBridge::enterFullscreen(int screen)
{
    NSWindow *nsWindow = (__bridge NSWindow *)window;
    NSArray<NSScreen *> *screens = [NSScreen screens];
    NSScreen *target = static_cast<NSUInteger>(screen) < screens.count ? screens[static_cast<NSUInteger>(screen)]
                                                                        : [NSScreen mainScreen];
    nsWindow.styleMask = NSWindowStyleMaskBorderless;
    NSApp.presentationOptions = NSApplicationPresentationHideDock | NSApplicationPresentationHideMenuBar;
    [nsWindow setFrame:target.frame display:YES];
    [nsWindow makeKeyAndOrderFront:nil];
    [nsWindow makeFirstResponder:nsWindow.contentView];
}

void CocoaWindowBridge::leaveFullscreen(int style)
{
    NSWindow *nsWindow = (__bridge NSWindow *)window;
    NSApp.presentationOptions = NSApplicationPresentationDefault;
    nsWindow.styleMask = styleMask(style);
    [nsWindow makeKeyAndOrderFront:nil];
    [nsWindow makeFirstResponder:nsWindow.contentView];
}

void *CocoaWindowBridge::getLayer() const
{
    return view != nullptr ? (__bridge void *)((__bridge NSView *)view).layer : nullptr;
}

void CocoaWindowBridge::post(const CocoaEvent &event)
{
    if (queueCount < QUEUE_SIZE)
    {
        queue[(queueHead + queueCount) % QUEUE_SIZE] = event;
        queueCount++;
    }
}

bool CocoaWindowBridge::takeQueued(CocoaEvent &out)
{
    if (queueCount == 0)
    {
        return false;
    }
    out = queue[queueHead];
    queueHead = (queueHead + 1) % QUEUE_SIZE;
    queueCount--;
    return true;
}

bool CocoaWindowBridge::readEvent(void *nsEvent, void *nsWindow, void *nsView, CocoaEvent &out)
{
    NSEvent *event = (__bridge NSEvent *)nsEvent;
    const bool inWindow = nsWindow != nullptr && event.window == (__bridge NSWindow *)nsWindow;
    switch (event.type)
    {
        case NSEventTypeKeyDown:
        case NSEventTypeKeyUp:
        {
            NSString *characters = event.characters;
            const unsigned int first = characters.length > 0 ? [characters characterAtIndex:0] : 0;
            NSString *baseCharacters = event.charactersIgnoringModifiers;
            const unsigned int base = baseCharacters.length > 0 ? [baseCharacters characterAtIndex:0] : 0;
            const char *text = characters.UTF8String;
            out = CocoaEvent(event.type == NSEventTypeKeyDown ? +CocoaEvent::KEY_DOWN : +CocoaEvent::KEY_UP, inWindow,
                             event.keyCode, static_cast<unsigned long>(event.modifierFlags),
                             java::String(text != nullptr ? text : ""), first, base);
            return true;
        }
        case NSEventTypeFlagsChanged:
            out = CocoaEvent(CocoaEvent::MODIFIERS, inWindow, event.keyCode,
                             static_cast<unsigned long>(event.modifierFlags), java::String(), 0, 0);
            return true;
        case NSEventTypeMouseMoved:
        case NSEventTypeLeftMouseDragged:
        case NSEventTypeRightMouseDragged:
        case NSEventTypeOtherMouseDragged:
        case NSEventTypeLeftMouseDown:
        case NSEventTypeRightMouseDown:
        case NSEventTypeOtherMouseDown:
        case NSEventTypeLeftMouseUp:
        case NSEventTypeRightMouseUp:
        case NSEventTypeOtherMouseUp:
        case NSEventTypeScrollWheel:
        {
            int type = CocoaEvent::MOUSE_MOVED;
            if (event.type == NSEventTypeLeftMouseDown || event.type == NSEventTypeRightMouseDown ||
                event.type == NSEventTypeOtherMouseDown)
            {
                type = CocoaEvent::MOUSE_DOWN;
            }
            else if (event.type == NSEventTypeLeftMouseUp || event.type == NSEventTypeRightMouseUp ||
                     event.type == NSEventTypeOtherMouseUp)
            {
                type = CocoaEvent::MOUSE_UP;
            }
            else if (event.type == NSEventTypeScrollWheel)
            {
                type = CocoaEvent::WHEEL;
            }
            double x = 0.0;
            double y = 0.0;
            bool inside = false;
            if (inWindow && nsView != nullptr)
            {
                NSView *contentView = (__bridge NSView *)nsView;
                const NSPoint point = [contentView convertPoint:event.locationInWindow fromView:nil];
                inside = NSPointInRect(point, contentView.bounds);
                x = point.x;
                y = contentView.bounds.size.height - point.y;
            }
            const bool wheel = type == CocoaEvent::WHEEL;
            out = CocoaEvent(type, inWindow, inside, x, y, event.deltaX, event.deltaY,
                             wheel ? 0 : static_cast<int>(event.buttonNumber),
                             wheel && event.hasPreciseScrollingDeltas, static_cast<unsigned long>(event.modifierFlags),
                             static_cast<unsigned long>([NSEvent pressedMouseButtons]));
            return true;
        }
        default:
            return false;
    }
}

int CocoaWindowBridge::poll(int timeoutMs, CocoaEvent &out)
{
    if (takeQueued(out))
    {
        return EVENT;
    }
    @autoreleasepool
    {
        NSDate *until = timeoutMs < 0    ? [NSDate distantFuture]
                        : timeoutMs == 0 ? [NSDate distantPast]
                                         : [NSDate dateWithTimeIntervalSinceNow:timeoutMs / 1000.0];
        NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:until
                                               inMode:NSDefaultRunLoopMode
                                              dequeue:YES];
        if (event == nil)
        {
            return NO_EVENT;
        }
        const bool translated = readEvent((__bridge void *)event, window, view, out);
        const bool key = event.type == NSEventTypeKeyDown || event.type == NSEventTypeKeyUp ||
                         event.type == NSEventTypeFlagsChanged;
        if (!key)
        {
            [NSApp sendEvent:event];
        }
        if (translated)
        {
            return EVENT;
        }
    }
    // AppKit may have given the event to the window, which posted a notification
    return takeQueued(out) ? +EVENT : +OTHER_EVENT;
}
