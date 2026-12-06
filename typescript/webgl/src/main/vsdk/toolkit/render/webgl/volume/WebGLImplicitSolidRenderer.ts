import {
    type ImplicitSolid,
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.volume.Jogl4ImplicitSolidRenderer`.

Renders an `ImplicitSolid` (i.e. a `BlobSolid` or a `PolynomialSurface`)
with the WebGL pipeline, from the `SolidBoundaryTessellator` mesh of its
bounds (see `GeometryTessellator.tessellateSolidBoundary`), cached by
`WebGLGeometryRenderer`. Blobs and polynomial surfaces are identified by
their parameters (so editing them produces a new mesh), other implicit solids
by identity.

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `lights` argument (see
`WebGLMeshRenderer.draw`); drawing is asynchronous because a GLSL source
arrives over `fetch`.
*/
export class WebGLImplicitSolidRenderer {
    private constructor() {}

    /**
    Draws the solid, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        solid: ImplicitSolid,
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
            solid,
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
