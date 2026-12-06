#ifndef __MD2_EXAMPLE_JOGL4_MD2_VIEWER_SELECTION_RENDERER__
#define __MD2_EXAMPLE_JOGL4_MD2_VIEWER_SELECTION_RENDERER__

#include "java/util/ArrayList.h"

class Camera;
class Md2ViewerSelectionGeometry;

/**
Draws the selection of `Md2AssetViewer` in two passes around the model, which
`Jogl4DebuggerRenderer` draws between them with an opacity of
`SURFACE_OPACITY`:

- `drawUnderlay`, before the model: the triangles in red and their edges,
  which the translucent model lets through where it hides them. They write
  their depth, so the parts of the model behind the selection are not drawn
  over it; their fill is pushed back further than the polygon offset of the
  model, so the selected triangles of the model itself are still drawn, with
  their texture, over it.
- `draw`, after the model: the triangles in translucent red and their edges,
  where they are visible.

The selection has no depth bias of its own: `OpenGL4Md2MeshRenderer` pushes
the surface of the model back with a polygon offset, so the selected
triangles, which have the same vertices, pass a `LEQUAL` test where they are
visible and fail it where the model hides them. A bias in normalized device
coordinates would not do: with the near plane of the viewer (0.05) and the
camera about 100 units away, 0.0002 of depth is about 20 units, which brought
triangles hidden by the model in front of it.

C++ port of Java's `render.Jogl4Md2ViewerSelectionRenderer` (the Java name
is kept, as in the other OpenGL4 examples), which comes from
`WebGLMd2ViewerSelectionRenderer` of the TypeScript port.
*/
class Jogl4Md2ViewerSelectionRenderer {
public:
    /// The opacity of the surface of the model while an element is selected
    static const float SURFACE_OPACITY;

    /// The pass before the model, seen through it where the model hides the selection
    static void drawUnderlay(Camera* camera, const Md2ViewerSelectionGeometry& geometry);

    /// The pass after the model, where the selection is visible
    static void draw(Camera* camera, const Md2ViewerSelectionGeometry& geometry);

    /// Makes the surface drawn next translucent, with an opacity of `SURFACE_OPACITY`
    static void beginTranslucentSurface();

    static void endTranslucentSurface();

private:
    static const float FILL[4];
    static const float EDGE[4];
    static const float UNDERLAY_FILL[4];
    static const float UNDERLAY_POLYGON_OFFSET;

    Jogl4Md2ViewerSelectionRenderer();

    static void drawTriangles(Camera* camera, const Md2ViewerSelectionGeometry& geometry,
                              const float fill[4], const float edge[4]);
    static java::ArrayList<float> colors(const java::ArrayList<float>& positions,
                                         const float color[4]);
};

#endif
