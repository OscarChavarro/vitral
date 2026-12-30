package vsdk.toolkit.render.jogl.surface;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
Renders a `FunctionalExplicitSurface` (a height field z = f(x, y)) with the GL4
pipeline. As in `Jogl2FunctionalExplicitSurfaceRenderer`, the surface is drawn
from its internal triangle mesh, which the surface rebuilds each time its
function, bounds or tessellation change. The mesh is visible from both sides,
and its texture coordinates span the (x, y) bounds of the surface.
*/
public class Jogl4FunctionalExplicitSurfaceRenderer extends Jogl4Renderer {
    private Jogl4FunctionalExplicitSurfaceRenderer() {
    }

    /**
    Draws the surface, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param surface surface to draw
    @param camera camera that views the surface
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the surface
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from surface space to world space
    */
    public static void draw(
        GL4 gl,
        FunctionalExplicitSurface surface,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, surface, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
