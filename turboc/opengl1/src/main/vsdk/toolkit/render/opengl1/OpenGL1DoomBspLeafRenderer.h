#ifndef __OPN_GL_1_DOOM_BSP_LEAF_RNDR__
#define __OPN_GL_1_DOOM_BSP_LEAF_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class Camera;
class DoomBspLeafBoundary;
class DoomMap;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomBspLeafRenderer`s
(`WebGLDoomBspLeafRenderer`, `OpenGL1DoomBspLeafRenderer`).

Draws leaves of the BSP of a map of the Doom engine (sub sectors) in the scene
of the map: the dashed openings and the walls with their marks that
`DoomBspLeafPainter` makes, with `OpenGL1Gizmo3DDrawListRenderer`, and over
the whole view their names, the numbers of the line segments and the nodes of
the openings of a leaf alone, and its table in the upper left corner, with
`OpenGL1Gizmo2DDrawListRenderer`, with the fixed function pipeline. The
figures are drawn without the depth test, in the order the painter adds their
parts, so that they are over what was drawn before and the walls are over the
openings.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomBspLeafRenderer` of the TypeScript port.
*/
class OpenGL1DoomBspLeafRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL1DoomBspLeafRenderer(const OpenGL1DoomBspLeafRenderer& other);
    OpenGL1DoomBspLeafRenderer& operator=(
        const OpenGL1DoomBspLeafRenderer& other);

public:
    /**
    @param provider rasterizer of the names, the numbers and the rows of the
    table (not owned)
    */
    explicit OpenGL1DoomBspLeafRenderer(LabelImageProvider* provider);

    /**
    Draws leaves of a map over the whole viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param boundaries the boundaries of the leaves to draw
    @param alone whether there is one leaf alone, with wide strokes, its
    numbers and its table, or the leaves are drawn among the others, thin;
    each one on the floor of its sector
    (DoomBspLeafPainter::getFigureHeight)
    @param selectedLineSegment a line segment of a leaf alone whose row of
    the table is white, or -1 for none
    */
    void draw(Camera* camera, const DoomMap& map,
              const ArrayList<DoomBspLeafBoundary>& boundaries,
              BOOLEAN alone, long selectedLineSegment = -1);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
