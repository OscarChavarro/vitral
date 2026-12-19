#include <clocale>
#include <cstring>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include "java/lang/String.h"

#include "vsdk/toolkit/gui/window/NativeMessageBox.h"
#include "vsdk/toolkit/gui/window/xlib/XlibMessageBox.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowTitle.h"

// The arrays are used through pointers: C++11 needs their definitions
constexpr char XlibMessageBox::FONT[];
constexpr char XlibMessageBox::BUTTON_TEXT[];

XlibMessageBox::XlibMessageBox(const char *inTitle, const char *inMessage)
    : title(inTitle), message(inMessage), display(NULL), screen(0), window(None), fontSet(NULL), wmProtocols(None),
      wmDeleteMessage(None), dialogWidth(MIN_DIALOG_WIDTH), dialogHeight(MIN_DIALOG_HEIGHT), xtext(0), ytext(0),
      textHeight(0), numlines(0), lineText(), lineLength(), buttonX(0), buttonY(0), buttonW(0), buttonH(0),
      buttonTextX(0), buttonTextY(0), mouseOver(-1), buttonPress(-1) {
}

XlibMessageBox::~XlibMessageBox() {
    if (fontSet != NULL) {
        XFreeFontSet(display, fontSet);
    }
    if (display != NULL) {
        if (window != None) {
            XWithdrawWindow(display, window, screen);
            XDestroyWindow(display, window);
        }
        XCloseDisplay(display);
    }
}

void
XlibMessageBox::textSize(const char *text, int length, int &width, int &height) const {
    XRectangle ink;
    XRectangle logical;

    Xutf8TextExtents(fontSet, text, length, &ink, &logical);
    width = logical.width;
    height = logical.height;
}

bool
XlibMessageBox::hitsButton(int x, int y) const {
    return x >= buttonX && x <= buttonX + buttonW && y >= buttonY && y <= buttonY + buttonH;
}

bool
XlibMessageBox::init() {
    char **missing = NULL;
    int numMissing = 0;

    display = XOpenDisplay(NULL);
    if (display == NULL) {
        return false;
    }
    fontSet = XCreateFontSet(display, FONT, &missing, &numMissing, NULL);
    if (missing != NULL) {
        XFreeStringList(missing);
    }
    return fontSet != NULL;
}

/**
X11_MessageBoxInitPositions, with the one button of SDL_ShowSimpleMessageBox.
*/
void
XlibMessageBox::initPositions() {
    int textWidthMax = 0;
    int buttonTextHeight = 0;
    int buttonWidth = MIN_BUTTON_WIDTH;
    int ybuttons;

    if (message[0] != '\0') {
        const char *text = message;

        while (text != NULL && *text != '\0' && numlines < MAX_LINES) {
            int length = 0;
            while (text[length] != '\0' && text[length] != '\n') {
                length++;
            }
            const char *lf = text[length] == '\n' ? text + length : NULL;
            int width;
            int height;

            textSize(text, length, width, height);
            textHeight = height > textHeight ? height : textHeight;
            textWidthMax = width > textWidthMax ? width : textWidthMax;

            lineText[numlines] = text;
            lineLength[numlines] = length;
            if (lf != NULL && lf > text && lf[-1] == '\r') {
                lineLength[numlines]--;
            }
            numlines++;
            text = lf != NULL ? lf + 1 : NULL;
        }

        // Bump up the text height slightly.
        textHeight += 2;
    }

    int buttonTextWidth;
    textSize(BUTTON_TEXT, static_cast<int>(strlen(BUTTON_TEXT)), buttonTextWidth, buttonTextHeight);
    buttonWidth = buttonTextWidth > buttonWidth ? buttonTextWidth : buttonWidth;

    if (numlines > 0) {
        xtext = textHeight;
        ytext = textHeight + textHeight;
        ybuttons = 3 * ytext / 2 + (numlines - 1) * textHeight;
        dialogWidth = 2 * xtext + textWidthMax > dialogWidth ? 2 * xtext + textWidthMax : dialogWidth;
        dialogHeight = ybuttons > dialogHeight ? ybuttons : dialogHeight;
    } else {
        ybuttons = buttonTextHeight;
    }

    const int buttonSpacing = buttonTextHeight;
    const int buttonHeight = 2 * buttonTextHeight;

    buttonWidth += buttonTextHeight;
    const int widthOfButtons = buttonWidth;
    dialogWidth = widthOfButtons + 2 * buttonSpacing > dialogWidth ? widthOfButtons + 2 * buttonSpacing : dialogWidth;
    dialogHeight = ybuttons + 2 * buttonHeight > dialogHeight ? ybuttons + 2 * buttonHeight : dialogHeight;

    buttonX = (dialogWidth - widthOfButtons) / 2;
    buttonY = ybuttons + (dialogHeight - ybuttons - buttonHeight) / 2;
    buttonW = buttonWidth;
    buttonH = buttonHeight;
    buttonTextX = buttonX + (buttonWidth - buttonTextWidth) / 2;
    buttonTextY = buttonY + (buttonHeight - buttonTextHeight - 1) / 2 + buttonTextHeight;
}

/**
X11_MessageBoxCreateWindow, without a parent window: centered on the screen, at a third of its height.
*/
bool
XlibMessageBox::createWindow() {
    XSetWindowAttributes attributes;

    screen = DefaultScreen(display);
    attributes.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | KeyPressMask | KeyReleaseMask |
                            StructureNotifyMask | FocusChangeMask | PointerMotionMask;
    window = XCreateWindow(display, RootWindow(display, screen), 0, 0, dialogWidth, dialogHeight, 0, CopyFromParent,
                           InputOutput, CopyFromParent, CWEventMask, &attributes);
    if (window == None) {
        return false;
    }

    XlibWindowTitle::set(display, window, title);

    Atom type = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    Atom dialog = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DIALOG", False);
    XChangeProperty(display, window, type, XA_ATOM, 32, PropModeReplace, reinterpret_cast<unsigned char *>(&dialog), 1);

    wmProtocols = XInternAtom(display, "WM_PROTOCOLS", False);
    wmDeleteMessage = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wmDeleteMessage, 1);

    const int x = (DisplayWidth(display, screen) - dialogWidth) / 2;
    const int y = (DisplayHeight(display, screen) - dialogHeight) / 3;
    XMoveWindow(display, window, x, y);

    XSizeHints *hints = XAllocSizeHints();
    if (hints != NULL) {
        hints->flags = USPosition | USSize | PMaxSize | PMinSize;
        hints->x = x;
        hints->y = y;
        hints->width = dialogWidth;
        hints->height = dialogHeight;
        hints->min_width = hints->max_width = dialogWidth;
        hints->min_height = hints->max_height = dialogHeight;
        XSetWMNormalHints(display, window, hints);
        XFree(hints);
    }

    XMapRaised(display, window);
    return true;
}

void
XlibMessageBox::draw(GC context) {
    XSetForeground(display, context, COLOR_BACKGROUND);
    XFillRectangle(display, window, context, 0, 0, dialogWidth, dialogHeight);

    XSetForeground(display, context, COLOR_TEXT);
    for (int i = 0; i < numlines; i++) {
        Xutf8DrawString(display, window, fontSet, context, xtext, ytext + i * textHeight, lineText[i], lineLength[i]);
    }

    // The button is the default of Enter: a border of 2 pixels
    const int border = 2;
    const int offset = mouseOver == 0 && buttonPress == mouseOver ? 1 : 0;

    XSetForeground(display, context, COLOR_BUTTON_BACKGROUND);
    XFillRectangle(display, window, context, buttonX - border, buttonY - border, buttonW + 2 * border,
                   buttonH + 2 * border);
    XSetForeground(display, context, COLOR_BUTTON_BORDER);
    XDrawRectangle(display, window, context, buttonX, buttonY, buttonW, buttonH);
    XSetForeground(display, context, mouseOver == 0 ? COLOR_BUTTON_SELECTED : COLOR_TEXT);
    Xutf8DrawString(display, window, fontSet, context, buttonTextX + offset, buttonTextY + offset, BUTTON_TEXT,
                    static_cast<int>(strlen(BUTTON_TEXT)));
}

Bool
XlibMessageBox::isEventOf(Display *display, XEvent *event, XPointer window) {
    return event->xany.display == display && event->xany.window == *reinterpret_cast<Window *>(window) ? True : False;
}

/**
X11_MessageBoxLoop: until a key, the button or the window manager closes the window.
*/
void
XlibMessageBox::loop() {
    XGCValues values;
    bool closeDialog = false;
    bool hasFocus = true;
    KeySym lastKeyPressed = XK_VoidSymbol;

    memset(&values, 0, sizeof(values));
    values.foreground = COLOR_BACKGROUND;
    values.background = COLOR_BACKGROUND;
    GC context = XCreateGC(display, window, GCForeground | GCBackground, &values);
    if (context == None) {
        return;
    }

    while (!closeDialog) {
        XEvent e;
        bool redraw = true;

        XIfEvent(display, &e, isEventOf, reinterpret_cast<XPointer>(&window));
        if (e.type != Expose && XFilterEvent(&e, None)) {
            continue;
        }

        switch (e.type) {
        case Expose:
            redraw = e.xexpose.count == 0;
            break;
        case FocusIn:
            hasFocus = true;
            break;
        case FocusOut:
            hasFocus = false;
            buttonPress = -1;
            mouseOver = -1;
            break;
        case MotionNotify:
            if (hasFocus) {
                const int previous = mouseOver;
                mouseOver = hitsButton(e.xbutton.x, e.xbutton.y) ? 0 : -1;
                redraw = mouseOver != previous;
            }
            break;
        case ClientMessage:
            if (e.xclient.message_type == wmProtocols && e.xclient.format == 32 &&
                static_cast<Atom>(e.xclient.data.l[0]) == wmDeleteMessage) {
                closeDialog = true;
            }
            break;
        case KeyPress:
            lastKeyPressed = XLookupKeysym(&e.xkey, 0);
            break;
        case KeyRelease: {
            const KeySym key = XLookupKeysym(&e.xkey, 0);
            if (key == lastKeyPressed && (key == XK_Escape || key == XK_Return || key == XK_KP_Enter)) {
                closeDialog = true;
            }
            break;
        }
        case ButtonPress:
            buttonPress = e.xbutton.button == Button1 && hitsButton(e.xbutton.x, e.xbutton.y) ? 0 : -1;
            break;
        case ButtonRelease:
            if (e.xbutton.button == Button1 && buttonPress >= 0 && hitsButton(e.xbutton.x, e.xbutton.y)) {
                closeDialog = true;
            }
            buttonPress = -1;
            break;
        default:
            break;
        }

        if (redraw) {
            draw(context);
        }
    }

    XFreeGC(display, context);
}

bool
XlibMessageBox::show(const char *title, const char *message) {
    // The font set needs the locale of the user, which the program does not set; it is restored after
    const char *current = setlocale(LC_ALL, NULL);
    const java::String original = current != NULL ? current : "";
    if (current != NULL) {
        setlocale(LC_ALL, "");
    }

    XInitThreads();

    bool shown = false;
    {
        XlibMessageBox box(title, message);
        if (box.init()) {
            box.initPositions();
            if (box.createWindow()) {
                box.loop();
                shown = true;
            }
        }
    }

    if (current != NULL) {
        setlocale(LC_ALL, original.c_str());
    }
    return shown;
}

/**
The message box of the X Window System.
*/
bool
NativeMessageBox::show(const char *title, const char *message) {
    return XlibMessageBox::show(title, message);
}
