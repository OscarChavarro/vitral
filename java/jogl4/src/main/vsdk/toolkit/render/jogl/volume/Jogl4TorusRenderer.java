package vsdk.toolkit.render.jogl.volume;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `Torus` with the GL4 pipeline: it is tessellated by `GeometryTessellator`
into a grid of quads along its two angles, and the mesh is cached by
`Jogl4GeometryRenderer`, identified by the radii of the torus.
*/
public class Jogl4TorusRenderer extends Jogl4Renderer {
    /// Divisions along the minor circle

    private Jogl4TorusRenderer() {
    }

    /**
    Draws the torus, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param torus torus to draw
    @param camera camera that views the torus
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the torus
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from torus space to world space
    */
    public static void draw(
        GL4 gl,
        Torus torus,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, torus, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
