#ifndef __VITRAL_FRAMEBUFFER_THEME__
#define __VITRAL_FRAMEBUFFER_THEME__

#include <stdint.h>

class Framebuffer;

// Colors (0xRRGGBB) and metrics of the framebuffer GUI. Shaded themes draw Motif style three-dimensional shadows;
// flat themes draw one pixel outlines and show the armed menu entry in inverse video.
class FramebufferTheme {
private:
    uint32_t desktop;
    uint32_t face;
    uint32_t light;
    uint32_t shadow;
    uint32_t outline;
    uint32_t activeFace;
    uint32_t activeLight;
    uint32_t activeShadow;
    uint32_t text;
    uint32_t disabledText;
    uint32_t armedFace;
    uint32_t armedText;
    bool shaded;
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
    int colors(uint32_t *outRef, int size) const;

    uint32_t getDesktop() const { return desktop; }
    uint32_t getFace() const { return face; }
    uint32_t getLight() const { return light; }
    uint32_t getShadow() const { return shadow; }
    uint32_t getOutline() const { return outline; }
    uint32_t getActiveFace() const { return activeFace; }
    uint32_t getActiveLight() const { return activeLight; }
    uint32_t getActiveShadow() const { return activeShadow; }
    uint32_t getText() const { return text; }
    uint32_t getDisabledText() const { return disabledText; }
    uint32_t getArmedFace() const { return armedFace; }
    uint32_t getArmedText() const { return armedText; }
    bool isShaded() const { return shaded; }
    int getShadowThickness() const { return shadowThickness; }
};

#endif
