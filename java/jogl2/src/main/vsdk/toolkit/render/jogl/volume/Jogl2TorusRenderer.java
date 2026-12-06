package vsdk.toolkit.render.jogl.volume;

// JOGL Classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK Classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.TorusPainter;
import vsdk.toolkit.render.TriangleArrayBuilder;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
Renders a `Torus` with the fixed function pipeline (OpenGL 2): the surface
comes from `GeometryTessellator.tessellateTorus`, and the points, wires and
vertex normals from `TorusPainter`, on a grid of N (along the major circle)
x n (along the minor circle) points.

@author Leidy Alexandra Lozano Jacome
*/
public class Jogl2TorusRenderer extends Jogl2Renderer {
    /// Default divisions along each circle
    private static final int DEFAULT_SEGMENTS = 10;

    /**
    Generate OpenGL/JOGL primitives needed for the rendering of recieved
    Geometry object.
    */
    public static void
    draw(GL2 gl, Torus t, Camera c, RendererConfiguration q) {
        draw(gl, t, c, q, DEFAULT_SEGMENTS, DEFAULT_SEGMENTS);
    }

    /**
    @param n divisions along the minor circle
    @param N divisions along the major circle
    */
    public static void draw(GL2 gl, Torus t, Camera c, RendererConfiguration q,
                            int n, int N)
    {
        if ( q.isSurfacesSet() ) {
            drawSurface(gl, GeometryTessellator.tessellateTorus(t, N, n, false));
        }
        Gizmo3DDrawList lines = new Gizmo3DDrawList();
        if ( q.isWiresSet() ) {
            TorusPainter.paintWires(lines, t, N, n);
        }
        if ( q.isPointsSet() ) {
            TorusPainter.paintPoints(lines, t, N, n);
        }
        if ( q.isNormalsSet() ) {
            TorusPainter.paintVertexNormals(lines, t, N, n);
        }
        if ( !lines.getPrimitives().isEmpty() ) {
            Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
        }
        if ( q.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, t, q);
        }
        if ( q.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, t, q);
        }
    }

    private static void drawSurface(GL2 gl,
                                    TriangleArrayBuilder.TriangleArrays mesh)
    {
        float[] p = mesh.getPositions();
        float[] n = mesh.getNormals();

        gl.glBegin(GL.GL_TRIANGLES);
        for ( int i = 0; i < mesh.getVertexCount(); i++ ) {
            gl.glNormal3f(n[3 * i], n[3 * i + 1], n[3 * i + 2]);
            gl.glVertex3f(p[3 * i], p[3 * i + 1], p[3 * i + 2]);
        }
        gl.glEnd();
    }
}
