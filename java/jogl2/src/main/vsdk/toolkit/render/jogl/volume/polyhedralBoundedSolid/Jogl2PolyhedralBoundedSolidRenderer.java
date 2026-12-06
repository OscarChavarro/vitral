//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2GL3;

// VitralSDK classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.render.PolyhedralBoundedSolidDebugPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

public class Jogl2PolyhedralBoundedSolidRenderer extends Jogl2Renderer
{
    private static final float SURFACE_DEPTH_OFFSET_FACTOR = 2.0f;
    private static final float SURFACE_DEPTH_OFFSET_UNITS = 2.0f;

    public static void
    drawDebugVertices(GL2 gl,
                      PolyhedralBoundedSolid solid,
                      Camera camera,
                      RendererConfiguration quality)
    {
        Jogl2PolyhedralBoundedSolidVertexRenderer.drawDebugVertices(gl, solid,
            camera, quality);
    }

    /**
    Draws the edges classified as seen from a camera, without depth test
    (see `PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility`).
    */
    public static void
    drawDebugEdges(GL2 gl, PolyhedralBoundedSolid solid, Camera c, int edgeIndex)
    {
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid, c,
            edgeIndex);
        gl.glPushAttrib(GL2.GL_ENABLE_BIT);
        gl.glDisable(GL.GL_DEPTH_TEST);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, list);
        gl.glPopAttrib();
    }

    public static void
    drawDebugFaceBoundary(GL2 gl, PolyhedralBoundedSolid solid, int faceIndex)
    {
        Jogl2PolyhedralBoundedSolidFaceRenderer.drawDebugFaceBoundary(gl, solid,
            faceIndex);
    }

    public static void
    drawDebugFace(GL2 gl, PolyhedralBoundedSolid solid, int faceIndex)
    {
        Jogl2PolyhedralBoundedSolidFaceRenderer.drawDebugFace(gl, solid,
            faceIndex);
    }

    /**
    PRE: Solid has been previously validated. This implies for example that
    all faces are planar and has its containing plane equation calculated, so
    they are correctly formed geometrical and topological entities.
    */
    public static void
    draw(GL2 gl, PolyhedralBoundedSolid solid,
         Camera c, RendererConfiguration quality)
    {
        //-----------------------------------------------------------------
        gl.glDisable(GL.GL_TEXTURE_2D);
        gl.glEnable(GL2.GL_NORMALIZE);

        //-----------------------------------------------------------------
        if ( quality.isSurfacesSet() ) {
            Jogl2GeometryRenderer.prepareSurfaceQuality(gl, quality);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            gl.glEnable(GL2GL3.GL_POLYGON_OFFSET_FILL);
            gl.glPolygonOffset(
                SURFACE_DEPTH_OFFSET_FACTOR,
                SURFACE_DEPTH_OFFSET_UNITS);
            Jogl2PolyhedralBoundedSolidFaceRenderer.drawSurfaces(gl, solid);
            gl.glDisable(GL2GL3.GL_POLYGON_OFFSET_FILL);
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paint(list, solid, quality);
        gl.glPushAttrib(GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_ENABLE_BIT);
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDepthFunc(GL.GL_LEQUAL);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, list);
        gl.glPopAttrib();

        //-----------------------------------------------------------------
    }
}
