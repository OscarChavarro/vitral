#ifndef __OPEN_GL_1_VGA_TEXT_SCREEN_DUMP_RENDERER__
#define __OPEN_GL_1_VGA_TEXT_SCREEN_DUMP_RENDERER__

class RGBImageUncompressed;
class VgaFont;
class VgaTextScreenDump;

/**
Draws a `VgaTextScreenDump` over a viewport: the image that
`VgaTextScreenDump::computeImage` gives, scaled by the largest whole factor
that fits in the viewport (`getScale`), centered, and with the nearest texel,
so that each pixel of the screen of text is a square of the same size. The
image is computed again only when the screen or the font change. The state
of OpenGL it changes is restored. It draws with the fixed function pipeline.

C++ counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4VgaTextScreenDumpRenderer`. C++ port notes:
the screen and the font are not owned, and are told apart by their
addresses, as Java tells them by their references; the destructor deletes
the image, but its texture only goes with `disposeGlResources`.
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
    @param inDump the screen of text
    @param inFont the font of its characters
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const VgaTextScreenDump* inDump, const VgaFont* inFont,
              int viewportStartX, int viewportStartY, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the texture of the image.
    PRE: the OpenGL context that created it is current.
    */
    void disposeGlResources();
};

#endif
