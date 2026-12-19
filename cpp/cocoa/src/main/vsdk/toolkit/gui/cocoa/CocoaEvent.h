#ifndef __VSDK_COCOA_EVENT__
#define __VSDK_COCOA_EVENT__

#include "java/lang/String.h"

/**
An event of Cocoa as C++ data: what CocoaWindowBridge reads of an NSEvent (a key, a modifier, the mouse, the wheel)
or of a notification of the window (its delegate and its view).  The positions are in the coordinates of the view of
the window, with the origin at its top left corner.
*/
class CocoaEvent
{
  public:
    static constexpr int NONE = 0;
    static constexpr int KEY_DOWN = 1;
    static constexpr int KEY_UP = 2;
    static constexpr int MODIFIERS = 3;
    static constexpr int MOUSE_MOVED = 4;
    static constexpr int MOUSE_DOWN = 5;
    static constexpr int MOUSE_UP = 6;
    static constexpr int WHEEL = 7;
    // The window moved or changed its size: its content is read again
    static constexpr int WINDOW_CHANGED = 8;
    static constexpr int FOCUS_GAINED = 9;
    static constexpr int FOCUS_LOST = 10;
    // The close button, Quit of the menu of the application
    static constexpr int CLOSE = 11;
    static constexpr int MINIMIZED = 12;
    static constexpr int RESTORED = 13;
    static constexpr int MOUSE_ENTERED = 14;
    static constexpr int MOUSE_EXITED = 15;

    // The bits of NSEventModifierFlags; the low 16 bits are the ones of each side of the device
    static constexpr unsigned long FLAG_CAPS_LOCK = 1UL << 16;
    static constexpr unsigned long FLAG_SHIFT = 1UL << 17;
    static constexpr unsigned long FLAG_CONTROL = 1UL << 18;
    static constexpr unsigned long FLAG_OPTION = 1UL << 19;
    static constexpr unsigned long FLAG_COMMAND = 1UL << 20;

    // The numbers of the buttons of NSEvent; the others follow
    static constexpr int BUTTON_LEFT = 0;
    static constexpr int BUTTON_RIGHT = 1;
    static constexpr int BUTTON_MIDDLE = 2;

  private:
    int type;
    unsigned int keyCode;
    unsigned long flags;
    // The text that a key types, and its first character (0 for none)
    java::String text;
    unsigned int firstCharacter;
    // The character that the key types without Control, Option nor Command (0 for none)
    unsigned int baseCharacter;
    // The event belongs to the window of the bridge
    bool inWindow;
    // The mouse is in the view (the mouse events, and FOCUS_GAINED)
    bool inside;
    double x;
    double y;
    double deltaX;
    double deltaY;
    int button;
    // The buttons that are down, a bit for each number
    unsigned long pressedButtons;
    bool precise;

  public:
    CocoaEvent();

    /**
    An event of the window, without data.
    */
    explicit CocoaEvent(int inType);

    /**
    A mouse event, or FOCUS_GAINED with inInside.
    */
    CocoaEvent(int inType, bool inInWindow, bool inInside, double inX, double inY, double inDeltaX, double inDeltaY,
               int inButton, bool inPrecise, unsigned long inFlags, unsigned long inPressedButtons);

    /**
    A key, or the modifiers.
    */
    CocoaEvent(int inType, bool inInWindow, unsigned int inKeyCode, unsigned long inFlags, const java::String &inText,
               unsigned int inFirstCharacter, unsigned int inBaseCharacter);

    CocoaEvent(const CocoaEvent &other);

    CocoaEvent &operator=(const CocoaEvent &other);

    int getType() const;
    unsigned int getKeyCode() const;
    unsigned long getFlags() const;
    const java::String &getText() const;
    unsigned int getFirstCharacter() const;
    unsigned int getBaseCharacter() const;
    bool isInWindow() const;
    bool isInside() const;
    double getX() const;
    double getY() const;
    double getDeltaX() const;
    double getDeltaY() const;
    int getButton() const;
    unsigned long getPressedButtons() const;
    bool isPrecise() const;
};

inline CocoaEvent::CocoaEvent()
    : type(NONE), keyCode(0), flags(0), text(), firstCharacter(0), baseCharacter(0), inWindow(false), inside(false),
      x(0.0), y(0.0), deltaX(0.0), deltaY(0.0), button(0), pressedButtons(0), precise(false)
{
}

inline CocoaEvent::CocoaEvent(int inType)
    : type(inType), keyCode(0), flags(0), text(), firstCharacter(0), baseCharacter(0), inWindow(true), inside(false),
      x(0.0), y(0.0), deltaX(0.0), deltaY(0.0), button(0), pressedButtons(0), precise(false)
{
}

inline CocoaEvent::CocoaEvent(int inType, bool inInWindow, bool inInside, double inX, double inY, double inDeltaX,
                              double inDeltaY, int inButton, bool inPrecise, unsigned long inFlags,
                              unsigned long inPressedButtons)
    : type(inType), keyCode(0), flags(inFlags), text(), firstCharacter(0), baseCharacter(0), inWindow(inInWindow),
      inside(inInside), x(inX), y(inY), deltaX(inDeltaX), deltaY(inDeltaY), button(inButton),
      pressedButtons(inPressedButtons), precise(inPrecise)
{
}

inline CocoaEvent::CocoaEvent(int inType, bool inInWindow, unsigned int inKeyCode, unsigned long inFlags,
                              const java::String &inText, unsigned int inFirstCharacter, unsigned int inBaseCharacter)
    : type(inType), keyCode(inKeyCode), flags(inFlags), text(inText), firstCharacter(inFirstCharacter),
      baseCharacter(inBaseCharacter), inWindow(inInWindow), inside(false), x(0.0), y(0.0), deltaX(0.0), deltaY(0.0),
      button(0), pressedButtons(0), precise(false)
{
}

inline CocoaEvent::CocoaEvent(const CocoaEvent &other)
    : type(other.type), keyCode(other.keyCode), flags(other.flags), text(other.text),
      firstCharacter(other.firstCharacter), baseCharacter(other.baseCharacter), inWindow(other.inWindow),
      inside(other.inside), x(other.x), y(other.y), deltaX(other.deltaX), deltaY(other.deltaY), button(other.button),
      pressedButtons(other.pressedButtons), precise(other.precise)
{
}

inline CocoaEvent &CocoaEvent::operator=(const CocoaEvent &other)
{
    type = other.type;
    keyCode = other.keyCode;
    flags = other.flags;
    text = other.text;
    firstCharacter = other.firstCharacter;
    baseCharacter = other.baseCharacter;
    inWindow = other.inWindow;
    inside = other.inside;
    x = other.x;
    y = other.y;
    deltaX = other.deltaX;
    deltaY = other.deltaY;
    button = other.button;
    pressedButtons = other.pressedButtons;
    precise = other.precise;
    return *this;
}

inline int CocoaEvent::getType() const
{
    return type;
}

inline unsigned int CocoaEvent::getKeyCode() const
{
    return keyCode;
}

inline unsigned long CocoaEvent::getFlags() const
{
    return flags;
}

inline const java::String &CocoaEvent::getText() const
{
    return text;
}

inline unsigned int CocoaEvent::getFirstCharacter() const
{
    return firstCharacter;
}

inline unsigned int CocoaEvent::getBaseCharacter() const
{
    return baseCharacter;
}

inline bool CocoaEvent::isInWindow() const
{
    return inWindow;
}

inline bool CocoaEvent::isInside() const
{
    return inside;
}

inline double CocoaEvent::getX() const
{
    return x;
}

inline double CocoaEvent::getY() const
{
    return y;
}

inline double CocoaEvent::getDeltaX() const
{
    return deltaX;
}

inline double CocoaEvent::getDeltaY() const
{
    return deltaY;
}

inline int CocoaEvent::getButton() const
{
    return button;
}

inline unsigned long CocoaEvent::getPressedButtons() const
{
    return pressedButtons;
}

inline bool CocoaEvent::isPrecise() const
{
    return precise;
}

#endif
