#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "GlfwSystem.h"
#include <cstdio>
#include <cstring>
#include <GLFW/glfw3.h>
#ifdef VITRAL_GLFW_WITH_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#endif
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageComposer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#if !defined(_WIN32) && !defined(__APPLE__)
#include <stdlib.h>
#endif

void
GlfwSystem::prepareInitialization(const WindowSystemOptions &options) {
    if ( !options.isDisplayGiven() ) {
        return;
    }
#if !defined(_WIN32) && !defined(__APPLE__)
    setenv("DISPLAY", options.getDisplayName().c_str(), 1);
#ifdef GLFW_PLATFORM_X11
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
#else
    Logger::reportMessage("GlfwSystem", Logger::WARNING, "prepareInitialization",
        "option '-display' is not supported on this window system, ignored");
#endif
}

GLFWwindow*
GlfwSystem::createWindow(const WindowSystemOptions &options, GLFWwindow *share) {
    const int width = options.getWindowWidth();
    const int height = options.getWindowHeight();
    GLFWwindow *window = glfwCreateWindow(width, height, options.getTitle().c_str(), nullptr, share);
    if ( window == nullptr ) {
        return nullptr;
    }
    const WindowGeometry &geometry = options.getGeometry();
    if ( geometry.isPositionGiven() ) {
        int x = 0;
        int y = 0;
        glfwGetWindowPos(window, &x, &y);
        GLFWmonitor *monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = monitor != nullptr ? glfwGetVideoMode(monitor) : nullptr;
        const int screenWidth = mode != nullptr ? mode->width : width;
        const int screenHeight = mode != nullptr ? mode->height : height;
        glfwSetWindowPos(window, geometry.resolveX(screenWidth, width, x), geometry.resolveY(screenHeight, height, y));
    }
    if ( options.isIconic() ) {
        glfwIconifyWindow(window);
    }
    return window;
}
#ifdef __APPLE__
#define GLFW_INCLUDE_GLCOREARB
#endif
KeyEvent GlfwSystem::glfw2vsdkKeyEvent(int glfwKey, int glfwMods) {
    KeyEvent event;

    if (glfwMods & GLFW_MOD_SHIFT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_SHIFT));
    }
    if (glfwMods & GLFW_MOD_CONTROL) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_CTRL));
    }
    if (glfwMods & GLFW_MOD_ALT) {
        event.setModifierMask(event.getModifierMask() | (KeyEvent::MASK_ALT));
    }

    switch (glfwKey) {
        case GLFW_KEY_ESCAPE:
            event.setKeycode(KeyEvent::KEY_ESC);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_BACKSPACE:
            event.setKeycode(KeyEvent::KEY_BACKSPACE);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_TAB:
            event.setKeycode(KeyEvent::KEY_TAB);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_ENTER:
            event.setKeycode(KeyEvent::KEY_ENTER);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_SPACE:
            event.setKeycode(KeyEvent::KEY_SPACE);
            event.setUnicodeId(' ');
            break;

        case GLFW_KEY_A:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_A : KeyEvent::KEY_a);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'A' : 'a');
            break;
        case GLFW_KEY_B:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_B : KeyEvent::KEY_b);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'B' : 'b');
            break;
        case GLFW_KEY_C:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_C : KeyEvent::KEY_c);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'C' : 'c');
            break;
        case GLFW_KEY_D:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_D : KeyEvent::KEY_d);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'D' : 'd');
            break;
        case GLFW_KEY_E:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_E : KeyEvent::KEY_e);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'E' : 'e');
            break;
        case GLFW_KEY_F:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_F : KeyEvent::KEY_f);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'F' : 'f');
            break;
        case GLFW_KEY_G:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_G : KeyEvent::KEY_g);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'G' : 'g');
            break;
        case GLFW_KEY_H:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_H : KeyEvent::KEY_h);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'H' : 'h');
            break;
        case GLFW_KEY_I:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_I : KeyEvent::KEY_i);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'I' : 'i');
            break;
        case GLFW_KEY_J:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_J : KeyEvent::KEY_j);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'J' : 'j');
            break;
        case GLFW_KEY_K:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_K : KeyEvent::KEY_k);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'K' : 'k');
            break;
        case GLFW_KEY_L:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_L : KeyEvent::KEY_l);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'L' : 'l');
            break;
        case GLFW_KEY_M:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_M : KeyEvent::KEY_m);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'M' : 'm');
            break;
        case GLFW_KEY_N:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_N : KeyEvent::KEY_n);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'N' : 'n');
            break;
        case GLFW_KEY_O:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_O : KeyEvent::KEY_o);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'O' : 'o');
            break;
        case GLFW_KEY_P:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_P : KeyEvent::KEY_p);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'P' : 'p');
            break;
        case GLFW_KEY_Q:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_Q : KeyEvent::KEY_q);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'Q' : 'q');
            break;
        case GLFW_KEY_R:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_R : KeyEvent::KEY_r);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'R' : 'r');
            break;
        case GLFW_KEY_S:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_S : KeyEvent::KEY_s);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'S' : 's');
            break;
        case GLFW_KEY_T:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_T : KeyEvent::KEY_t);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'T' : 't');
            break;
        case GLFW_KEY_U:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_U : KeyEvent::KEY_u);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'U' : 'u');
            break;
        case GLFW_KEY_V:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_V : KeyEvent::KEY_v);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'V' : 'v');
            break;
        case GLFW_KEY_W:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_W : KeyEvent::KEY_w);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'W' : 'w');
            break;
        case GLFW_KEY_X:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_X : KeyEvent::KEY_x);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'X' : 'x');
            break;
        case GLFW_KEY_Y:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_Y : KeyEvent::KEY_y);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'Y' : 'y');
            break;
        case GLFW_KEY_Z:
            event.setKeycode((glfwMods & GLFW_MOD_SHIFT) ? KeyEvent::KEY_Z : KeyEvent::KEY_z);
            event.setUnicodeId((glfwMods & GLFW_MOD_SHIFT) ? 'Z' : 'z');
            break;

        case GLFW_KEY_0:
            event.setKeycode(KeyEvent::KEY_0);
            event.setUnicodeId('0');
            break;
        case GLFW_KEY_1:
            event.setKeycode(KeyEvent::KEY_1);
            event.setUnicodeId('1');
            break;
        case GLFW_KEY_2:
            event.setKeycode(KeyEvent::KEY_2);
            event.setUnicodeId('2');
            break;
        case GLFW_KEY_3:
            event.setKeycode(KeyEvent::KEY_3);
            event.setUnicodeId('3');
            break;
        case GLFW_KEY_4:
            event.setKeycode(KeyEvent::KEY_4);
            event.setUnicodeId('4');
            break;
        case GLFW_KEY_5:
            event.setKeycode(KeyEvent::KEY_5);
            event.setUnicodeId('5');
            break;
        case GLFW_KEY_6:
            event.setKeycode(KeyEvent::KEY_6);
            event.setUnicodeId('6');
            break;
        case GLFW_KEY_7:
            event.setKeycode(KeyEvent::KEY_7);
            event.setUnicodeId('7');
            break;
        case GLFW_KEY_8:
            event.setKeycode(KeyEvent::KEY_8);
            event.setUnicodeId('8');
            break;
        case GLFW_KEY_9:
            event.setKeycode(KeyEvent::KEY_9);
            event.setUnicodeId('9');
            break;
        case GLFW_KEY_PERIOD:
            event.setKeycode(KeyEvent::KEY_PERIOD);
            event.setUnicodeId('.');
            break;
        case GLFW_KEY_COMMA:
            event.setKeycode(KeyEvent::KEY_COMMA);
            event.setUnicodeId(',');
            break;
        case GLFW_KEY_MINUS:
            event.setKeycode(KeyEvent::KEY_MINUS);
            event.setUnicodeId('-');
            break;
        case GLFW_KEY_EQUAL:
            event.setKeycode(KeyEvent::KEY_EQUALS);
            event.setUnicodeId('=');
            break;
        case GLFW_KEY_SEMICOLON:
            event.setKeycode(KeyEvent::KEY_SEMICOLON);
            event.setUnicodeId(';');
            break;
        case GLFW_KEY_APOSTROPHE:
            event.setKeycode(KeyEvent::KEY_APOSTROPHE);
            event.setUnicodeId('\'');
            break;
        case GLFW_KEY_GRAVE_ACCENT:
            event.setKeycode(KeyEvent::KEY_GRAVE);
            event.setUnicodeId('`');
            break;
        case GLFW_KEY_LEFT_BRACKET:
            event.setKeycode(KeyEvent::KEY_LEFTBRACKET);
            event.setUnicodeId('[');
            break;
        case GLFW_KEY_RIGHT_BRACKET:
            event.setKeycode(KeyEvent::KEY_RIGHTBRACKET);
            event.setUnicodeId(']');
            break;
        case GLFW_KEY_BACKSLASH:
            event.setKeycode(KeyEvent::KEY_BACKSLASH);
            event.setUnicodeId('\\');
            break;
        case GLFW_KEY_WORLD_1:
            event.setKeycode(KeyEvent::KEY_NONUSBACKSLASH);
            event.setUnicodeId('\\');
            break;
        case GLFW_KEY_SLASH:
            event.setKeycode(KeyEvent::KEY_SLASH);
            event.setUnicodeId('/');
            break;
        case GLFW_KEY_PAUSE:
            event.setKeycode(KeyEvent::KEY_PAUSE);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_SCROLL_LOCK:
            event.setKeycode(KeyEvent::KEY_SCROLLLOCK);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;

        case GLFW_KEY_F1:
            event.setKeycode(KeyEvent::KEY_F1);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F2:
            event.setKeycode(KeyEvent::KEY_F2);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F3:
            event.setKeycode(KeyEvent::KEY_F3);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F4:
            event.setKeycode(KeyEvent::KEY_F4);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F5:
            event.setKeycode(KeyEvent::KEY_F5);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F6:
            event.setKeycode(KeyEvent::KEY_F6);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F7:
            event.setKeycode(KeyEvent::KEY_F7);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F8:
            event.setKeycode(KeyEvent::KEY_F8);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F9:
            event.setKeycode(KeyEvent::KEY_F9);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F10:
            event.setKeycode(KeyEvent::KEY_F10);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F11:
            event.setKeycode(KeyEvent::KEY_F11);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_F12:
            event.setKeycode(KeyEvent::KEY_F12);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;

        case GLFW_KEY_UP:
            event.setKeycode(KeyEvent::KEY_UP);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_DOWN:
            event.setKeycode(KeyEvent::KEY_DOWN);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_LEFT:
            event.setKeycode(KeyEvent::KEY_LEFT);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_RIGHT:
            event.setKeycode(KeyEvent::KEY_RIGHT);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;

        case GLFW_KEY_HOME:
            event.setKeycode(KeyEvent::KEY_HOME);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_END:
            event.setKeycode(KeyEvent::KEY_END);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_PAGE_UP:
            event.setKeycode(KeyEvent::KEY_PAGEUP);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_PAGE_DOWN:
            event.setKeycode(KeyEvent::KEY_PAGEDOWN);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_INSERT:
            event.setKeycode(KeyEvent::KEY_INSERT);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
        case GLFW_KEY_DELETE:
            event.setKeycode(KeyEvent::KEY_DELETE);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;

        default:
            event.setKeycode(KeyEvent::KEY_NONE);
            event.setUnicodeId(KeyEvent::KEY_NONE);
            break;
    }

    return event;
}

KeyEvent GlfwSystem::glfw2vsdkSpecialKeyEvent(int glfwKey, int glfwMods) {
    return glfw2vsdkKeyEvent(glfwKey, glfwMods);
}

MouseEvent GlfwSystem::glfw2vsdkMouseEvent(int glfwButton, int glfwAction, double x, double y) {
    MouseEvent event;
    event.setX((int)x);
    event.setY((int)y);

    switch (glfwButton) {
        case GLFW_MOUSE_BUTTON_LEFT:
            event.setButton(MouseEvent::BUTTON1);
            break;
        case GLFW_MOUSE_BUTTON_MIDDLE:
            event.setButton(MouseEvent::BUTTON2);
            break;
        case GLFW_MOUSE_BUTTON_RIGHT:
            event.setButton(MouseEvent::BUTTON3);
            break;
        default:
            event.setButton(0);
            break;
    }

    int modifiers = 0;
    if (glfwAction == GLFW_PRESS) {
        switch (glfwButton) {
            case GLFW_MOUSE_BUTTON_LEFT:
                modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
                break;
            case GLFW_MOUSE_BUTTON_MIDDLE:
                modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
                break;
            case GLFW_MOUSE_BUTTON_RIGHT:
                modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
                break;
        }
    }
    event.setModifiers(modifiers);

    return event;
}

MouseEvent GlfwSystem::glfw2vsdkMotionEvent(double x, double y) {
    MouseEvent event;
    event.setX((int)x);
    event.setY((int)y);
    return event;
}

MouseEvent GlfwSystem::glfw2vsdkWheelEvent(double xoffset, double yoffset) {
    MouseEvent event;
    event.setClicks((int)yoffset);
    return event;
}

//===========================================================================
//= Text labels                                                             =
//===========================================================================

#ifdef VITRAL_GLFW_WITH_FREETYPE
namespace {

/**
Sans serif fonts tried in order: Java asks AWT for "Arial", so its metric
compatible substitutes come first, and the font distributed with VitralSDK
(seen from the testsuite and application folders) is the last resort.
*/
const char* const LABEL_FONT_FILES[] = {
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "/Library/Fonts/Arial.ttf",
    "/usr/share/fonts/truetype/msttcorefonts/Arial.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "C:/Windows/Fonts/arial.ttf",
    "../../../../etc/fonts/notoSansLight.ttf",
    "../../../etc/fonts/notoSansLight.ttf",
    "../../etc/fonts/notoSansLight.ttf",
    "../etc/fonts/notoSansLight.ttf",
    "etc/fonts/notoSansLight.ttf"
};

/**
@return the FreeType face used for every label, loaded on first use, or
null when FreeType could not start or no font file was found
*/
FT_Face labelFace()
{
    static bool initialized = false;
    static FT_Library library = 0;
    static FT_Face face = 0;

    if ( initialized ) {
        return face;
    }
    initialized = true;
    if ( FT_Init_FreeType(&library) != 0 ) {
        library = 0;
        return 0;
    }
    const int n = sizeof(LABEL_FONT_FILES) / sizeof(LABEL_FONT_FILES[0]);
    for ( int i = 0; i < n && face == 0; i++ ) {
        if ( FT_New_Face(library, LABEL_FONT_FILES[i], 0, &face) != 0 ) {
            face = 0;
        }
    }
    if ( face == 0 ) {
        std::fprintf(stderr, "GlfwSystem: no font found for text labels\n");
    }
    return face;
}

} // namespace
#endif

RGBAImageUncompressed* GlfwSystem::calculateLabelImage(
    const char* text, const ColorRgb& color, int fontSize)
{
#ifdef VITRAL_GLFW_WITH_FREETYPE
    FT_Face face = labelFace();
    if ( face != 0 &&
         FT_Set_Pixel_Sizes(face, 0, java::Math::max(1, fontSize)) == 0 ) {
        const java::ArrayList<long> codePoints =
            LabelImageComposer::decodeUtf8(text,
                text != nullptr ? (long)std::strlen(text) : 0L);
        const int ascender = static_cast<int>((face->size->metrics.ascender + 63) >> 6);
        const int descender = static_cast<int>(-(face->size->metrics.descender >> 6));

        // First pass measures the text, second one draws its glyphs
        int textWidth = 0;
        for ( size_t i = 0; i < codePoints.size(); i++ ) {
            if ( FT_Load_Char(face, codePoints.get(i), FT_LOAD_DEFAULT) == 0 ) {
                textWidth += static_cast<int>((face->glyph->advance.x + 63) >> 6);
            }
        }
        const int width = LabelImageComposer::calculateLabelWidth(textWidth);
        const int height = LabelImageComposer::calculateLabelHeight(ascender, descender);
        java::ArrayList<int> coverage = java::Collections::nCopies<int>(width * height, 0);

        int penX = LabelImageComposer::MARGIN;
        const int baseline = LabelImageComposer::MARGIN + ascender;
        for ( size_t i = 0; i < codePoints.size(); i++ ) {
            if ( FT_Load_Char(face, codePoints.get(i), FT_LOAD_RENDER) != 0 ) {
                continue;
            }
            const FT_GlyphSlot glyph = face->glyph;
            const FT_Bitmap& bitmap = glyph->bitmap;
            LabelImageComposer::addGlyphCoverage(
                ArrayListStorage::data(coverage), width, height,
                bitmap.buffer, static_cast<int>(bitmap.width),
                static_cast<int>(bitmap.rows), bitmap.pitch,
                penX + glyph->bitmap_left, baseline - glyph->bitmap_top);
            penX += static_cast<int>((glyph->advance.x + 63) >> 6);
        }

        return LabelImageComposer::composeCoverageImage(
            ArrayListStorage::data(coverage), width, height, color);
    }
#else
    (void)text;
    (void)fontSize;
#endif

    char transparent[4] = {
        static_cast<char>(color.r() * 255.0),
        static_cast<char>(color.g() * 255.0),
        static_cast<char>(color.b() * 255.0),
        0
    };
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->setRawImage(1, 1, transparent);
    return image;
}
