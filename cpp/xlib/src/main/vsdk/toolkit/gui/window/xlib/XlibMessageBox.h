#ifndef __VITRAL_XLIB_MESSAGE_BOX__
#define __VITRAL_XLIB_MESSAGE_BOX__

#include <X11/Xlib.h>

/**
The window of a fatal error, with the text and an OK button, as SDL_ShowSimpleMessageBox of SDL 2.0.20 drew it with
Xlib (video/x11/SDL_x11messagebox.c): the same font, colors, sizes and keys.  Enter, Escape, a click on the button or
the close button of the window manager close it.  One object is one window, as SDL_MessageBoxDataX11.
*/
class XlibMessageBox {
private:
    static constexpr int MIN_BUTTON_WIDTH = 64;
    static constexpr int MIN_DIALOG_WIDTH = 200;
    static constexpr int MIN_DIALOG_HEIGHT = 100;
    static constexpr int MAX_LINES = 256;
    static constexpr char FONT[] = "-*-*-medium-r-normal--*-120-*-*-*-*-*-*";
    static constexpr char BUTTON_TEXT[] = "OK";
    // The default colors of SDL: background, text, border of the button, background of the button, selected button
    static constexpr unsigned long COLOR_BACKGROUND = (56UL << 16) | (54UL << 8) | 53UL;
    static constexpr unsigned long COLOR_TEXT = (209UL << 16) | (207UL << 8) | 205UL;
    static constexpr unsigned long COLOR_BUTTON_BORDER = (140UL << 16) | (135UL << 8) | 129UL;
    static constexpr unsigned long COLOR_BUTTON_BACKGROUND = (105UL << 16) | (102UL << 8) | 99UL;
    static constexpr unsigned long COLOR_BUTTON_SELECTED = (205UL << 16) | (202UL << 8) | 53UL;

    const char *title;
    const char *message;
    Display *display;
    int screen;
    Window window;
    XFontSet fontSet;
    Atom wmProtocols;
    Atom wmDeleteMessage;
    int dialogWidth;
    int dialogHeight;
    int xtext;
    int ytext;
    int textHeight;
    int numlines;
    const char *lineText[MAX_LINES];
    int lineLength[MAX_LINES];
    int buttonX;
    int buttonY;
    int buttonW;
    int buttonH;
    int buttonTextX;
    int buttonTextY;
    int mouseOver;
    int buttonPress;

    void textSize(const char *text, int length, int &width, int &height) const;

    bool hitsButton(int x, int y) const;

    /**
    The predicate of XIfEvent: the events of the window whose id 'window' points to.
    */
    static Bool isEventOf(Display *display, XEvent *event, XPointer window);

    XlibMessageBox(const char *inTitle, const char *inMessage);

    ~XlibMessageBox();

    bool init();

    void initPositions();

    bool createWindow();

    void draw(GC context);

    void loop();

public:
    XlibMessageBox(const XlibMessageBox &) = delete;
    XlibMessageBox &operator=(const XlibMessageBox &) = delete;

    /**
    Shows the window and waits until it is closed; false when there is no X display.
    */
    static bool show(const char *title, const char *message);
};

#endif
