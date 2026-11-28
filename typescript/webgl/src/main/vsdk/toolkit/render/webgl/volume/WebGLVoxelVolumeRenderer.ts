import {
    identityHashCode,
    Vector3Dd,
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
    type VoxelVolume,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";
import { WebGLMeshBuilder } from "../WebGLMeshBuilder.js";
import type { WebGLMesh } from "../WebGLMeshRenderer.js";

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
arrives over `fetch`. `System.identityHashCode` comes from the
`identityHashCode` emulation of the base module.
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

    /**
    @param volume a volume
    @return a string that identifies the mesh of the volume with its current
    threshold
    */
    public static meshKey(volume: VoxelVolume): string {
        return "voxelvolume/" + identityHashCode(volume) + "/" + volume.getThreshold();
    }

    /**
    @param volume volume to tessellate
    @return the mesh of the boundary faces of the filled voxels, or null if the
    volume has no filled voxels
    */
    public static buildMesh(volume: VoxelVolume): WebGLMesh | null {
        const size = [volume.getXSize(), volume.getYSize(), volume.getZSize()];
        const step = [2.0 / size[0]!, 2.0 / size[1]!, 2.0 / size[2]!];
        const builder = new WebGLMeshBuilder(2.0);
        let faceCount = 0;
        let x: number;
        let y: number;
        let z: number;

        for (z = 0; z < size[2]!; z++) {
            for (y = 0; y < size[1]!; y++) {
                for (x = 0; x < size[0]!; x++) {
                    if (!volume.isFilled(x, y, z)) {
                        continue;
                    }
                    const cell = [x, y, z];
                    for (let axis = 0; axis < 3; axis++) {
                        for (let side = -1; side <= 1; side += 2) {
                            const neighbor = [x, y, z];
                            neighbor[axis]! += side;
                            if (!volume.isFilled(neighbor[0]!, neighbor[1]!, neighbor[2]!)) {
                                WebGLVoxelVolumeRenderer.addVoxelFace(builder, cell, step, axis, side > 0);
                                faceCount++;
                            }
                        }
                    }
                }
            }
        }
        if (faceCount === 0) {
            return null;
        }
        return builder.build();
    }

    /**
    Adds the face of a voxel perpendicular to an axis, counterclockwise seen
    from outside the voxel.

    @param builder builder receiving the face
    @param cell indexes of the voxel
    @param step size of a voxel along each axis
    @param axis axis perpendicular to the face (0: x, 1: y, 2: z)
    @param positive true for the face on the positive side of the axis
    */
    private static addVoxelFace(
        builder: WebGLMeshBuilder,
        cell: number[],
        step: number[],
        axis: number,
        positive: boolean,
    ): void {
        // The other two axes, in cyclic order, so u x v points along +axis
        const uAxis = (axis + 1) % 3;
        const vAxis = (axis + 2) % 3;
        const base = [0, 0, 0];
        const u = [0, 0, 0];
        const v = [0, 0, 0];
        const n = [0, 0, 0];

        for (let i = 0; i < 3; i++) {
            base[i] = cell[i]! * step[i]! - 1;
        }
        if (positive) {
            base[axis]! += step[axis]!;
        }
        u[uAxis] = step[uAxis]!;
        v[vAxis] = step[vAxis]!;
        n[axis] = positive ? 1 : -1;

        const p0 = new Vector3Dd(base[0]!, base[1]!, base[2]!);
        const p1 = new Vector3Dd(base[0]! + u[0]!, base[1]! + u[1]!, base[2]! + u[2]!);
        const p2 = new Vector3Dd(base[0]! + u[0]! + v[0]!, base[1]! + u[1]! + v[1]!, base[2]! + u[2]! + v[2]!);
        const p3 = new Vector3Dd(base[0]! + v[0]!, base[1]! + v[1]!, base[2]! + v[2]!);
        const normal = new Vector3Dd(n[0]!, n[1]!, n[2]!);

        if (positive) {
            builder.addQuad(p0, normal, 0, 0, p1, normal, 1, 0, p2, normal, 1, 1, p3, normal, 0, 1);
        } else {
            builder.addQuad(p0, normal, 0, 0, p3, normal, 0, 1, p2, normal, 1, 1, p1, normal, 1, 0);
        }
    }
}
