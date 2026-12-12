#ifndef __OPN_GL_1_VGA_TEXT_SCR_RNDR__
#define __OPN_GL_1_VGA_TEXT_SCR_RNDR__

#include "vsdk/toolkit/common/VSDK.h"

class RGBImageUncompressed;
class VgaFont;
class VgaTextScreenDump;

/**
Draws a `VgaTextScreenDump` over a viewport: the image that
`VgaTextScreenDump::computeImage` gives, scaled by the largest whole factor
that fits in the viewport (`getScale`), centered, and with the nearest pixel,
so that each pixel of the screen of text is a square of the same size. The
image is computed again only when the screen or the font change. The state
of OpenGL it changes is restored.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4VgaTextScreenDumpRenderer`. The textures of
OpenGL 1.2 have sizes that are powers of two, and an image of 640 x 400
uploaded as one is scaled by GLU (`OpenGL1RGBImageUncompressedRenderer`),
which blurs its pixels; so the image is drawn with `glDrawPixels` and a whole
`glPixelZoom` instead of a textured quad, which gives the same pixels
without a texture. The image (some 750 KB) is the only copy of the screen.
*/
class OpenGL1VgaTextScreenDumpRenderer {
private:
    const VgaTextScreenDump* dump;
    const VgaFont* font;
    RGBImageUncompressed* image;

    OpenGL1VgaTextScreenDumpRenderer(const OpenGL1VgaTextScreenDumpRenderer& other);
    OpenGL1VgaTextScreenDumpRenderer& operator=(
        const OpenGL1VgaTextScreenDumpRenderer& other);

public:
    OpenGL1VgaTextScreenDumpRenderer();
    ~OpenGL1VgaTextScreenDumpRenderer();

    /**
    @param inDump the screen of text (not owned)
    @param inFont the font of its characters (not owned)
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const VgaTextScreenDump* inDump, const VgaFont* inFont,
              int viewportStartX, int viewportStartY,
              int viewportWidth, int viewportHeight);

    /**
    Releases the image of the screen (C++ port note: it has no texture).
    */
    void disposeGlResources();
};

#endif
