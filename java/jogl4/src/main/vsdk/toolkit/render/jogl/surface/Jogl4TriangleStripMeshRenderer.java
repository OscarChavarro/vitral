package vsdk.toolkit.render.jogl.surface;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `TriangleStripMesh` with the GL4 pipeline: the triangles of its
strips (see `TriangleStripMesh.exportToTriangleMesh`) are copied by
`GeometryTessellator`, visible from both sides, with the normals of its vertexes or,
when they have none, the normal of each triangle. The mesh is cached by
`Jogl4GeometryRenderer`, identified by the strip mesh, as they are not edited
while shown.
*/
public class Jogl4TriangleStripMeshRenderer extends Jogl4Renderer {
    private Jogl4TriangleStripMeshRenderer() {
    }

    /**
    Draws the strip mesh, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param strips strip mesh to draw
    @param camera camera that views the strip mesh
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the strip mesh
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from strip mesh space to world space
    */
    public static void draw(
        GL4 gl,
        TriangleStripMesh strips,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, strips, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
