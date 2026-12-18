import {
    ArrayList,
    Gizmo2DDrawList,
    MediaPlayerBarPainter,
    type LabelImageProvider,
    type MediaPlayerBar,
    type PointLight,
    type PolyhedralBoundedSolid,
} from "@vitral/base";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLPolyhedralBoundedSolidRenderer } from "./volume/polyhedralBoundedSolid/WebGLPolyhedralBoundedSolidRenderer.js";

/**
Draws a `MediaPlayerBar` over a surface, as a HUD, the WebGL member of the family of the `MediaPlayerBarRenderer`s:
the scene of the bar, each body that it shows a `PolyhedralBoundedSolid` drawn with
`WebGLPolyhedralBoundedSolidRenderer` with its material and its placement, seen by the orthogonal camera of the
bar, in the view of the bar, over what the surface shows (only the depth buffer of the view is cleared first,
there is no background), and the texts of `MediaPlayerBarPainter` at its right. The surface starts at its lower
left corner.
*/
export class WebGLMediaPlayerBarRenderer {
    private readonly textRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the labels
    */
    public constructor(provider: LabelImageProvider) {
        this.textRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the bar is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLPolyhedralBoundedSolidRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param bar the bar, reshaped to the surface
    @param surfaceWidth width of the surface, in pixels
    @param surfaceHeight height of the surface, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        bar: MediaPlayerBar,
        surfaceWidth: number,
        surfaceHeight: number,
    ): Promise<void> {
        this.list.clear();
        MediaPlayerBarPainter.paint(this.list, bar, this.textRenderer.getLabelImageCache());
        await this.textRenderer.draw(gl, this.list, 0, 0, surfaceWidth, surfaceHeight, surfaceWidth, surfaceHeight);

        const viewport = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const scissorWasEnabled = gl.isEnabled(gl.SCISSOR_TEST);
        const x = bar.getPanelX();
        const y = bar.getViewportY();
        const width = bar.getPanelWidth();
        const height = bar.getPanelHeight();
        gl.viewport(x, y, width, height);
        gl.enable(gl.SCISSOR_TEST);
        gl.scissor(x, y, width, height);
        gl.clear(gl.DEPTH_BUFFER_BIT);
        gl.enable(gl.DEPTH_TEST);
        const lights = new ArrayList<PointLight>();
        lights.add(bar.getLight());
        for (const body of bar.getVisibleBodies()) {
            const solid = body.getGeometry();
            const material = body.getMaterial();
            if (solid === null || material === null) {
                continue;
            }
            await WebGLPolyhedralBoundedSolidRenderer.draw(
                gl,
                solid as PolyhedralBoundedSolid,
                bar.getCamera(),
                lights,
                material,
                bar.getQuality(),
                body.getTransformationMatrix(),
            );
        }
        if (!scissorWasEnabled) {
            gl.disable(gl.SCISSOR_TEST);
        }
        gl.viewport(viewport[0]!, viewport[1]!, viewport[2]!, viewport[3]!);
    }

    /** Releases the GPU objects of the bar. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        WebGLPolyhedralBoundedSolidRenderer.release(gl);
    }
}
