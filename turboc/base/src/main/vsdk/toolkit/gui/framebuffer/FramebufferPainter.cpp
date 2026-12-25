#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferPainter.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"

FramebufferPainter::FramebufferPainter(Framebuffer &target, const FramebufferTheme &style)
    : surface(target), theme(style)
{
}

void
FramebufferPainter::bevel(int x, int y, int width, int height, BOOLEAN raised, BOOLEAN active)
{
    if ( !theme.isShaded() ) {
        surface.rectangle(x, y, width, height, theme.getOutline());
        return;
    }
    unsigned long light = active ? theme.getActiveLight() : theme.getLight();
    unsigned long dark = active ? theme.getActiveShadow() : theme.getShadow();
    unsigned long topLeft = raised ? light : dark;
    unsigned long bottomRight = raised ? dark : light;
    int i;
    for ( i = 0; i < theme.getShadowThickness() && 2 * i < width && 2 * i < height; i++ ) {
        int right = x + width - 1 - i;
        int bottom = y + height - 1 - i;
        surface.line(x + i, y + i, right - 1, y + i, topLeft);
        surface.line(x + i, y + i, x + i, bottom - 1, topLeft);
        surface.line(x + i + 1, bottom, right, bottom, bottomRight);
        surface.line(right, y + i + 1, right, bottom, bottomRight);
    }
}

void
FramebufferPainter::panel(int x, int y, int width, int height, BOOLEAN raised, BOOLEAN active)
{
    surface.fillRectangle(x, y, width, height, active ? theme.getActiveFace() : theme.getFace());
    bevel(x, y, width, height, raised, active);
}

void
FramebufferPainter::separator(int x, int y, int width)
{
    if ( !theme.isShaded() ) {
        surface.line(x, y, x + width - 1, y, theme.getOutline());
        return;
    }
    surface.line(x, y, x + width - 1, y, theme.getShadow());
    surface.line(x, y + 1, x + width - 1, y + 1, theme.getLight());
}

int
FramebufferPainter::mnemonicOffset(const char *textRef, char mnemonic)
{
    if ( !mnemonic || (unsigned char)mnemonic >= 0x80 ) {
        return -1;
    }
    char lower = mnemonic >= 'A' && mnemonic <= 'Z' ? (char)(mnemonic - 'A' + 'a') : mnemonic;
    int fallback = -1;
    int i;
    for ( i = 0; textRef[i]; i++ ) {
        if ( textRef[i] == mnemonic ) {
            return i;
        }
        char c = textRef[i] >= 'A' && textRef[i] <= 'Z' ? (char)(textRef[i] - 'A' + 'a') : textRef[i];
        if ( fallback < 0 && c == lower ) {
            fallback = i;
        }
    }
    return fallback;
}

void
FramebufferPainter::label(int x, int y, const char *textRef, char mnemonic, BOOLEAN enabled, BOOLEAN armed)
{
    unsigned long color = armed ? theme.getArmedText() : theme.getText();
    if ( !enabled && theme.isShaded() ) {
        surface.text(x + 1, y + 1, textRef, theme.getLight());
        color = theme.getDisabledText();
    }
    surface.text(x, y, textRef, color);
    int offset = mnemonicOffset(textRef, mnemonic);
    if ( offset < 0 || !enabled ) {
        return;
    }
    int left = x + surface.textWidth(textRef, offset);
    int baseline = y + surface.fontHeight() - 2;
    surface.line(left, baseline, left + surface.fontWidth() - 2, baseline, color);
}

void
FramebufferPainter::cascadeArrow(int x, int y, int size, BOOLEAN armed)
{
    int column;
    if ( !theme.isShaded() ) {
        unsigned long color = armed ? theme.getArmedText() : theme.getText();
        for ( column = 0; column < size / 2 + 1; column++ ) {
            surface.line(x + column, y + column, x + column, y + size - 1 - column, color);
        }
        return;
    }
    int half = size / 2;
    for ( column = 0; column <= half; column++ ) {
        surface.line(x + column, y + column, x + column, y + size - 1 - column, theme.getShadow());
    }
    surface.line(x, y, x, y + size - 1, theme.getLight());
    surface.line(x, y, x + half, y + half, theme.getLight());
    surface.line(x + 1, y + size - 1, x + half, y + size - 1 - half, theme.getOutline());
}

void
FramebufferPainter::toggle(int x, int y, int size, BOOLEAN checked)
{
    if ( !theme.isShaded() ) {
        surface.rectangle(x, y, size, size, theme.getOutline());
        if ( checked ) {
            surface.fillRectangle(x + 2, y + 2, size - 4, size - 4, theme.getText());
        }
        return;
    }
    surface.fillRectangle(x, y, size, size, checked ? theme.getShadow() : theme.getFace());
    bevel(x, y, size, size, !checked, FALSE);
}
