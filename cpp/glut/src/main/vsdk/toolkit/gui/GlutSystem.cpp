#include "GlutSystem.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

void GlutSystem::initialize(const char *programName, const WindowSystemOptions &options)
{
    char *arguments[5];
    int count = 0;
    arguments[count++] = const_cast<char *>(programName);
    if (options.isDisplayGiven()) {
        arguments[count++] = const_cast<char *>("-display");
        arguments[count++] = const_cast<char *>(options.getDisplayName().c_str());
    }
    if (options.isIconic()) {
        arguments[count++] = const_cast<char *>("-iconic");
    }
    arguments[count] = nullptr;
    glutInit(&count, arguments);

    const int width = options.getWindowWidth();
    const int height = options.getWindowHeight();
    glutInitWindowSize(width, height);
    const WindowGeometry &geometry = options.getGeometry();
    if (geometry.isPositionGiven()) {
        const int screenWidth = glutGet(GLUT_SCREEN_WIDTH);
        const int screenHeight = glutGet(GLUT_SCREEN_HEIGHT);
        glutInitWindowPosition(geometry.resolveX(screenWidth, width, 0),
                               geometry.resolveY(screenHeight, height, 0));
    }
}

int GlutSystem::createWindow(const WindowSystemOptions &options)
{
    return glutCreateWindow(options.getTitle().c_str());
}
KeyEvent GlutSystem::glut2vsdkKeyEvent(unsigned char glutKey, int modifiers)
{
    KeyEvent event;

    if (modifiers & GLUT_ACTIVE_SHIFT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_SHIFT));
    }
    if (modifiers & GLUT_ACTIVE_CTRL) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_CTRL));
    }
    if (modifiers & GLUT_ACTIVE_ALT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_ALT));
    }

    event.setUnicodeId((char)glutKey);

    switch (glutKey) {
        case 27:  // ESC
            event.setKeycode(KeyEvent::KEY_ESC);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case 8:   // Backspace
            event.setKeycode(KeyEvent::KEY_BACKSPACE);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case 9:   // Tab
            event.setKeycode(KeyEvent::KEY_TAB);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case 10:  // Enter/newline
        case 13:  // Carriage return
            event.setKeycode(KeyEvent::KEY_ENTER);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case 32:  // Space
            event.setKeycode(KeyEvent::KEY_SPACE);
            break;
        case ',': event.setKeycode(KeyEvent::KEY_COMMA); break;
        case '.': event.setKeycode(KeyEvent::KEY_PERIOD); break;
        case '-': event.setKeycode(KeyEvent::KEY_MINUS); break;
        case '=': event.setKeycode(KeyEvent::KEY_EQUALS); break;
        case ';': event.setKeycode(KeyEvent::KEY_SEMICOLON); break;
        case '\'': event.setKeycode(KeyEvent::KEY_APOSTROPHE); break;
        case '`': event.setKeycode(KeyEvent::KEY_GRAVE); break;
        case '[': event.setKeycode(KeyEvent::KEY_LEFTBRACKET); break;
        case ']': event.setKeycode(KeyEvent::KEY_RIGHTBRACKET); break;
        case '\\': event.setKeycode(KeyEvent::KEY_BACKSLASH); break;
        case '/': event.setKeycode(KeyEvent::KEY_SLASH); break;
        case 'A': case 'B': case 'C': case 'D': case 'E':
        case 'F': case 'G': case 'H': case 'I': case 'J':
        case 'K': case 'L': case 'M': case 'N': case 'O':
        case 'P': case 'Q': case 'R': case 'S': case 'T':
        case 'U': case 'V': case 'W': case 'X': case 'Y': case 'Z':
            event.setKeycode(KeyEvent::KEY_A + (glutKey - 'A'));
            break;
        case 'a': case 'b': case 'c': case 'd': case 'e':
        case 'f': case 'g': case 'h': case 'i': case 'j':
        case 'k': case 'l': case 'm': case 'n': case 'o':
        case 'p': case 'q': case 'r': case 's': case 't':
        case 'u': case 'v': case 'w': case 'x': case 'y': case 'z':
            event.setKeycode(KeyEvent::KEY_a + (glutKey - 'a'));
            break;
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            event.setKeycode(KeyEvent::KEY_0 + (glutKey - '0'));
            break;
        default:
            event.setKeycode(KeyEvent::KEY_NONE);
            break;
    }

    return event;
}

KeyEvent GlutSystem::glut2vsdkSpecialKeyEvent(int glutSpecialKey, int modifiers)
{
    KeyEvent event;

    if (modifiers & GLUT_ACTIVE_SHIFT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_SHIFT));
    }
    if (modifiers & GLUT_ACTIVE_CTRL) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_CTRL));
    }
    if (modifiers & GLUT_ACTIVE_ALT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_ALT));
    }

    event.setUnicodeId(KeyEvent::KEY_NONE);

    switch (glutSpecialKey) {
        case GLUT_KEY_F1:
            event.setKeycode(KeyEvent::KEY_F1);
            break;
        case GLUT_KEY_F2:
            event.setKeycode(KeyEvent::KEY_F2);
            break;
        case GLUT_KEY_F3:
            event.setKeycode(KeyEvent::KEY_F3);
            break;
        case GLUT_KEY_F4:
            event.setKeycode(KeyEvent::KEY_F4);
            break;
        case GLUT_KEY_F5:
            event.setKeycode(KeyEvent::KEY_F5);
            break;
        case GLUT_KEY_F6:
            event.setKeycode(KeyEvent::KEY_F6);
            break;
        case GLUT_KEY_F7:
            event.setKeycode(KeyEvent::KEY_F7);
            break;
        case GLUT_KEY_F8:
            event.setKeycode(KeyEvent::KEY_F8);
            break;
        case GLUT_KEY_F9:
            event.setKeycode(KeyEvent::KEY_F9);
            break;
        case GLUT_KEY_F10:
            event.setKeycode(KeyEvent::KEY_F10);
            break;
        case GLUT_KEY_F11:
            event.setKeycode(KeyEvent::KEY_F11);
            break;
        case GLUT_KEY_F12:
            event.setKeycode(KeyEvent::KEY_F12);
            break;
        case GLUT_KEY_UP:
            event.setKeycode(KeyEvent::KEY_UP);
            break;
        case GLUT_KEY_DOWN:
            event.setKeycode(KeyEvent::KEY_DOWN);
            break;
        case GLUT_KEY_LEFT:
            event.setKeycode(KeyEvent::KEY_LEFT);
            break;
        case GLUT_KEY_RIGHT:
            event.setKeycode(KeyEvent::KEY_RIGHT);
            break;
        case GLUT_KEY_HOME:
            event.setKeycode(KeyEvent::KEY_HOME);
            break;
        case GLUT_KEY_END:
            event.setKeycode(KeyEvent::KEY_END);
            break;
        case GLUT_KEY_PAGE_UP:
            event.setKeycode(KeyEvent::KEY_PAGEUP);
            break;
        case GLUT_KEY_PAGE_DOWN:
            event.setKeycode(KeyEvent::KEY_PAGEDOWN);
            break;
        case GLUT_KEY_INSERT:
            event.setKeycode(KeyEvent::KEY_INSERT);
            break;
        default:
            event.setKeycode(KeyEvent::KEY_NONE);
            break;
    }

    return event;
}

MouseEvent GlutSystem::glut2vsdkMouseEvent(int button, int state, int x, int y)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);

    switch (button) {
        case GLUT_LEFT_BUTTON:
            event.setButton(MouseEvent::BUTTON1);
            break;
        case GLUT_MIDDLE_BUTTON:
            event.setButton(MouseEvent::BUTTON2);
            break;
        case GLUT_RIGHT_BUTTON:
            event.setButton(MouseEvent::BUTTON3);
            break;
        default:
            event.setButton(0);
            break;
    }

    int modifiers = 0;
    if (state == GLUT_DOWN) {
        switch (button) {
            case GLUT_LEFT_BUTTON:
                modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
                break;
            case GLUT_MIDDLE_BUTTON:
                modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
                break;
            case GLUT_RIGHT_BUTTON:
                modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
                break;
        }
    }
    event.setModifiers(modifiers);

    return event;
}

MouseEvent GlutSystem::glut2vsdkMotionEvent(int x, int y)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    return event;
}

MouseEvent GlutSystem::glut2vsdkWheelEvent(int wheel, int direction, int x, int y)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    event.setClicks(direction);
    return event;
}
