import {
    Gizmo3DDrawList,
    InfinitePlaneGizmo3DPainter,
    Matrix4x4d,
    ReferenceFrameGizmo3DPainter,
    RotateGizmo3DPainter,
    ScaleGizmo3DPainter,
    TranslateGizmo3DPainter,
    type Camera,
    type InfinitePlaneGizmo,
    type ReferenceFrameGizmo,
    type RotateGizmo,
    type ScaleGizmo,
    type TranslateGizmo,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo3DDrawListRenderer`.

Draws the world space primitives of the gizmos (see `Gizmo3DDrawList`, built
by the 3D painters of `vsdk.toolkit.render.gizmo`) with the WebGL2 pipeline:
the triangles with {@link WebGLColoredPrimitiveRenderer} and the lines and
points with {@link WebGLLineRenderer}, the opaque ones first and then the translucent
ones, blended and without depth writes.

Usage (once per frame, after the transformation matrix of the gizmo has been
set):
<pre>
    await WebGLGizmo3DDrawListRenderer.drawTranslateGizmo(gl, gizmo, camera);
</pre>

The drawing calls are asynchronous because the renderers they use load their
shaders over `fetch`. Java's `glPolygonMode` call has no counterpart, as WebGL
only rasterizes filled polygons.
*/
export class WebGLGizmo3DDrawListRenderer {
    private constructor() {}

    /**
    Draws the primitives of a list over the current contents of the surface,
    with the current state of the depth test. The blending and depth mask
    states changed are restored.
    @param gl WebGL context
    @param list primitives to draw
    @param modelViewProjection matrix that takes them to clip space
    */
    public static async draw(
        gl: WebGL2RenderingContext | null,
        list: Gizmo3DDrawList | null,
        modelViewProjection: Matrix4x4d,
    ): Promise<void> {
        if (gl === null || list === null) {
            return;
        }
        let translucentPass = false;

        gl.disable(gl.CULL_FACE);
        gl.depthMask(true);
        for (const p of list.getPrimitivesInDrawingOrder()) {
            if (p.isTranslucent() && !translucentPass) {
                translucentPass = true;
                gl.enable(gl.BLEND);
                gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
                gl.depthMask(false);
            }
            if (p.getKind() === Gizmo3DDrawList.Kind.LINES) {
                await WebGLLineRenderer.drawLines(
                    gl,
                    modelViewProjection,
                    p.buildPositions(),
                    p.buildRgbColors(),
                    p.getLineWidth(),
                    p.getDepthBias(),
                );
            } else if (p.getKind() === Gizmo3DDrawList.Kind.POINTS) {
                await WebGLLineRenderer.drawPoints(
                    gl,
                    modelViewProjection,
                    p.buildPositions(),
                    p.buildRgbColors(),
                    p.getPointSize(),
                    p.getDepthBias(),
                );
            } else {
                await WebGLColoredPrimitiveRenderer.draw(
                    gl,
                    modelViewProjection,
                    WebGLGizmo3DDrawListRenderer.primitiveType(gl, p.getKind()),
                    p.buildPositions(),
                    p.buildRgbaColors(),
                    p.getDepthBias(),
                );
            }
        }
        if (translucentPass) {
            gl.depthMask(true);
            gl.disable(gl.BLEND);
        }
    }

    private static primitiveType(gl: WebGL2RenderingContext, kind: Gizmo3DDrawList.Kind): number {
        switch (kind) {
            case Gizmo3DDrawList.Kind.TRIANGLES:
                return gl.TRIANGLES;
            case Gizmo3DDrawList.Kind.TRIANGLE_STRIP:
                return gl.TRIANGLE_STRIP;
            case Gizmo3DDrawList.Kind.TRIANGLE_FAN:
                return gl.TRIANGLE_FAN;
            case Gizmo3DDrawList.Kind.LINES:
                return gl.LINES;
            case Gizmo3DDrawList.Kind.POINTS:
                return gl.POINTS;
        }
    }

    private static async drawWithDepthTest(
        gl: WebGL2RenderingContext,
        list: Gizmo3DDrawList,
        camera: Camera,
    ): Promise<void> {
        gl.enable(gl.DEPTH_TEST);
        await WebGLGizmo3DDrawListRenderer.draw(gl, list, camera.calculateProjectionMatrix());
    }

    /**
    @param gl WebGL context
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    public static async drawTranslateGizmo(
        gl: WebGL2RenderingContext | null,
        gizmo: TranslateGizmo | null,
        camera: Camera | null,
    ): Promise<void> {
        if (gl === null || gizmo === null || camera === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        TranslateGizmo3DPainter.paint(list, gizmo);
        await WebGLGizmo3DDrawListRenderer.drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl WebGL context
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    public static async drawRotateGizmo(
        gl: WebGL2RenderingContext | null,
        gizmo: RotateGizmo | null,
        camera: Camera | null,
    ): Promise<void> {
        if (gl === null || gizmo === null || camera === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        RotateGizmo3DPainter.paint(list, gizmo);
        await WebGLGizmo3DDrawListRenderer.drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl WebGL context
    @param gizmo gizmo to draw; its transformation matrix and scale must be
    set
    @param camera camera that views the gizmo
    */
    public static async drawScaleGizmo(
        gl: WebGL2RenderingContext | null,
        gizmo: ScaleGizmo | null,
        camera: Camera | null,
    ): Promise<void> {
        if (gl === null || gizmo === null || camera === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        ScaleGizmo3DPainter.paint(list, gizmo);
        await WebGLGizmo3DDrawListRenderer.drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl WebGL context
    @param gizmo gizmo to draw
    @param camera camera that views the gizmo
    */
    public static async drawInfinitePlaneGizmo(
        gl: WebGL2RenderingContext | null,
        gizmo: InfinitePlaneGizmo | null,
        camera: Camera | null,
    ): Promise<void> {
        if (gl === null || gizmo === null || camera === null) {
            return;
        }
        const list = new Gizmo3DDrawList();

        InfinitePlaneGizmo3DPainter.paint(list, gizmo, camera);
        await WebGLGizmo3DDrawListRenderer.drawWithDepthTest(gl, list, camera);
    }

    /**
    Draws the axes of a reference frame gizmo in a square area of the
    surface, with its lower left corner at the given position, without the
    depth test (its labels are drawn as a `Gizmo2DDrawList`, see
    `ReferenceFrameGizmo2DPainter.paintLabels`). The WebGL viewport is
    restored.
    @param gl WebGL context
    @param gizmo gizmo to draw
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param pixelStartX horizontal position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    @param pixelStartY vertical position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    */
    public static async drawReferenceFrameGizmo(
        gl: WebGL2RenderingContext | null,
        gizmo: ReferenceFrameGizmo | null,
        cameraRotation: Matrix4x4d | null,
        pixelStartX: number,
        pixelStartY: number,
    ): Promise<void> {
        if (gl === null || gizmo === null || cameraRotation === null || !gizmo.isVisible()) {
            return;
        }
        const list = new Gizmo3DDrawList();
        const size = gizmo.getSizeInPixels();

        ReferenceFrameGizmo3DPainter.paint(list, gizmo, cameraRotation);
        const previousViewport = gl.getParameter(gl.VIEWPORT) as Int32Array;
        gl.viewport(pixelStartX, pixelStartY, size, size);
        gl.disable(gl.DEPTH_TEST);
        // The primitives are already in the canonical space of the gizmo
        await WebGLGizmo3DDrawListRenderer.draw(gl, list, Matrix4x4d.identityMatrix());
        gl.viewport(previousViewport[0]!, previousViewport[1]!, previousViewport[2]!, previousViewport[3]!);
        gl.enable(gl.DEPTH_TEST);
    }

    /**
    Deletes the WebGL resources of the renderers this class uses.
    @param gl WebGL context
    */
    public static dispose(gl: WebGL2RenderingContext): void {
        WebGLLineRenderer.release(gl);
        WebGLColoredPrimitiveRenderer.release(gl);
    }
}
