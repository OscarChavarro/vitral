import {
    Matrix4x4d,
    SpherePolyhedralCache,
    type SpherePolyhedralCacheEntry,
    type Camera,
    type Light,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
    Sphere,
} from "@vitral/base";
import { WebGLMesh, WebGLMeshRenderer } from "../WebGLMeshRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.volume.Jogl4SphereRenderer`.

Renders a `Sphere` as a tessellated mesh (see `WebGLMeshRenderer`). The
tessellation comes from `SpherePolyhedralCache`: the sphere is converted, in
code, into a `PolyhedralBoundedSolid` (with `meridians` meridians and
`parallels` parallels), whose triangles carry the normals, tangents, binormals
and texture coordinates of the parametric surface: a unit sphere per
resolution, scaled by the radius of each sphere drawn, so many spheres can be
drawn per frame.

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `light` argument (see
`WebGLMeshRenderer.draw`): a null light, as in Java, lights the sphere from
the camera. Drawing is asynchronous because a GLSL source arrives over
`fetch`.
*/
export class WebGLSphereRenderer {
    /// Divisions around the axis of a sphere drawn with the default tessellation
    public static readonly SLICES = 32;
    private static readonly DEFAULT_PARALLELS = 16;

    private static readonly MESHES = new Map<string, WebGLMesh>();
    /// Sphere of the meshes (and of their bounding volume), scaled by the radius of each sphere drawn
    private static readonly UNIT_SPHERE: Sphere = new Sphere(1.0);

    private constructor() {}

    public static async draw(
        gl: WebGL2RenderingContext,
        sphere: Sphere | null,
        camera: Camera | null,
        light: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration | null,
        textureMap: RGBImageUncompressed | null = null,
        normalMap: RGBImageUncompressed | null = null,
        modelViewLocal: Matrix4x4d = Matrix4x4d.identityMatrix(),
        meridians: number = WebGLSphereRenderer.SLICES,
        parallels: number = WebGLSphereRenderer.DEFAULT_PARALLELS,
    ): Promise<void> {
        if (sphere === null || camera === null || material === null || quality === null) {
            return;
        }

        await WebGLMeshRenderer.draw(
            gl,
            WebGLSphereRenderer.obtainMesh(meridians, parallels),
            WebGLSphereRenderer.UNIT_SPHERE,
            camera,
            light,
            material,
            quality,
            textureMap,
            normalMap,
            modelViewLocal.multiply(new Matrix4x4d().scale(sphere.getRadius(), sphere.getRadius(), sphere.getRadius())),
        );
    }

    public static dispose(gl: WebGL2RenderingContext): void {
        for (const mesh of WebGLSphereRenderer.MESHES.values()) {
            WebGLMeshRenderer.release(gl, mesh);
        }
        WebGLSphereRenderer.MESHES.clear();
        WebGLMeshRenderer.dispose(gl);
    }

    /**
    @return the mesh of a unit sphere for the rasterizer, built once from the
    tessellation shared by every sphere renderer (see
    `SpherePolyhedralCache`), with `meridians` and `parallels` as the
    polyhedral bounded solid
    */
    private static obtainMesh(requestedMeridians: number, requestedParallels: number): WebGLMesh {
        const meridians: number = Math.max(12, requestedMeridians);
        const parallels: number = Math.max(8, requestedParallels);
        const key: string = meridians + "/" + parallels;
        let mesh: WebGLMesh | undefined = WebGLSphereRenderer.MESHES.get(key);

        if (mesh === undefined) {
            const entry: SpherePolyhedralCacheEntry = SpherePolyhedralCache.obtain(
                WebGLSphereRenderer.UNIT_SPHERE,
                meridians,
                parallels,
            );

            mesh = new WebGLMesh(
                entry.getPositions(),
                entry.getNormals(),
                entry.getUvs(),
                entry.getTangents(),
                entry.getBiNormals(),
                WebGLSphereRenderer.UNIT_SPHERE.getRadius(),
            );
            WebGLSphereRenderer.MESHES.set(key, mesh);
        }
        return mesh;
    }
}
