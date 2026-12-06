import {
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
    type VoxelVolume,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.volume.Jogl4VoxelVolumeRenderer`.

Renders a `VoxelVolume` with the WebGL pipeline, as the binary cubes of
`Jogl2VoxelVolumeRenderer`: every filled voxel (whose value reaches the
threshold of the volume, see `VoxelVolume.isFilled`) is shown as a cube,
inside the volume space (the cube from <-1, -1, -1> to <1, 1, 1>). Instead of
drawing one cube per voxel, the volume is tessellated once into a mesh with
only the faces of the voxels that border an empty voxel (or the limits of the
volume), so the result looks the same with a fraction of the triangles. The
mesh is cached by `WebGLGeometryRenderer`, identified by the volume and its
threshold: as triangle meshes, volumes are not expected to be edited while
shown.

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `lights` argument (see
`WebGLMeshRenderer.draw`); drawing is asynchronous because a GLSL source
arrives over `fetch`.
*/
export class WebGLVoxelVolumeRenderer {
    private constructor() {}

    /**
    Draws the volume, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        volume: VoxelVolume,
        camera: Camera | null,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration | null,
        textureMap: RGBImageUncompressed | null,
        normalMap: RGBImageUncompressed | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        await WebGLGeometryRenderer.draw(
            gl,
            volume,
            camera,
            lights,
            material,
            quality,
            textureMap,
            normalMap,
            localTransform,
        );
    }
}
