#ifndef __OPEN_GL_4_DOOM_BSP_NODE_RENDERER__
#define __OPEN_GL_4_DOOM_BSP_NODE_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class Camera;
class ColorRgb;
class DoomBspNode;
class DoomBspPartitionLine;
class LabelImageProvider;

/**
The OpenGL 4 member of the family of the `DoomBspNodeRenderer`s
(`WebGLDoomBspNodeRenderer`, `OpenGL4DoomBspNodeRenderer`,
`OpenGL1DoomBspNodeRenderer`).

Draws a node of the BSP of a map of the Doom engine in the scene of the map:
the frames of the boxes of its children (of the colors of their boxes in the
drawing of the tree, `DoomBspTreeLayout`), its clipped partition line, its
arrow and its square that `DoomBspNodePainter` makes, with
`OpenGL4Gizmo3DDrawListRenderer`, and over the whole view the number of the
node and the words of the frames, with `OpenGL4Gizmo2DDrawListRenderer`, with
the GL4 core pipeline. The figure is drawn without the depth test, in the
order the painter adds its parts, so that it is over what was drawn before
and each part is over the ones before it.

C++ port of TypeScript's `WebGLDoomBspNodeRenderer`.
*/
class OpenGL4DoomBspNodeRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL4DoomBspNodeRenderer(const OpenGL4DoomBspNodeRenderer& other);
    OpenGL4DoomBspNodeRenderer& operator=(
        const OpenGL4DoomBspNodeRenderer& other);

public:
    /**
    @param provider rasterizer of the number of the node and of the words of
    the frames (not owned)
    */
    explicit OpenGL4DoomBspNodeRenderer(LabelImageProvider* provider);

    /**
    Draws a node.
    PRE: an OpenGL 4 context is current.
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map
    @param partition the part of its partition line to draw, or nullptr for
    none
    @param height the height of the plane of the figure, in map units
    @param rightColor the color of the frame of the right child, or nullptr
    for yellow
    @param leftColor the color of the frame of the left child, or nullptr for
    yellow
    */
    void draw(Camera* camera, int index, bool root, const DoomBspNode& node,
              const DoomBspPartitionLine* partition, double height,
              const ColorRgb* rightColor, const ColorRgb* leftColor);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
