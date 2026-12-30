package render;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry;
import vsdk.toolkit.render.jogl.Jogl4ColoredPrimitiveRenderer;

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

The selection has no depth bias of its own: `Jogl4Md2MeshRenderer` pushes the
surface of the model back with a polygon offset, so the selected triangles,
which have the same vertices, pass a `LEQUAL` test where they are visible and
fail it where the model hides them. A bias in normalized device coordinates
would not do: with the near plane of the viewer (0.05) and the camera about
100 units away, 0.0002 of depth is about 20 units, which brought triangles
hidden by the model in front of it.

It comes from `WebGLMd2ViewerSelectionRenderer` of the TypeScript port.
*/
public final class Jogl4Md2ViewerSelectionRenderer {
    /** The opacity of the surface of the model while an element is selected. */
    public static final float SURFACE_OPACITY = 0.8f;

    private static final float[] FILL = {0.9f, 0.05f, 0.05f, 0.35f};
    private static final float[] EDGE = {0.9f, 0.0f, 0.0f, 1.0f};
    private static final float[] UNDERLAY_FILL = {1.0f, 0.0f, 0.0f, 1.0f};
    private static final float UNDERLAY_POLYGON_OFFSET = 2.0f;

    private Jogl4Md2ViewerSelectionRenderer() {
    }

    /** The pass before the model, seen through it where the model hides the selection. */
    public static void drawUnderlay(GL4 gl, Camera camera,
        Md2ViewerSelectionGeometry geometry)
    {
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glDepthFunc(GL4.GL_LESS);
        gl.glDepthMask(true);
        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glEnable(GL4.GL_POLYGON_OFFSET_FILL);
        gl.glPolygonOffset(UNDERLAY_POLYGON_OFFSET, UNDERLAY_POLYGON_OFFSET);
        drawTriangles(gl, camera, geometry, UNDERLAY_FILL, EDGE);
        gl.glPolygonOffset(0, 0);
        gl.glDisable(GL4.GL_POLYGON_OFFSET_FILL);
    }

    /** The pass after the model, where the selection is visible. */
    public static void draw(GL4 gl, Camera camera,
        Md2ViewerSelectionGeometry geometry)
    {
        gl.glEnable(GL4.GL_BLEND);
        gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);
        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glDepthFunc(GL4.GL_LEQUAL);
        gl.glDepthMask(false);
        drawTriangles(gl, camera, geometry, FILL, EDGE);
        gl.glDepthFunc(GL4.GL_LESS);
        gl.glDepthMask(true);
        gl.glBlendFunc(GL4.GL_ONE, GL4.GL_ZERO);
        gl.glDisable(GL4.GL_BLEND);
    }

    /** Makes the surface drawn next translucent, with an opacity of `SURFACE_OPACITY`. */
    public static void beginTranslucentSurface(GL4 gl)
    {
        gl.glEnable(GL4.GL_BLEND);
        gl.glBlendColor(0, 0, 0, SURFACE_OPACITY);
        gl.glBlendFunc(GL4.GL_CONSTANT_ALPHA, GL4.GL_ONE_MINUS_CONSTANT_ALPHA);
    }

    public static void endTranslucentSurface(GL4 gl)
    {
        gl.glBlendFunc(GL4.GL_ONE, GL4.GL_ZERO);
        gl.glDisable(GL4.GL_BLEND);
    }

    private static void drawTriangles(GL4 gl, Camera camera,
        Md2ViewerSelectionGeometry geometry, float[] fill, float[] edge)
    {
        Matrix4x4d mvp = camera.calculateProjectionMatrix();
        Jogl4ColoredPrimitiveRenderer.draw(gl, mvp, GL4.GL_TRIANGLES,
            geometry.getTriangles(), colors(geometry.getTriangles(), fill));
        Jogl4ColoredPrimitiveRenderer.draw(gl, mvp, GL4.GL_LINES,
            geometry.getEdges(), colors(geometry.getEdges(), edge));
    }

    private static float[] colors(float[] positions, float[] color)
    {
        float[] colors = new float[(positions.length / 3) * 4];
        for ( int i = 0; i < colors.length; i += 4 ) {
            System.arraycopy(color, 0, colors, i, 4);
        }
        return colors;
    }
}
