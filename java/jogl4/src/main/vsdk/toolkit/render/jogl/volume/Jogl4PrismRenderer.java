package vsdk.toolkit.render.jogl.volume;

import java.util.ArrayList;
import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a `Prism` with the GL4 pipeline: it is tessellated by `GeometryTessellator` into
its walls (one flat quadrilateral per edge of the base) and its two caps (the
base triangulated by `Prism.triangulateBase`, so concave bases work), and
the mesh is cached by `Jogl4GeometryRenderer`, identified by the
parameters of the prism.
*/
public class Jogl4PrismRenderer extends Jogl4Renderer {
    private Jogl4PrismRenderer() {
    }

    /**
    Draws the prism, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param prism prism to draw
    @param camera camera that views the prism
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the prism
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from prism space to world space
    */
    public static void draw(
        GL4 gl,
        Prism prism,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, prism, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
