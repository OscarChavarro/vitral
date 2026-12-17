#ifndef __OPEN_GL_4_DOOM_SECTOR_REACH_PAIR_RENDERER__
#define __OPEN_GL_4_DOOM_SECTOR_REACH_PAIR_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class DoomSectorReachPair;
class LabelImageProvider;

/**
The OpenGL 4 member of the family of the `DoomSectorReachPairRenderer`s
(`WebGLDoomSectorReachPairRenderer`, `OpenGL4DoomSectorReachPairRenderer`,
`OpenGL1DoomSectorReachPairRenderer`).

Draws a cell of the REJECT matrix of a map of the Doom engine in the HUD: the
rows of `DoomSectorReachPairPainter` (its two sectors and what its bit says)
in the upper left corner of the view, with `OpenGL4Gizmo2DDrawListRenderer`.
The sight line between both sectors goes in the scene, with
`OpenGL4DoomMapLineRenderer`.

C++ port of TypeScript's `WebGLDoomSectorReachPairRenderer`, with the
GL4 core pipeline.
*/
class OpenGL4DoomSectorReachPairRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer labelRenderer;
    Gizmo2DDrawList labels;

    OpenGL4DoomSectorReachPairRenderer(
        const OpenGL4DoomSectorReachPairRenderer& other);
    OpenGL4DoomSectorReachPairRenderer& operator=(
        const OpenGL4DoomSectorReachPairRenderer& other);

public:
    /**
    @param provider rasterizer of the rows (not owned)
    */
    explicit OpenGL4DoomSectorReachPairRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 4 context is current.
    @param pair the cell of the matrix
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomSectorReachPair& pair, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the textures of the rows.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
