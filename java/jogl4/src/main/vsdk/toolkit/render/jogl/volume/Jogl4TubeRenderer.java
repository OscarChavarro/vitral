package vsdk.toolkit.render.jogl.volume;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `Tube` with the GL4 pipeline: it is tessellated by `GeometryTessellator` into
its external wall, its internal wall (with normals towards the axis) and its
annular caps, and the mesh is cached by `Jogl4GeometryRenderer`, identified by
the parameters of the tube. A washer (height 0) is a double sided annulus.
*/
public class Jogl4TubeRenderer extends Jogl4Renderer {

    private Jogl4TubeRenderer() {
    }

    /**
    Draws the tube, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param tube tube to draw
    @param camera camera that views the tube
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the tube
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from tube space to world space
    */
    public static void draw(
        GL4 gl,
        Tube tube,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, tube, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
