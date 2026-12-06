import { BoundingBoxPainter, Camera, Gizmo3DDrawList, Matrix4x4d, type Geometry } from "@vitral/base";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4MinMaxRenderer`.

The twelve axis-aligned edges of a min/max box, their vertex order and their
yellow color are the Java ones, and they go out through the same line renderer.
Drawing is asynchronous here for the reason recorded across this package: a
browser reaches a GLSL source over `fetch`.
*/
export class WebGLMinMaxRenderer {
    private constructor() {}

    public static async draw(
        gl: WebGL2RenderingContext,
        geometry: Geometry | null,
        camera: Camera | null,
        modelViewLocal: Matrix4x4d = Matrix4x4d.identityMatrix(),
    ): Promise<void> {
        if (geometry === null) {
            return;
        }
        await WebGLMinMaxRenderer.drawMinMax(gl, geometry.getMinMax(), camera, modelViewLocal);
    }

    public static async drawMinMax(
        gl: WebGL2RenderingContext,
        minmax: Float64Array | number[] | null,
        camera: Camera | null,
        modelViewLocal: Matrix4x4d = Matrix4x4d.identityMatrix(),
    ): Promise<void> {
        if (minmax === null || minmax.length < 6 || camera === null) {
            return;
        }

        const lines = new Gizmo3DDrawList();

        BoundingBoxPainter.paintEdges(lines, minmax);
        const local: Matrix4x4d = modelViewLocal;
        const mvp: Matrix4x4d = camera.calculateProjectionMatrix().multiply(local);

        await WebGLLineRenderer.drawLineList(gl, mvp, lines);
    }

    public static dispose(gl: WebGL2RenderingContext): void {
        WebGLLineRenderer.release(gl);
    }
}
