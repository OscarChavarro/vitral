import {
    DoomSectorReachPairPainter,
    Gizmo2DDrawList,
    type DoomSectorReachPair,
    type LabelImageProvider,
} from "@vitral/base";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
The WebGL member of the family of the `DoomSectorReachPairRenderer`s.

Draws a cell of the REJECT matrix of a map of the Doom engine in the HUD: the rows of `DoomSectorReachPairPainter` (its
two sectors and what its bit says) in the upper left corner of the view, with `WebGLGizmo2DDrawListRenderer`. The sight
line between both sectors goes in the scene, with `WebGLDoomMapLineRenderer`.
*/
export class WebGLDoomSectorReachPairRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the rows
    */
    public constructor(provider: LabelImageProvider) {
        this.labelRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the shader programs before the first frame. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
    }

    public async draw(
        gl: WebGL2RenderingContext,
        pair: DoomSectorReachPair,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.labels.clear();
        DoomSectorReachPairPainter.paintHud(this.labels, pair);
        await this.labelRenderer.draw(gl, this.labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Releases the images of the rows. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.labelRenderer.disposeGlResources(gl);
    }
}
