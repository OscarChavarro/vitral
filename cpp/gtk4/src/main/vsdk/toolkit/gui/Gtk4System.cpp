#include <cctype>

#include "vsdk/toolkit/gui/Gtk4System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

void
Gtk4System::prepareInitialization(const WindowSystemOptions &options) {
    if ( options.isDisplayGiven() ) {
        g_setenv("DISPLAY", options.getDisplayName().c_str(), TRUE);
        gdk_set_allowed_backends("x11");
    }
}

void
Gtk4System::applyToWindow(GtkWindow *window, const WindowSystemOptions &options) {
    gtk_window_set_default_size(window, options.getWindowWidth(), options.getWindowHeight());
    gtk_window_set_title(window, options.getTitle().c_str());
    if ( options.getGeometry().isPositionGiven() ) {
        Logger::reportMessage("Gtk4System", Logger::WARNING, "applyToWindow",
            "GTK 4 cannot place a window: the offset of option '-geometry' is ignored");
    }
    if ( options.isIconic() ) {
        gtk_window_minimize(window);
    }
}

MouseEvent Gtk4System::mouseEvent(double x, double y, guint button,
                                  GdkModifierType state)
{
    MouseEvent event;
    event.setX(static_cast<int>(x));
    event.setY(static_cast<int>(y));
    event.setButton(static_cast<int>(button));
    int modifiers = 0;
    if ( state & GDK_CONTROL_MASK ) modifiers |= MouseEvent::CTRL_DOWN_MASK;
    if ( state & GDK_BUTTON1_MASK ) modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
    if ( state & GDK_BUTTON2_MASK ) modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
    if ( state & GDK_BUTTON3_MASK ) modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
    event.setModifiers(modifiers);
    return event;
}

KeyEvent Gtk4System::keyEvent(guint keyval, GdkModifierType state)
{
    KeyEvent event;
    int code = KeyEvent::KEY_NONE;
    gunichar unicode = gdk_keyval_to_unicode(keyval);
    if ( unicode >= 'a' && unicode <= 'z' ) {
        code = KeyEvent::KEY_a + static_cast<int>(unicode - 'a');
    }
    else if ( unicode >= 'A' && unicode <= 'Z' ) {
        code = KeyEvent::KEY_A + static_cast<int>(unicode - 'A');
    }
    else if ( unicode >= '0' && unicode <= '9' ) {
        code = KeyEvent::KEY_0 + static_cast<int>(unicode - '0');
    }
    else if ( keyval >= GDK_KEY_F1 && keyval <= GDK_KEY_F12 ) {
        code = KeyEvent::KEY_F1 + static_cast<int>(keyval - GDK_KEY_F1);
    }
    else {
        switch ( keyval ) {
        case GDK_KEY_Escape: code = KeyEvent::KEY_ESC; break;
        case GDK_KEY_Delete: code = KeyEvent::KEY_DELETE; break;
        case GDK_KEY_BackSpace: code = KeyEvent::KEY_BACKSPACE; break;
        case GDK_KEY_Return: code = KeyEvent::KEY_ENTER; break;
        case GDK_KEY_Tab: code = KeyEvent::KEY_TAB; break;
        case GDK_KEY_Left: code = KeyEvent::KEY_LEFT; break;
        case GDK_KEY_Right: code = KeyEvent::KEY_RIGHT; break;
        case GDK_KEY_Up: code = KeyEvent::KEY_UP; break;
        case GDK_KEY_Down: code = KeyEvent::KEY_DOWN; break;
        case GDK_KEY_Home: code = KeyEvent::KEY_HOME; break;
        case GDK_KEY_End: code = KeyEvent::KEY_END; break;
        case GDK_KEY_Page_Up: code = KeyEvent::KEY_PAGEUP; break;
        case GDK_KEY_Page_Down: code = KeyEvent::KEY_PAGEDOWN; break;
        case GDK_KEY_Insert: code = KeyEvent::KEY_INSERT; break;
        case GDK_KEY_minus: code = KeyEvent::KEY_MINUS; break;
        case GDK_KEY_equal: code = KeyEvent::KEY_EQUALS; break;
        case GDK_KEY_period: code = KeyEvent::KEY_PERIOD; break;
        case GDK_KEY_comma: code = KeyEvent::KEY_COMMA; break;
        case GDK_KEY_semicolon: code = KeyEvent::KEY_SEMICOLON; break;
        case GDK_KEY_apostrophe: code = KeyEvent::KEY_APOSTROPHE; break;
        case GDK_KEY_grave: code = KeyEvent::KEY_GRAVE; break;
        case GDK_KEY_bracketleft: code = KeyEvent::KEY_LEFTBRACKET; break;
        case GDK_KEY_bracketright: code = KeyEvent::KEY_RIGHTBRACKET; break;
        case GDK_KEY_backslash: code = KeyEvent::KEY_BACKSLASH; break;
        case GDK_KEY_slash: code = KeyEvent::KEY_SLASH; break;
        case GDK_KEY_KP_Equal: code = KeyEvent::KEY_NUMEQUALS; break;
        case GDK_KEY_Pause: code = KeyEvent::KEY_PAUSE; break;
        case GDK_KEY_Scroll_Lock: code = KeyEvent::KEY_SCROLLLOCK; break;
        case GDK_KEY_space: code = KeyEvent::KEY_SPACE; break;
        default: break;
        }
    }

    event.setKeycode(code);
    event.setUnicodeId(unicode <= 0x7f ? static_cast<char>(unicode) : 0);
    event.setModifierMask(0);
    if ( state & GDK_CONTROL_MASK ) event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_CTRL));
    if ( state & GDK_ALT_MASK ) event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_ALT));
    if ( state & GDK_SHIFT_MASK ) event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_SHIFT));
    return event;
}
