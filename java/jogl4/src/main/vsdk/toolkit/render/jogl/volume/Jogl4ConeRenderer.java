package vsdk.toolkit.render.jogl.volume;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `Cone` (also cylinders and truncated cones) with the GL4
pipeline: it is tessellated by `GeometryTessellator` into its side and its caps, and
the mesh is cached by `Jogl4GeometryRenderer`, identified by the parameters
of the cone.
*/
public class Jogl4ConeRenderer extends Jogl4Renderer {

    private Jogl4ConeRenderer() {
    }

    /**
    Draws the cone, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param cone cone to draw
    @param camera camera that views the cone
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the cone
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from cone space to world space
    */
    public static void draw(
        GL4 gl,
        Cone cone,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, cone, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
