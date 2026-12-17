#ifndef __OPEN_GL_1_DOOM_SECTOR_REACH_PAIR_RENDERER__
#define __OPEN_GL_1_DOOM_SECTOR_REACH_PAIR_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomSectorReachPair;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomSectorReachPairRenderer`s
(`WebGLDoomSectorReachPairRenderer`, `OpenGL4DoomSectorReachPairRenderer`,
`OpenGL1DoomSectorReachPairRenderer`).

Draws a cell of the REJECT matrix of a map of the Doom engine in the HUD: the
rows of `DoomSectorReachPairPainter` (its two sectors and what its bit says)
in the upper left corner of the view, with `OpenGL1Gizmo2DDrawListRenderer`.
The sight line between both sectors goes in the scene, with
`OpenGL1DoomMapLineRenderer`.

C++ port of TypeScript's `WebGLDoomSectorReachPairRenderer`, with the
OpenGL 1 fixed function pipeline.
*/
class OpenGL1DoomSectorReachPairRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo2DDrawList labels;

    OpenGL1DoomSectorReachPairRenderer(
        const OpenGL1DoomSectorReachPairRenderer& other);
    OpenGL1DoomSectorReachPairRenderer& operator=(
        const OpenGL1DoomSectorReachPairRenderer& other);

public:
    /**
    @param provider rasterizer of the rows (not owned)
    */
    explicit OpenGL1DoomSectorReachPairRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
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
