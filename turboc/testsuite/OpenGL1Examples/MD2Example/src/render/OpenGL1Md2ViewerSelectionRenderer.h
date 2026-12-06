#ifndef __OPENGL1_MD2_SELECT_RENDERER__
#define __OPENGL1_MD2_SELECT_RENDERER__

class Camera;
class Md2ViewerSelectionGeometry;

/**
Draws the selection of `Md2AssetViewer` in two passes around the model, which
`OpenGL1DebuggerRenderer` draws between them with an opacity of
`SURFACE_OPACITY`:
- `drawUnderlay`, before the model: the triangles in red and their edges,
  which the translucent model lets through where it hides them. They write
  their depth, so the parts of the model behind the selection are not drawn
  over it; their fill is pushed back further than the polygon offset of the
  model, so the selected triangles of the model itself are still drawn, with
  their texture, over it.
- `draw`, after the model: the triangles in translucent red and their edges,
  where they are visible.

The selection has no depth bias of its own: `OpenGL1Md2MeshRenderer` pushes
the surface of the model back with a polygon offset, so the selected
triangles, which have the same vertices, pass a `LEQUAL` test where they are
visible and fail it where the model hides them.

OpenGL 1.2 counterpart of Java's `Jogl4Md2ViewerSelectionRenderer`. The
translucent surface uses the constant alpha of the imaging subset
(`glBlendColor`), which `opengl32.dll` does not export: on Windows the model
stays opaque, as the inactive camera control gizmo does.
*/
class OpenGL1Md2ViewerSelectionRenderer {
public:
    /** The opacity of the surface of the model while an element is selected */
    static const float SURFACE_OPACITY;

    /** The pass before the model, seen through it where the model hides the selection */
    static void drawUnderlay(Camera *camera, const Md2ViewerSelectionGeometry *geometry);

    /** The pass after the model, where the selection is visible */
    static void draw(Camera *camera, const Md2ViewerSelectionGeometry *geometry);

    /** Makes the surface drawn next translucent, with an opacity of `SURFACE_OPACITY` */
    static void beginTranslucentSurface();
    static void endTranslucentSurface();

private:
    OpenGL1Md2ViewerSelectionRenderer();
};

#endif
