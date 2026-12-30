package vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.render.PolyhedralBoundedSolidDebugPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;
import vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector;
import vsdk.toolkit.render.jogl.Jogl4SimpleMaterialRenderer;

/**
Draws the debug presentations of a `PolyhedralBoundedSolid` with the GL4
pipeline: the lines and points built by `PolyhedralBoundedSolidDebugPainter`
(drawn with `Jogl4LineRenderer.drawLineList`), and the surface of one face.
*/
public class Jogl4PolyhedralBoundedSolidDebugRenderer
{
    /**
    Draws the overlays asked for by a configuration (see
    `PolyhedralBoundedSolidDebugPainter.paint`).
    */
    public static void drawDebugOverlays(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d modelViewProjection)
    {
        if ( gl == null || solid == null || quality == null ||
             modelViewProjection == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paint(list, solid, quality);
        Jogl4LineRenderer.drawLineList(gl, modelViewProjection, list);
    }

    /**
    Draws the half edges of a face, or of all of them (see
    `PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries`).
    */
    public static void drawDebugFaceBoundary(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        int faceIndex,
        Matrix4x4d modelViewProjection)
    {
        if ( gl == null || solid == null || modelViewProjection == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries(list, solid,
            faceIndex);
        Jogl4LineRenderer.drawLineList(gl, modelViewProjection, list);
    }

    public static void drawDebugFace(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        int faceIndex,
        Matrix4x4d modelMatrix,
        Matrix4x4d modelViewProjection,
        Camera camera)
    {
        if ( gl == null || solid == null || faceIndex < 0 ||
             modelMatrix == null || modelViewProjection == null ) {
            return;
        }

        Jogl4PolyhedralBoundedSolidRenderer.ensureInitialized(gl);

        Matrix4x4d modelViewITLocal = modelMatrix.invert().transpose();
        SimpleMaterial material = Jogl4SimpleMaterialRenderer.getActiveMaterial()
            .withDiffuse(new ColorRgb(1.0, 0.0, 0.0))
            .withAmbient(new ColorRgb(1.0, 0.0, 0.0))
            .withSpecular(new ColorRgb(0.0, 0.0, 0.0));

        Jogl4PolyhedralBoundedSolidRenderer.MeshData mesh =
            Jogl4PolyhedralBoundedSolidRenderer.buildFaceMesh(solid, faceIndex);
        if ( mesh.getVertexCount() == 0 ) {
            return;
        }

        RendererConfiguration quality = new RendererConfiguration();
        quality.setTexture(false);
        quality.setUseVertexColors(false);
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);

        int programId = Jogl4RendererConfigurationShaderSelector
            .selectSurfaceShaderProgram(gl, quality, false, false);
        Jogl4PolyhedralBoundedSolidRenderer.configureSurfaceProgram(gl,
            programId, modelViewProjection, modelMatrix, modelViewITLocal,
            material, null, quality,
            camera != null ? camera.getPosition() : new Vector3Dd(0, 0, 0));
        Jogl4PolyhedralBoundedSolidRenderer.renderMesh(gl, mesh,
            GL4.GL_TRIANGLES);
        Jogl4RendererConfigurationShaderSelector.deactivateShader(gl);
    }

    /**
    Draws the edges classified as seen from a camera (see
    `PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility`).
    */
    public static void drawDebugEdges(
        GL4 gl,
        PolyhedralBoundedSolid solid,
        Camera camera,
        int edgeIndex,
        Matrix4x4d modelViewProjection)
    {
        if ( gl == null || solid == null || modelViewProjection == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintEdgeVisibility(list, solid,
            camera, edgeIndex);
        Jogl4LineRenderer.drawLineList(gl, modelViewProjection, list);
    }
}
