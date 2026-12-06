import {
    type Camera,
    type Light,
    type Matrix4x4d,
    type ParametricBiCubicPatch,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.surface.Jogl4ParametricBiCubicPatchRenderer`.

Renders a `ParametricBiCubicPatch` (Bezier, Hermite or Ferguson) with the
WebGL pipeline. As in `Jogl2ParametricBiCubicPatchRenderer`, the patch is
evaluated over a regular grid of (s, t) parameters with
`getApproximationSteps()` divisions in each direction, using the analytic
normals of the patch, and the texture space matches the parametric space. The
mesh is visible from both sides.
*/
export class WebGLParametricBiCubicPatchRenderer {
    private constructor() {}

    /**
    Draws the patch, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).

    @param gl WebGL context
    @param patch patch to draw
    @param camera camera that views the patch
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the patch
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from patch space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        patch: ParametricBiCubicPatch,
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
            patch,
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
