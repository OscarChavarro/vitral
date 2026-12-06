import { Gizmo2DDrawList, JavaMath, LabelImageCache, Matrix4x4d, type LabelImageProvider } from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer`.

Draws a `Gizmo2DDrawList` over a viewport with the WebGL2 pipeline: the WebGL
backend of the 2D presentations of the gizmos (`InputGizmo2DPainter`, the
labels of `TranslateGizmo2DPainter` and `RotateGizmo2DPainter`...).

Polygons (which must be convex) are drawn as triangle fans, lines with
{@link WebGLLineRenderer} and labels as textured quads with the images of a
`LabelImageCache`, all over the whole surface of the viewport set and
clipped to the area of the viewport with the scissor test. The state changed
is restored.

There must be one renderer for each list drawn in a frame, as the images of
the labels not drawn in a call are released at its end.

Drawing is asynchronous, as the renderers it uses load their shaders over
`fetch`; Java's `glPolygonMode` call has no counterpart, as WebGL only
rasterizes filled polygons.
*/
export class WebGLGizmo2DDrawListRenderer {
    private static readonly QUAD_UVS = new Float32Array([0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1]);

    private readonly labelImageCache: LabelImageCache;

    /**
    @param provider rasterizer of the texts of the labels
    */
    public constructor(provider: LabelImageProvider) {
        this.labelImageCache = new LabelImageCache(provider);
    }

    /**
    @return the measurer of the texts as this renderer draws them, for the
    painters that lay out labels
    */
    public getLabelImageCache(): LabelImageCache {
        return this.labelImageCache;
    }

    /**
    @param gl WebGL context
    @param list primitives, in pixels of the viewport from its upper left
    corner
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param surfaceWidth width of the surface, in pixels (0 to take it from
    the current WebGL viewport)
    @param surfaceHeight height of the surface, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext | null,
        list: Gizmo2DDrawList | null,
        viewportStartX: number,
        viewportStartY: number,
        viewportWidth: number,
        viewportHeight: number,
        surfaceWidth: number,
        surfaceHeight: number,
    ): Promise<void> {
        if (gl === null || list === null) {
            return;
        }
        const currentViewport = gl.getParameter(gl.VIEWPORT) as Int32Array;

        if (surfaceWidth <= 0 || surfaceHeight <= 0) {
            surfaceWidth = currentViewport[0]! + currentViewport[2]!;
            surfaceHeight = currentViewport[1]! + currentViewport[3]!;
        }
        const scissorWasEnabled: boolean = gl.isEnabled(gl.SCISSOR_TEST);
        const previousScissor = gl.getParameter(gl.SCISSOR_BOX) as Int32Array;

        gl.viewport(0, 0, surfaceWidth, surfaceHeight);
        gl.enable(gl.SCISSOR_TEST);
        gl.scissor(viewportStartX, viewportStartY, viewportWidth, viewportHeight);
        gl.disable(gl.DEPTH_TEST);
        gl.disable(gl.CULL_FACE);
        gl.enable(gl.BLEND);
        gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);

        // Pixels of the viewport (from its upper left corner) to clip space
        const toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / surfaceWidth)
            .withVal(0, 3, (2.0 * viewportStartX) / surfaceWidth - 1.0)
            .withVal(1, 1, -2.0 / surfaceHeight)
            .withVal(1, 3, (2.0 * (viewportStartY + viewportHeight)) / surfaceHeight - 1.0);

        for (const p of list.getPrimitivesInDrawingOrder()) {
            switch (p.getKind()) {
                case Gizmo2DDrawList.Kind.POLYGON:
                    await WebGLGizmo2DDrawListRenderer.drawPolygon(gl, toClip, p);
                    break;
                case Gizmo2DDrawList.Kind.LINE:
                    await WebGLGizmo2DDrawListRenderer.drawLine(gl, toClip, p);
                    break;
                case Gizmo2DDrawList.Kind.LABEL:
                    await this.drawLabel(gl, toClip, p);
                    break;
            }
        }

        gl.disable(gl.BLEND);
        gl.enable(gl.DEPTH_TEST);
        gl.scissor(previousScissor[0]!, previousScissor[1]!, previousScissor[2]!, previousScissor[3]!);
        if (!scissorWasEnabled) {
            gl.disable(gl.SCISSOR_TEST);
        }
        gl.viewport(currentViewport[0]!, currentViewport[1]!, currentViewport[2]!, currentViewport[3]!);
        for (const image of this.labelImageCache.releaseUnused()) {
            WebGLImageRenderer.unload(gl, image);
        }
    }

    private static async drawPolygon(
        gl: WebGL2RenderingContext,
        toClip: Matrix4x4d,
        p: Gizmo2DDrawList.Primitive,
    ): Promise<void> {
        const n = p.getNumberOfVertices();
        const positions = new Float32Array(n * 3);
        const colors = new Float32Array(n * 4);
        const c = p.getColor();

        for (let i = 0; i < n; i++) {
            positions[3 * i] = p.getX(i);
            positions[3 * i + 1] = p.getY(i);
            colors[4 * i] = c.r();
            colors[4 * i + 1] = c.g();
            colors[4 * i + 2] = c.b();
            colors[4 * i + 3] = p.getOpacity();
        }
        await WebGLColoredPrimitiveRenderer.draw(gl, toClip, gl.TRIANGLE_FAN, positions, colors);
    }

    private static async drawLine(
        gl: WebGL2RenderingContext,
        toClip: Matrix4x4d,
        p: Gizmo2DDrawList.Primitive,
    ): Promise<void> {
        const c = p.getColor();
        const positions = new Float32Array([p.getX(0), p.getY(0), 0, p.getX(1), p.getY(1), 0]);
        const colors = new Float32Array([c.r(), c.g(), c.b(), c.r(), c.g(), c.b()]);

        await WebGLLineRenderer.drawLines(gl, toClip, positions, colors, p.getWidth());
    }

    private async drawLabel(
        gl: WebGL2RenderingContext,
        toClip: Matrix4x4d,
        p: Gizmo2DDrawList.Primitive,
    ): Promise<void> {
        const image = this.labelImageCache.get(p.getText() ?? "", p.getColor(), p.getFontSize());
        const width = image.getXSize();
        const height = image.getYSize();
        let x0 = p.getX(0);
        let y1 = p.getY(0);

        if (p.getAlignment() === Gizmo2DDrawList.Alignment.CENTER) {
            x0 -= width / 2;
            y1 += height / 2;
        }
        x0 = JavaMath.round(x0);
        y1 = JavaMath.round(y1);
        const x1 = x0 + width;
        const y0 = y1 - height;
        // The rows of the image go up: its first row is the lower one
        const positions = new Float32Array([x0, y1, 0, x1, y1, 0, x1, y0, 0, x0, y1, 0, x1, y0, 0, x0, y0, 0]);
        const texture = WebGLImageRenderer.activate(gl, image);

        await WebGLImageRenderer.drawTexturedQuad(
            gl,
            texture,
            toClip,
            positions,
            WebGLGizmo2DDrawListRenderer.QUAD_UVS,
            1.0,
            1.0,
            1.0,
        );
    }

    /**
    Deletes the textures of the labels.
    @param gl WebGL context
    */
    public disposeGlResources(gl: WebGL2RenderingContext): void {
        for (const image of this.labelImageCache.releaseAll()) {
            WebGLImageRenderer.unload(gl, image);
        }
    }

    /**
    Forgets the textures of the labels, because the context that owned them
    is gone; they are created again when needed.
    */
    public invalidateGlResources(): void {
        this.labelImageCache.releaseAll();
    }
}
