#ifndef __VITRAL_FRAMEBUFFER_THEME__
#define __VITRAL_FRAMEBUFFER_THEME__

#include "vsdk/toolkit/common/VSDK.h"

class Framebuffer;

// Colors (0xRRGGBB) and metrics of the framebuffer GUI. Shaded themes draw Motif style three-dimensional shadows;
// flat themes draw one pixel outlines and show the armed menu entry in inverse video.
class FramebufferTheme {
private:
    unsigned long desktop;
    unsigned long face;
    unsigned long light;
    unsigned long shadow;
    unsigned long outline;
    unsigned long activeFace;
    unsigned long activeLight;
    unsigned long activeShadow;
    unsigned long text;
    unsigned long disabledText;
    unsigned long armedFace;
    unsigned long armedText;
    BOOLEAN shaded;
    int shadowThickness;

public:
    // DECwindows on OSF/1: tan faces on a slate blue desktop.
    static FramebufferTheme decwindows(int shadowThickness);
    // White background and black lines and text.
    static FramebufferTheme monochrome();
    // The theme the surface can show: monochrome in 1 bit per pixel, DECwindows otherwise.
    static FramebufferTheme forSurface(const Framebuffer &surface);
    // The colors of the theme, so that palette backends can reserve their entries before drawing.
    /// BORROW: `outRef`: valid during the call; never deleted here.
    int colors(unsigned long *outRef, int size) const;

    unsigned long getDesktop() const { return desktop; }
    unsigned long getFace() const { return face; }
    unsigned long getLight() const { return light; }
    unsigned long getShadow() const { return shadow; }
    unsigned long getOutline() const { return outline; }
    unsigned long getActiveFace() const { return activeFace; }
    unsigned long getActiveLight() const { return activeLight; }
    unsigned long getActiveShadow() const { return activeShadow; }
    unsigned long getText() const { return text; }
    unsigned long getDisabledText() const { return disabledText; }
    unsigned long getArmedFace() const { return armedFace; }
    unsigned long getArmedText() const { return armedText; }
    BOOLEAN isShaded() const { return shaded; }
    int getShadowThickness() const { return shadowThickness; }
};

#endif
