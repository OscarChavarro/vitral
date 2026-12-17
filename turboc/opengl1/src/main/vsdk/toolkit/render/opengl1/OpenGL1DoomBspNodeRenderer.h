#ifndef __OPN_GL_1_DOOM_BSP_NODE_RNDR__
#define __OPN_GL_1_DOOM_BSP_NODE_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class Camera;
class ColorRgb;
class DoomBspNode;
class DoomBspPartitionLine;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomBspNodeRenderer`s
(`Jogl4DoomBspNodeRenderer`, `Jogl2DoomBspNodeRenderer`,
`WebGLDoomBspNodeRenderer`, `OpenGL4DoomBspNodeRenderer`,
`OpenGL1DoomBspNodeRenderer`).

Draws a node of the BSP of a map of the Doom engine in the scene of the map:
the frames of the boxes of its children (of the colors of their boxes in the
drawing of the tree, `DoomBspTreeLayout`), its clipped partition line, its
arrow and its square that `DoomBspNodePainter` makes, with
`OpenGL1Gizmo3DDrawListRenderer`, and over the whole view the number of the
node and the words of the frames, with `OpenGL1Gizmo2DDrawListRenderer`, with
the fixed function pipeline. The figure is drawn without the depth test, in
the order the painter adds its parts, so that it is over what was drawn before
and each part is over the ones before it.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomBspNodeRenderer` of the TypeScript port.
*/
class OpenGL1DoomBspNodeRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL1DoomBspNodeRenderer(const OpenGL1DoomBspNodeRenderer& other);
    OpenGL1DoomBspNodeRenderer& operator=(
        const OpenGL1DoomBspNodeRenderer& other);

public:
    /**
    @param provider rasterizer of the number of the node and of the words of
    the frames (not owned)
    */
    explicit OpenGL1DoomBspNodeRenderer(LabelImageProvider* provider);

    /**
    Draws a node over the whole viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map
    @param partition the part of its partition line to draw, or NULL for none
    @param height the height of the plane of the figure, in map units
    @param rightColor the color of the frame of the right child, or NULL for
    yellow
    @param leftColor the color of the frame of the left child, or NULL for
    yellow
    */
    void draw(Camera* camera, long index, BOOLEAN root,
              const DoomBspNode& node, const DoomBspPartitionLine* partition,
              double height, const ColorRgb* rightColor,
              const ColorRgb* leftColor);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
