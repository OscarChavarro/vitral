import {
    Gizmo3DDrawList,
    Matrix4x4d,
    ParametricCurvePainter,
    type Camera,
    type NurbsCurve,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLLineRenderer } from "../WebGLLineRenderer.js";
import { WebGLMinMaxRenderer } from "../WebGLMinMaxRenderer.js";
import { WebGLSelectionCornersRenderer } from "../WebGLSelectionCornersRenderer.js";

/**
Renders a `NurbsCurve` with the WebGL pipeline. The segments of
`NurbsCurve.exportToCalligraphic3DBuffer` are drawn, unlit, with the wire
color of the configuration, whatever its surface and wire bits are (a curve
has no surface). The bounding volume and selection corners bits are honored
as for any geometry.
*/
export class WebGLNurbsCurveRenderer {
    private constructor() {}

    /**
    Draws the curve.

    @param gl WebGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space; null
    for the identity
    */
    public static async draw(
        gl: WebGL2RenderingContext | null,
        curve: NurbsCurve | null,
        camera: Camera | null,
        quality: RendererConfiguration | null,
        localTransform: Matrix4x4d | null,
    ): Promise<void> {
        if (gl === null || curve === null || camera === null || quality === null) {
            return;
        }
        const local: Matrix4x4d = localTransform !== null ? localTransform : Matrix4x4d.identityMatrix();
        const mvp: Matrix4x4d = camera.calculateProjectionMatrix().multiply(local);
        const lines: Gizmo3DDrawList = new Gizmo3DDrawList();
        const segments = curve.exportToCalligraphic3DBuffer();

        for (let i = 0; i < segments.getNumLines(); i++) {
            const ends = segments.get3DLine(i);
            lines.addSegment(ends[0]!, ends[1]!, quality.getWireColor(), ParametricCurvePainter.LINE_WIDTH, 0.0);
        }
        gl.enable(gl.DEPTH_TEST);
        gl.depthFunc(gl.LEQUAL);
        await WebGLLineRenderer.drawLineList(gl, mvp, lines);
        if (quality.isBoundingVolumeSet()) {
            await WebGLMinMaxRenderer.draw(gl, curve, camera, local);
        }
        if (quality.isSelectionCornersSet()) {
            await WebGLSelectionCornersRenderer.draw(gl, curve, camera, local);
        }
        gl.depthFunc(gl.LESS);
    }
}
