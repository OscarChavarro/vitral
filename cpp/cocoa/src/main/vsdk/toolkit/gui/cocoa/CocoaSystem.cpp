#include <cmath>

#include "vsdk/toolkit/gui/cocoa/CocoaKeyboard.h"
#include "vsdk/toolkit/gui/cocoa/CocoaSystem.h"

constexpr int CocoaSystem::SHIFT_DOWN_MASK;
constexpr int CocoaSystem::META_DOWN_MASK;
constexpr int CocoaSystem::ALT_DOWN_MASK;

/**
The characters that AppKit gives to the keys that write none, such as the arrows (NSUpArrowFunctionKey...).
*/
bool CocoaSystem::isAppKitFunction(unsigned int character)
{
    return character >= 0xF700 && character <= 0xF8FF;
}

/**
The keys of the numeric pad that write a character, which have their own codes.
*/
bool CocoaSystem::isKeypad(int key)
{
    switch (key)
    {
        case KeyEvent::KEY_NUMPERIOD:
        case KeyEvent::KEY_NUMEQUALS:
        case KeyEvent::KEY_NUMMINUS:
        case KeyEvent::KEY_NUMPLUS:
        case KeyEvent::KEY_NUMASTERISK:
        case KeyEvent::KEY_NUMSLASH:
            return true;
        default:
            return key >= KeyEvent::KEY_NUM0 && key <= KeyEvent::KEY_NUM9;
    }
}

/**
The character of the event, which holds one byte, or 0.
*/
char CocoaSystem::characterOf(unsigned int character)
{
    return character < 256 ? static_cast<char>(character) : 0;
}

/**
The character of a key that does not depend on the layout, or 0 when it writes none.
*/
char CocoaSystem::characterOfCommand(int key)
{
    switch (key)
    {
        case KeyEvent::KEY_ESC:
            return 27;
        case KeyEvent::KEY_ENTER:
        case KeyEvent::KEY_NUMENTER:
            return '\n';
        case KeyEvent::KEY_BACKSPACE:
            return '\b';
        case KeyEvent::KEY_TAB:
            return '\t';
        case KeyEvent::KEY_DELETE:
            return 127;
        default:
            return 0;
    }
}

/**
The key that writes the character on a US keyboard, or KEY_NONE.
*/
int CocoaSystem::keyOfCharacter(unsigned int character)
{
    for (int key = KeyEvent::KEY_A; character > 0 && character < 127 && key <= KeyEvent::KEY_SCROLLLOCK; key++)
    {
        if (KeyEvent::getKeyCharacter(key) == static_cast<char>(character))
        {
            return key;
        }
    }
    return KeyEvent::KEY_NONE;
}

KeyEvent CocoaSystem::cocoa2vsdkKeyEvent(const CocoaEvent &event)
{
    KeyEvent result;
    const unsigned long flags = event.getFlags();
    const bool control = (flags & CocoaEvent::FLAG_CONTROL) != 0;
    const bool option = (flags & CocoaEvent::FLAG_OPTION) != 0;
    if ((flags & CocoaEvent::FLAG_SHIFT) != 0)
    {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_SHIFT);
    }
    if (control)
    {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_CTRL);
    }
    if (option)
    {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_ALT);
    }
    if ((flags & CocoaEvent::FLAG_COMMAND) != 0)
    {
        result.setModifierMask(result.getModifierMask() | KeyEvent::MASK_WINKEY);
    }

    const int position = CocoaKeyboard::getKey(event.getKeyCode());
    const unsigned int character = event.getFirstCharacter();
    if (isKeypad(position))
    {
        result.setKeycode(position);
        result.setUnicodeId(characterOf(character));
        return result;
    }
    // The keys that are the same in every layout
    if (position != KeyEvent::KEY_NONE && KeyEvent::getKeyCharacter(position) == KeyEvent::KEY_NONE)
    {
        result.setKeycode(position);
        result.setUnicodeId(characterOfCommand(position));
        return result;
    }
    if (isAppKitFunction(character))
    {
        return result;
    }
    result.setUnicodeId(characterOf(character));
    result.setKeycode(keyOfCharacter(control ? event.getBaseCharacter() : character));
    if (result.getKeycode() == KeyEvent::KEY_NONE && option)
    {
        result.setKeycode(keyOfCharacter(event.getBaseCharacter()));
    }
    return result;
}

bool CocoaSystem::isKeyPressed(const CocoaEvent &event)
{
    if (event.getType() != CocoaEvent::MODIFIERS)
    {
        return event.getType() == CocoaEvent::KEY_DOWN;
    }
    const int key = CocoaKeyboard::getKey(event.getKeyCode());
    if (key == KeyEvent::KEY_CAPSLOCK)
    {
        return (event.getFlags() & CocoaEvent::FLAG_CAPS_LOCK) != 0;
    }
    return (event.getFlags() & getSideFlag(key)) != 0;
}

bool CocoaSystem::isText(const CocoaEvent &event)
{
    const unsigned int first = event.getFirstCharacter();
    return event.getType() == CocoaEvent::KEY_DOWN && first >= 32 && first != 127 && !isAppKitFunction(first) &&
           !event.getText().isEmpty();
}

unsigned long CocoaSystem::getSideFlag(int key)
{
    // NX_DEVICE*KEYMASK (IOKit/hidsystem/IOLLEvent.h)
    switch (key)
    {
        case KeyEvent::KEY_LCTRL:
            return 0x0001;
        case KeyEvent::KEY_LSHIFT:
            return 0x0002;
        case KeyEvent::KEY_RSHIFT:
            return 0x0004;
        case KeyEvent::KEY_LALT:
            return 0x0020;
        case KeyEvent::KEY_RALT:
            return 0x0040;
        case KeyEvent::KEY_RCTRL:
            return 0x2000;
        default:
            return 0;
    }
}

int CocoaSystem::buttonMask(int button)
{
    switch (button)
    {
        case MouseEvent::BUTTON1:
            return MouseEvent::BUTTON1_DOWN_MASK;
        case MouseEvent::BUTTON2:
            return MouseEvent::BUTTON2_DOWN_MASK;
        case MouseEvent::BUTTON3:
            return MouseEvent::BUTTON3_DOWN_MASK;
        default:
            return 0;
    }
}

int CocoaSystem::mouseModifiers(const CocoaEvent &event)
{
    const unsigned long flags = event.getFlags();
    const unsigned long pressedButtons = event.getPressedButtons();
    int result = 0;
    if ((flags & CocoaEvent::FLAG_SHIFT) != 0)
    {
        result |= SHIFT_DOWN_MASK;
    }
    if ((flags & CocoaEvent::FLAG_CONTROL) != 0)
    {
        result |= MouseEvent::CTRL_DOWN_MASK;
    }
    if ((flags & CocoaEvent::FLAG_COMMAND) != 0)
    {
        result |= META_DOWN_MASK;
    }
    if ((flags & CocoaEvent::FLAG_OPTION) != 0)
    {
        result |= ALT_DOWN_MASK;
    }
    if ((pressedButtons & (1UL << CocoaEvent::BUTTON_LEFT)) != 0)
    {
        result |= MouseEvent::BUTTON1_DOWN_MASK;
    }
    if ((pressedButtons & (1UL << CocoaEvent::BUTTON_MIDDLE)) != 0)
    {
        result |= MouseEvent::BUTTON2_DOWN_MASK;
    }
    if ((pressedButtons & (1UL << CocoaEvent::BUTTON_RIGHT)) != 0)
    {
        result |= MouseEvent::BUTTON3_DOWN_MASK;
    }
    return result;
}

MouseEvent CocoaSystem::cocoa2vsdkMouseEvent(const CocoaEvent &event)
{
    MouseEvent result;
    int modifiers = mouseModifiers(event);
    result.setX(static_cast<int>(event.getX()));
    result.setY(static_cast<int>(event.getY()));
    if (event.getType() == CocoaEvent::MOUSE_DOWN || event.getType() == CocoaEvent::MOUSE_UP)
    {
        int button;
        switch (event.getButton())
        {
            case CocoaEvent::BUTTON_LEFT:
                button = MouseEvent::BUTTON1;
                break;
            case CocoaEvent::BUTTON_MIDDLE:
                button = MouseEvent::BUTTON2;
                break;
            case CocoaEvent::BUTTON_RIGHT:
                button = MouseEvent::BUTTON3;
                break;
            default:
                button = event.getButton() + 1;
                break;
        }
        if (event.getType() == CocoaEvent::MOUSE_DOWN)
        {
            modifiers |= buttonMask(button);
        }
        else
        {
            modifiers &= ~buttonMask(button);
        }
        result.setButton(button);
        result.setClicks(1);
    }
    result.setModifiers(modifiers);
    return result;
}

MouseEvent CocoaSystem::cocoa2vsdkWheelEvent(const CocoaEvent &event)
{
    MouseEvent result;
    result.setX(static_cast<int>(event.getX()));
    result.setY(static_cast<int>(event.getY()));
    result.setModifiers(mouseModifiers(event));
    result.setClicks(-getWheelSteps(event.getDeltaY(), event.isPrecise()));
    return result;
}

int CocoaSystem::getWheelSteps(double delta, bool precise)
{
    const double steps = precise ? delta * 0.1 : delta;
    return static_cast<int>(steps > 0 ? std::ceil(steps) : std::floor(steps));
}
