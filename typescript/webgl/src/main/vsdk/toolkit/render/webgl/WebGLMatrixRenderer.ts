import { Gizmo3DDrawList, Matrix4x4d, MatrixAxesPainter } from "@vitral/base";
import { WebGLCameraRenderer } from "./WebGLCameraRenderer.js";

export class WebGLMatrixRenderer {
    public static activate(matrix: Matrix4x4d): Float32Array {
        return matrix.exportToFloatArrayColumnOrder();
    }

    public static draw(gl: WebGL2RenderingContext, matrix: Matrix4x4d): void;
    public static draw(gl: WebGL2RenderingContext, modelViewProjection: Matrix4x4d, matrix: Matrix4x4d): void;
    public static draw(
        gl: WebGL2RenderingContext,
        modelViewProjectionOrMatrix: Matrix4x4d,
        maybeMatrix?: Matrix4x4d,
    ): void {
        const modelViewProjection =
            maybeMatrix === undefined ? Matrix4x4d.identityMatrix() : modelViewProjectionOrMatrix;
        const matrix = maybeMatrix ?? modelViewProjectionOrMatrix;

        const lines = new Gizmo3DDrawList();

        MatrixAxesPainter.paint(lines, matrix);
        WebGLCameraRenderer.drawLineList(gl, modelViewProjection, lines);
    }

    public static release(gl: WebGL2RenderingContext): void {
        WebGLCameraRenderer.dispose(gl);
    }
}
