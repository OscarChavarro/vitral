import {
    type SubdividedBezierPatch,
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.surface.Jogl4SubdividedBezierPatchRenderer`.

Renders a `SubdividedBezierPatch` with the WebGL pipeline: its surface is
tessellated by `BezierPatchTessellator` into a grid of
`GeometryTessellator.BEZIER_TESSELLATION_STEPS` x
`GeometryTessellator.BEZIER_TESSELLATION_STEPS` steps of its parameters, visible from both sides, and
the mesh is cached by `WebGLGeometryRenderer`, identified by the patch.

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `lights` argument (see
`WebGLMeshRenderer.draw`); drawing is asynchronous because a GLSL source
arrives over `fetch`.
*/
export class WebGLSubdividedBezierPatchRenderer {
    private constructor() {}

    /**
    Draws the patch, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        patch: SubdividedBezierPatch,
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
