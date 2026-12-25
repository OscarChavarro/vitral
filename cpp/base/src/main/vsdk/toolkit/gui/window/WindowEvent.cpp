#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/WindowEvent.h"

WindowEvent WindowEvent::key(bool down, const KeyEvent &pressedKey)
{
    WindowEvent event(down ? +KEY_DOWN : +KEY_UP);

    event.keyCode = pressedKey.getKeycode();
    event.character = pressedKey.getUnicodeId();
    event.modifierMask = pressedKey.getModifierMask();
    return event;
}

KeyEvent WindowEvent::getKeyEvent() const
{
    KeyEvent key;

    key.setKeycode(keyCode);
    key.setUnicodeId(static_cast<char>(character));
    key.setModifierMask(modifierMask);
    return key;
}
