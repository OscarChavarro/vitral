import {
    ColorRgb,
    Gizmo3DDrawList,
    Matrix4x4d,
    ParametricCurvePainter,
    type Camera,
    type ParametricCurve,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLLineRenderer } from "../WebGLLineRenderer.js";
import { WebGLMinMaxRenderer } from "../WebGLMinMaxRenderer.js";
import { WebGLSelectionCornersRenderer } from "../WebGLSelectionCornersRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.curve.Jogl4ParametricCurveRenderer`.

Renders a `ParametricCurve` with the WebGL pipeline. As in
`Jogl2ParametricCurveRenderer`, the polylines of `ParametricCurvePainter`
are drawn, unlit, with the wire color of the configuration, whatever its
surface and wire bits are (a curve has no surface). The points bit shows the
vertices of the polylines (see `ParametricCurvePainter.paintVertexCrosses`),
and the bounding volume and selection corners bits are honored as for any
geometry.

Java's two overloads (with and without a color) are one method here, with an
optional color.
*/
export class WebGLParametricCurveRenderer {
    private constructor() {}

    /**
    Draws the curve.

    @param gl WebGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space; null
    for the identity
    @param color color of the curve; when not given, the wire color of the
    configuration
    */
    public static async draw(
        gl: WebGL2RenderingContext | null,
        curve: ParametricCurve | null,
        camera: Camera | null,
        quality: RendererConfiguration | null,
        localTransform: Matrix4x4d | null,
        color?: ColorRgb,
    ): Promise<void> {
        const c: ColorRgb =
            color !== undefined
                ? color
                : quality !== null && quality.getWireColor() !== null
                  ? quality.getWireColor()
                  : new ColorRgb(1, 1, 1);

        if (
            gl === null ||
            curve === null ||
            camera === null ||
            quality === null ||
            curve.getTypes() === null ||
            curve.getTypes().length < 2
        ) {
            return;
        }
        const local: Matrix4x4d = localTransform !== null ? localTransform : Matrix4x4d.identityMatrix();
        const mvp: Matrix4x4d = camera.calculateProjectionMatrix().multiply(local);
        const lines: Gizmo3DDrawList = new Gizmo3DDrawList();

        ParametricCurvePainter.paintPolylines(lines, curve, c);
        if (quality.isPointsSet()) {
            ParametricCurvePainter.paintVertexCrosses(lines, curve);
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
