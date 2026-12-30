package vsdk.toolkit.render.jogl.volume;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `Box` with the GL4 pipeline: it is tessellated by `GeometryTessellator`
into its six faces, with the texture layout of `Jogl2BoxRenderer`, and the
mesh is cached by `Jogl4GeometryRenderer`, identified by the size of the
box.
*/
public class Jogl4BoxRenderer extends Jogl4Renderer {
    private Jogl4BoxRenderer() {
    }

    /**
    Draws the box, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param box box to draw
    @param camera camera that views the box
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the box
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from box space to world space
    */
    public static void draw(
        GL4 gl,
        Box box,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, box, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
