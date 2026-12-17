#ifndef __OPEN_GL_4_DOOM_BSP_LEAF_RENDERER__
#define __OPEN_GL_4_DOOM_BSP_LEAF_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class Camera;
class DoomBspLeafBoundary;
class DoomMap;
class LabelImageProvider;

/**
The OpenGL 4 member of the family of the `DoomBspLeafRenderer`s
(`WebGLDoomBspLeafRenderer`, `OpenGL4DoomBspLeafRenderer`,
`OpenGL1DoomBspLeafRenderer`).

Draws leaves of the BSP of a map of the Doom engine (sub sectors) in the scene
of the map: the dashed openings and the walls with their marks that
`DoomBspLeafPainter` makes, with `OpenGL4Gizmo3DDrawListRenderer`, and over
the whole view their names, the numbers of the line segments and the nodes of
the openings of a leaf alone, and its table in the upper left corner, with
`OpenGL4Gizmo2DDrawListRenderer`, with the GL4 core pipeline. The figures are drawn
without the depth test, in the order the painter adds their parts, so that
they are over what was drawn before and the walls are over the openings.

C++ port of TypeScript's `WebGLDoomBspLeafRenderer`.
*/
class OpenGL4DoomBspLeafRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL4DoomBspLeafRenderer(const OpenGL4DoomBspLeafRenderer& other);
    OpenGL4DoomBspLeafRenderer& operator=(
        const OpenGL4DoomBspLeafRenderer& other);

public:
    /**
    @param provider rasterizer of the names, the numbers and the rows of the
    table (not owned)
    */
    explicit OpenGL4DoomBspLeafRenderer(LabelImageProvider* provider);

    /**
    Draws leaves of a map.
    PRE: an OpenGL 4 context is current.
    @param boundaries the boundaries of the leaves to draw
    @param alone whether there is one leaf alone, with wide strokes, its
    numbers and its table, or the leaves are drawn among the others, thin;
    each one on the floor of its sector (DoomBspLeafPainter::getFigureHeight)
    @param selectedLineSegment a line segment of a leaf alone whose row of the
    table is white, or -1 for none
    */
    void draw(Camera* camera, const DoomMap& map,
              const java::ArrayList<const DoomBspLeafBoundary*>& boundaries,
              bool alone, int selectedLineSegment = -1);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
