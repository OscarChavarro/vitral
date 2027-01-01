import {
    InfinitePlane,
    Logger,
    NurbsCurve,
    ParametricCurve,
    PlanarHalfSpace,
    PolyhedralBoundedSolid,
    Sphere,
    TriangleMeshGroup,
    Volume,
    VSDK,
    GeometryTessellator,
    type Camera,
    type Geometry,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLNurbsCurveRenderer } from "./curve/WebGLNurbsCurveRenderer.js";
import { WebGLParametricCurveRenderer } from "./curve/WebGLParametricCurveRenderer.js";
import { WebGLInfinitePlaneRenderer } from "./surface/WebGLInfinitePlaneRenderer.js";
import { WebGLTriangleMeshGroupRenderer } from "./surface/WebGLTriangleMeshGroupRenderer.js";
import { WebGLMeshBuilder } from "./WebGLMeshBuilder.js";
import { WebGLMeshRenderer, type WebGLMesh } from "./WebGLMeshRenderer.js";
import { WebGLPlanarHalfSpaceRenderer } from "./volume/WebGLPlanarHalfSpaceRenderer.js";
import { WebGLPolyhedralBoundedSolidRenderer } from "./volume/polyhedralBoundedSolid/WebGLPolyhedralBoundedSolidRenderer.js";
import { WebGLSphereRenderer } from "./volume/WebGLSphereRenderer.js";
import { WebGLVolumeRenderer } from "./volume/WebGLVolumeRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4GeometryRenderer`.

Renders the geometries of the toolkit with the WebGL pipeline, dispatching
each one to the renderer of its class (in the `curve`, `surface` and `volume`
subpackages). Most of them are tessellated once into a mesh by
`GeometryTessellator`, cached here by `GeometryTessellator.meshKey`, and
drawn by `WebGLMeshRenderer`, so every geometry honors every bit
of the `RendererConfiguration` in the same way (surfaces, wires, points,
normals, bounding volume, texture, bump map and shading). A `Sphere` keeps
its own mesh cache, a `ParametricCurve` and a `NurbsCurve` are drawn as lines,
a `TriangleMeshGroup` member by member, a `PlanarHalfSpace` by its boundary
plane, and a `PolyhedralBoundedSolid` by its own renderer, which is also the
last resort for the other volumes (see `WebGLVolumeRenderer`).

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `lights` argument (see
`WebGLMeshRenderer.draw`). Drawing is asynchronous because a GLSL source
arrives over `fetch`. A `PolyhedralBoundedSolid` and the volumes drawn by
their boundary representation need a camera, which Java dereferences without
a check; it is narrowed the same way here.
*/
export class WebGLGeometryRenderer {
    private static readonly MAX_CACHED_MESHES: number = 256;

    private static readonly MESHES: Map<string, WebGLMesh> = new Map<string, WebGLMesh>();
    private static readonly REPORTED_UNSUPPORTED: Set<string> = new Set<string>();

    private constructor() {}

    /**
    @param geometry a geometry
    @return true if this renderer can draw the geometry
    */
    public static isSupported(geometry: Geometry | null): boolean {
        return (
            geometry instanceof Sphere ||
            geometry instanceof ParametricCurve ||
            geometry instanceof NurbsCurve ||
            geometry instanceof TriangleMeshGroup ||
            geometry instanceof PlanarHalfSpace ||
            geometry instanceof PolyhedralBoundedSolid ||
            (geometry !== null && WebGLGeometryRenderer.keyOf(geometry) !== null) ||
            (geometry instanceof Volume && WebGLVolumeRenderer.exportedSolid(geometry) !== null)
        );
    }

    /**
    Draws a geometry.

    @param gl WebGL context
    @param geometry geometry to draw
    @param camera camera that views the geometry
    @param lights light or lights of the scene, or null or empty to use a
    light at the camera
    @param material material of the geometry
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from geometry space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        geometry: Geometry | null,
        camera: Camera | null,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration | null,
        textureMap: RGBImageUncompressed | null,
        normalMap: RGBImageUncompressed | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        if (geometry === null) {
            return;
        }
        if (geometry instanceof Sphere) {
            await WebGLSphereRenderer.draw(
                gl,
                geometry,
                camera,
                lights,
                material,
                quality,
                textureMap,
                normalMap,
                localTransform ?? undefined,
                WebGLSphereRenderer.SLICES,
                WebGLSphereRenderer.SLICES / 2,
            );
            return;
        }
        if (geometry instanceof ParametricCurve) {
            await WebGLParametricCurveRenderer.draw(gl, geometry, camera, quality, localTransform);
            return;
        }
        if (geometry instanceof NurbsCurve) {
            await WebGLNurbsCurveRenderer.draw(gl, geometry, camera, quality, localTransform);
            return;
        }
        if (geometry instanceof TriangleMeshGroup) {
            await WebGLTriangleMeshGroupRenderer.draw(
                gl,
                geometry,
                camera,
                lights,
                material,
                quality,
                textureMap,
                normalMap,
                localTransform,
            );
            return;
        }
        if (geometry instanceof PlanarHalfSpace) {
            await WebGLPlanarHalfSpaceRenderer.draw(
                gl,
                geometry,
                camera,
                lights,
                material,
                quality,
                textureMap,
                normalMap,
                localTransform,
            );
            return;
        }
        if (geometry instanceof PolyhedralBoundedSolid) {
            await WebGLPolyhedralBoundedSolidRenderer.draw(
                gl,
                geometry,
                camera as Camera,
                lights,
                material,
                quality,
                localTransform,
            );
            return;
        }
        if (
            WebGLGeometryRenderer.keyOf(geometry) === null &&
            geometry instanceof Volume &&
            (await WebGLVolumeRenderer.draw(gl, geometry, camera as Camera, lights, material, quality, localTransform))
        ) {
            return;
        }
        const mesh: WebGLMesh | null = WebGLGeometryRenderer.obtainMesh(gl, geometry);
        if (mesh === null) {
            return;
        }
        if (geometry instanceof InfinitePlane && quality !== null) {
            await WebGLInfinitePlaneRenderer.drawMesh(
                gl,
                mesh,
                geometry,
                camera,
                lights,
                material,
                quality,
                textureMap,
                normalMap,
                localTransform,
            );
            return;
        }
        await WebGLMeshRenderer.draw(
            gl,
            mesh,
            geometry,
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
    Releases the WebGL resources of the meshes. PRE: the context that created
    them is the given one.
    @param gl WebGL context
    */
    public static dispose(gl: WebGL2RenderingContext): void {
        WebGLGeometryRenderer.releaseMeshes(gl);
        WebGLVolumeRenderer.dispose();
        WebGLSphereRenderer.dispose(gl);
    }

    private static releaseMeshes(gl: WebGL2RenderingContext): void {
        for (const mesh of WebGLGeometryRenderer.MESHES.values()) {
            WebGLMeshRenderer.release(gl, mesh);
        }
        WebGLGeometryRenderer.MESHES.clear();
    }

    private static obtainMesh(gl: WebGL2RenderingContext, geometry: Geometry): WebGLMesh | null {
        const key: string | null = WebGLGeometryRenderer.keyOf(geometry);

        if (key === null) {
            const name: string = geometry.constructor.name;
            if (!WebGLGeometryRenderer.REPORTED_UNSUPPORTED.has(name)) {
                WebGLGeometryRenderer.REPORTED_UNSUPPORTED.add(name);
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "WebGLGeometryRenderer",
                    "Geometry not supported by the WebGL pipeline yet: " + name,
                );
            }
            return null;
        }
        let mesh: WebGLMesh | null = WebGLGeometryRenderer.MESHES.get(key) ?? null;

        if (mesh === null) {
            mesh = WebGLGeometryRenderer.buildMesh(geometry);
            if (mesh === null) {
                return null;
            }
            if (WebGLGeometryRenderer.MESHES.size >= WebGLGeometryRenderer.MAX_CACHED_MESHES) {
                // Stale meshes (i.e. from geometries edited many times) are
                // released, and recreated on demand
                WebGLGeometryRenderer.releaseMeshes(gl);
            }
            WebGLGeometryRenderer.MESHES.set(key, mesh);
        }
        return mesh;
    }

    /**
    @return a string that identifies the mesh of the geometry (see
    `GeometryTessellator.meshKey`), or null if the geometry is not
    tessellated to a mesh
    */
    private static keyOf(geometry: Geometry): string | null {
        return GeometryTessellator.meshKey(geometry);
    }

    /**
    @return the mesh of the geometry (see `GeometryTessellator.tessellate`),
    or null if it can not be tessellated
    */
    private static buildMesh(geometry: Geometry): WebGLMesh | null {
        return WebGLMeshBuilder.toMesh(GeometryTessellator.tessellate(geometry, true));
    }
}
