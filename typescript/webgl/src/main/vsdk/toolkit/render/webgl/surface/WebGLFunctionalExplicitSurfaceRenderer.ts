import {
    type Camera,
    type FunctionalExplicitSurface,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.surface.Jogl4FunctionalExplicitSurfaceRenderer`.

Renders a `FunctionalExplicitSurface` (a height field z = f(x, y)) with the
WebGL pipeline. As in `Jogl2FunctionalExplicitSurfaceRenderer`, the surface is
drawn from its internal triangle mesh, which the surface rebuilds each time its
function, bounds or tessellation change. The mesh is visible from both sides,
and its texture coordinates span the (x, y) bounds of the surface.
*/
export class WebGLFunctionalExplicitSurfaceRenderer {
    private constructor() {}

    /**
    Draws the surface, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).

    @param gl WebGL context
    @param surface surface to draw
    @param camera camera that views the surface
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the surface
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from surface space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        surface: FunctionalExplicitSurface,
        camera: Camera,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial,
        quality: RendererConfiguration,
        textureMap: RGBImageUncompressed | null,
        normalMap: RGBImageUncompressed | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        await WebGLGeometryRenderer.draw(
            gl,
            surface,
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
