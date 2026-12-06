import {
    type TriangleMesh,
    type Camera,
    type Light,
    type Matrix4x4d,
    type RendererConfiguration,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.surface.Jogl4TriangleMeshRenderer`.

Renders a `TriangleMesh` with the WebGL pipeline: its triangles are copied
by `GeometryTessellator` with their normals and texture coordinates, and the mesh is
cached by `WebGLGeometryRenderer`, identified by the triangle mesh, as they
are not edited while shown. It is also the way to draw the triangle meshes
that other geometries are tessellated to.

Java's overloads for a single light and for a list of lights are one method
here, taken by the kind of the `lights` argument (see
`WebGLMeshRenderer.draw`); drawing is asynchronous because a GLSL source
arrives over `fetch`.
*/
export class WebGLTriangleMeshRenderer {
    private constructor() {}

    /**
    Draws the mesh, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        mesh: TriangleMesh,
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
            mesh,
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
