package vsdk.toolkit.render.jogl.surface;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MinMaxRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl4SelectionCornersRenderer;

/**
Renders an `InfinitePlane` with the GL4 pipeline. As in
`Jogl2InfinitePlaneRenderer`, a finite part of the plane is shown: a square
of `GeometryTessellator.INFINITE_PLANE_SIZE` units centered at the point of the plane closest to the origin,
divided into `GeometryTessellator.INFINITE_PLANE_TILES` cells per side. The square is visible from both sides.

The bounding volume of an infinite plane is infinite, so the bounding volume
and the selection corners are drawn around the square shown.
*/
public class Jogl4InfinitePlaneRenderer extends Jogl4Renderer {
    /// Number of cells along each side of the square

    private Jogl4InfinitePlaneRenderer() {
    }

    /**
    Draws the plane, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    public static void draw(
        GL4 gl,
        InfinitePlane plane,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, plane, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }

    /**
    Draws the mesh of the square shown for a plane. Its bounding volume is
    infinite, so the bounding volume and the selection corners are drawn
    around the square instead.
    @param gl OpenGL context
    @param mesh mesh of the plane, built by `GeometryTessellator`
    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    public static void drawMesh(
        GL4 gl,
        Jogl4MeshRenderer.Mesh mesh,
        InfinitePlane plane,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        RendererConfiguration meshQuality = new RendererConfiguration();

        meshQuality.clone(quality);
        meshQuality.setBoundingVolume(false);
        meshQuality.setSelectionCorners(false);
        Jogl4MeshRenderer.draw(gl, mesh, plane, camera, lights, material, meshQuality,
            textureMap, normalMap, localTransform);

        double[] shown = calculateShownMinMax(plane);
        if ( quality.isBoundingVolumeSet() ) {
            Jogl4MinMaxRenderer.draw(gl, shown, camera, localTransform);
        }
        if ( quality.isSelectionCornersSet() ) {
            Jogl4SelectionCornersRenderer.draw(gl, shown, camera, localTransform);
        }
    }

    /**
    @param plane a plane
    @return the bounding box of the square shown for the plane (see
    `GeometryTessellator.calculateInfinitePlaneShownMinMax`)
    */
    public static double[] calculateShownMinMax(InfinitePlane plane)
    {
        return GeometryTessellator.calculateInfinitePlaneShownMinMax(plane);
    }
}
