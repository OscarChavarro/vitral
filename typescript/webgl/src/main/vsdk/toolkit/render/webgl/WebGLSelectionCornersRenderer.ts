import { BoundingBoxPainter, Gizmo3DDrawList, Matrix4x4d, type Camera, type Geometry } from "@vitral/base";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4SelectionCornersRenderer`.

Draws the "selection corners" mark around an object (see
{@link SelectionCorners}, which holds its geometry). `WebGLMeshRenderer` draws
it when the rendering configuration asks for it
(`RendererConfiguration.isSelectionCornersSet()`), so every geometry drawn
through it supports the mark; it can also be drawn directly for anything with
a bounding box.
*/
export class WebGLSelectionCornersRenderer {
    private constructor() {}

    /**
    Draws the mark around the bounding box of a geometry.
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        geometry: Geometry | null,
        camera: Camera | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        if (geometry === null) {
            return;
        }
        await WebGLSelectionCornersRenderer.drawMinMax(gl, geometry.getMinMax(), camera, localTransform);
    }

    /**
    Draws the mark around a bounding box.

    @param minmax bounding box as given by `Geometry.getMinMax()`
    @param camera camera that views the box
    @param localTransform transformation from box space to world space; null
    for the identity
    */
    public static async drawMinMax(
        gl: WebGL2RenderingContext,
        minmax: ArrayLike<number> | null,
        camera: Camera | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        if (camera === null) {
            return;
        }
        const lines = new Gizmo3DDrawList();

        BoundingBoxPainter.paintSelectionCorners(lines, minmax);
        if (lines.getPrimitives().length === 0) {
            return;
        }
        const local: Matrix4x4d = localTransform !== null ? localTransform : Matrix4x4d.identityMatrix();

        await WebGLLineRenderer.drawLineList(gl, camera.calculateProjectionMatrix().multiply(local), lines);
    }
}
