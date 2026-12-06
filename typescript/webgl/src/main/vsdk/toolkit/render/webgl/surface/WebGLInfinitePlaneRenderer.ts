import {
    GeometryTessellator,
    RendererConfiguration,
    type Camera,
    type InfinitePlane,
    type Light,
    type Matrix4x4d,
    type RGBImageUncompressed,
    type SimpleMaterial,
} from "@vitral/base";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";
import { WebGLMeshRenderer, type WebGLMesh } from "../WebGLMeshRenderer.js";
import { WebGLMinMaxRenderer } from "../WebGLMinMaxRenderer.js";
import { WebGLSelectionCornersRenderer } from "../WebGLSelectionCornersRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.surface.Jogl4InfinitePlaneRenderer`.

Renders an `InfinitePlane` with the WebGL pipeline. As in
`Jogl2InfinitePlaneRenderer`, a finite part of the plane is shown: a square
of `GeometryTessellator.INFINITE_PLANE_SIZE` units centered at the point of
the plane closest to the origin, divided into
`GeometryTessellator.INFINITE_PLANE_TILES` cells per side. The square is visible from both sides.

The bounding volume of an infinite plane is infinite, so the bounding volume
and the selection corners are drawn around the square shown.
*/
export class WebGLInfinitePlaneRenderer {
    private constructor() {}

    /**
    Draws the plane, with the passes selected by the configuration (see
    `WebGLMeshRenderer`).

    @param gl WebGL context
    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        plane: InfinitePlane,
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
            plane,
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
    Draws the mesh of the square shown for a plane. Its bounding volume is
    infinite, so the bounding volume and the selection corners are drawn
    around the square instead.
    @param gl WebGL context
    @param mesh mesh of the plane, built by `GeometryTessellator`
    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    public static async drawMesh(
        gl: WebGL2RenderingContext,
        mesh: WebGLMesh,
        plane: InfinitePlane,
        camera: Camera | null,
        lights: Light | Iterable<Light | null> | null,
        material: SimpleMaterial | null,
        quality: RendererConfiguration,
        textureMap: RGBImageUncompressed | null,
        normalMap: RGBImageUncompressed | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        const meshQuality: RendererConfiguration = new RendererConfiguration();

        meshQuality.clone(quality);
        meshQuality.setBoundingVolume(false);
        meshQuality.setSelectionCorners(false);
        await WebGLMeshRenderer.draw(
            gl,
            mesh,
            plane,
            camera,
            lights,
            material,
            meshQuality,
            textureMap,
            normalMap,
            localTransform,
        );

        const shown: Float64Array = WebGLInfinitePlaneRenderer.calculateShownMinMax(plane);
        if (quality.isBoundingVolumeSet()) {
            await WebGLMinMaxRenderer.drawMinMax(gl, shown, camera, localTransform ?? undefined);
        }
        if (quality.isSelectionCornersSet()) {
            await WebGLSelectionCornersRenderer.drawMinMax(gl, shown, camera, localTransform);
        }
    }

    /**
    @param plane a plane
    @return the bounding box of the square shown for the plane (see
    `GeometryTessellator.calculateInfinitePlaneShownMinMax`)
    */
    public static calculateShownMinMax(plane: InfinitePlane): Float64Array {
        return GeometryTessellator.calculateInfinitePlaneShownMinMax(plane);
    }
}
