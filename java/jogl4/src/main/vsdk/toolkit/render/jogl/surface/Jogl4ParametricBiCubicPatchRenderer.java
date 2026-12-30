package vsdk.toolkit.render.jogl.surface;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
Renders a `ParametricBiCubicPatch` (Bezier, Hermite or Ferguson) with the GL4
pipeline. As in `Jogl2ParametricBiCubicPatchRenderer`, the patch is evaluated
over a regular grid of (s, t) parameters with `getApproximationSteps()`
divisions in each direction, using the analytic normals of the patch, and the
texture space matches the parametric space. The mesh is visible from both
sides.
*/
public class Jogl4ParametricBiCubicPatchRenderer extends Jogl4Renderer {
    private Jogl4ParametricBiCubicPatchRenderer() {
    }

    /**
    Draws the patch, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param patch patch to draw
    @param camera camera that views the patch
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the patch
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from patch space to world space
    */
    public static void draw(
        GL4 gl,
        ParametricBiCubicPatch patch,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, patch, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
