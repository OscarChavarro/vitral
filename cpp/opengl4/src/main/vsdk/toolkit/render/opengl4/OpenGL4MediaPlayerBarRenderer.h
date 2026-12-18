#ifndef __OPEN_GL_4_MEDIA_PLAYER_BAR_RENDERER__
#define __OPEN_GL_4_MEDIA_PLAYER_BAR_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class LabelImageProvider;
class MediaPlayerBar;

/**
Draws a `MediaPlayerBar` over a surface, as a HUD, the OpenGL 4 member of the family of the
`MediaPlayerBarRenderer`s: the scene of the bar, each body that it shows a `PolyhedralBoundedSolid` drawn with
`OpenGL4PolyhedralBoundedSolidRenderer` with its material and its placement, seen by the orthogonal camera of the
bar, in the view of the bar, over what the surface shows (only the depth buffer of the view is cleared first,
there is no background), and the texts of `MediaPlayerBarPainter` at its right. The surface starts at its lower
left corner.

C++ port note: counterpart of the `WebGLMediaPlayerBarRenderer` of the TypeScript port.
*/
class OpenGL4MediaPlayerBarRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer textRenderer;
    Gizmo2DDrawList list;

    OpenGL4MediaPlayerBarRenderer(const OpenGL4MediaPlayerBarRenderer& other);
    OpenGL4MediaPlayerBarRenderer& operator=(const OpenGL4MediaPlayerBarRenderer& other);

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL4MediaPlayerBarRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 4 context is current.
    @param bar the bar, reshaped to the surface
    @param surfaceWidth width of the surface, in pixels
    @param surfaceHeight height of the surface, in pixels
    */
    void draw(const MediaPlayerBar& bar, int surfaceWidth, int surfaceHeight);

    /**
    Deletes the textures of the labels. PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
