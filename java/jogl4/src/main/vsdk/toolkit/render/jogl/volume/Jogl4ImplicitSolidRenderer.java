package vsdk.toolkit.render.jogl.volume;

import java.util.Arrays;
import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.BlobComponent;
import vsdk.toolkit.environment.geometry.volume.BlobSolid;
import vsdk.toolkit.environment.geometry.volume.ImplicitSolid;
import vsdk.toolkit.environment.geometry.volume.PolynomialSurface;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders an `ImplicitSolid` (i.e. a `BlobSolid` or a `PolynomialSurface`)
with the GL4 pipeline, from the `SolidBoundaryTessellator` mesh of its bounds
(see `GeometryTessellator.tessellateSolidBoundary`), cached by `Jogl4GeometryRenderer`.
Blobs and polynomial surfaces are identified by their parameters (so editing
them produces a new mesh), other implicit solids by identity.
*/
public class Jogl4ImplicitSolidRenderer extends Jogl4Renderer {
    private Jogl4ImplicitSolidRenderer() {
    }

    /**
    Draws the solid, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param solid solid to draw
    @param camera camera that views the solid
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the solid
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from solid space to world space
    */
    public static void draw(
        GL4 gl,
        ImplicitSolid solid,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, solid, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
