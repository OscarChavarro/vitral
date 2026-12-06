import {
    type Prism,
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `OpenGL4PrismRenderer` of the C++ port (`cpp/opengl4`), the
counterpart of `WebGLTubeRenderer` for a `Prism`.

Renders a `Prism` with the WebGL pipeline: it is tessellated by `GeometryTessellator`
into one quadrilateral per wall (with the outward normal of its edge of the
base) and the two caps, triangulated by ear clipping
(`Prism.triangulateBase`); the mesh is cached by `WebGLGeometryRenderer`,
identified by the height and the vertices of the base.

Drawing is asynchronous because a GLSL source arrives over `fetch`.
*/
export class WebGLPrismRenderer {
    private constructor() {}

    /**
    Draws the prism, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        prism: Prism,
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
            prism,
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
