package vsdk.toolkit.render.jogl.volume;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
Renders a `VoxelVolume` with the GL4 pipeline, as the binary cubes of
`Jogl2VoxelVolumeRenderer`: every filled voxel (whose value reaches the
threshold of the volume, see `VoxelVolume.isFilled`) is shown as a cube, inside the volume space (the cube from <-1, -1, -1> to
<1, 1, 1>). Instead of drawing one cube per voxel, the volume is tessellated
once into a mesh with only the faces of the voxels that border an empty voxel
(or the limits of the volume), so the result looks the same with a fraction
of the triangles. The mesh is cached by `Jogl4GeometryRenderer`, identified by
the volume and its threshold: as triangle meshes, volumes are not expected
to be edited while shown.
*/
public class Jogl4VoxelVolumeRenderer extends Jogl4Renderer {
    private Jogl4VoxelVolumeRenderer() {
    }

    /**
    Draws the volume, with the passes selected by the configuration (see
    `Jogl4MeshRenderer`).

    @param gl OpenGL context
    @param volume volume to draw
    @param camera camera that views the volume
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the volume
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from volume space to world space
    */
    public static void draw(
        GL4 gl,
        VoxelVolume volume,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d localTransform)
    {
        Jogl4GeometryRenderer.draw(gl, volume, camera, lights, material, quality,
            textureMap, normalMap, localTransform);
    }
}
