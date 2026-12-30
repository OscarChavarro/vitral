#ifndef __VITRAL_FRAMEBUFFER_PAINTER__
#define __VITRAL_FRAMEBUFFER_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"

class Framebuffer;
class FramebufferTheme;

// Motif style drawing primitives shared by the framebuffer controls.
class FramebufferPainter {
public:
    FramebufferPainter(Framebuffer &surface, const FramebufferTheme &theme);

    // Shadows of theme.shadowThickness pixels inside the rectangle: light on the top and left edges when raised,
    // on the bottom and right edges when sunken. A flat theme draws a one pixel outline instead.
    void bevel(int x, int y, int width, int height, BOOLEAN raised, BOOLEAN active);
    // The rectangle filled with the face color, then its bevel.
    void panel(int x, int y, int width, int height, BOOLEAN raised, BOOLEAN active);
    // An etched horizontal separator two pixels high.
    void separator(int x, int y, int width);
    // Text with the first occurrence of its mnemonic underlined; disabled text is etched.
    /// BORROW: `textRef`: valid during the call; never deleted here.
    void label(int x, int y, const char *textRef, char mnemonic, BOOLEAN enabled, BOOLEAN armed);
    // A raised triangle pointing right, as on Motif cascade buttons.
    void cascadeArrow(int x, int y, int size, BOOLEAN armed);
    // A Motif check box: sunken and filled when checked.
    void toggle(int x, int y, int size, BOOLEAN checked);

private:
    /// BORROW: surface of the caller; must outlive this object; never deleted here.
    Framebuffer &surface;
    /// BORROW: theme of the caller; must outlive this object; never deleted here.
    const FramebufferTheme &theme;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    static int mnemonicOffset(const char *textRef, char mnemonic);
};

#endif
