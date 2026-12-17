import {
    DoomBspLineSegmentElevationPainter,
    Gizmo2DDrawList,
    type DoomBspLineSegmentElevation,
    type LabelImageProvider,
} from "@vitral/base";
import type { WebGLDoomImageRenderer } from "./doom/WebGLDoomImageRenderer.js";
import { WebGLDoomLineSideElevationRenderer } from "./WebGLDoomLineSideElevationRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";

/**
The WebGL member of the family of the `DoomBspLineSegmentElevationRenderer`s.

Draws a `DoomBspLineSegmentElevation` over a viewport, as a HUD: the wall of the side of the line of a line segment of
the BSP of a map of the Doom engine, with `WebGLDoomLineSideElevationRenderer`, the renderer of the elevations of the
sides, and over it the span of the line segment that `DoomBspLineSegmentElevationPainter` marks (the veil over the rest
of the wall, the cuts of the BSP, the frame of the span and its name), with `WebGLGizmo2DDrawListRenderer`.
*/
export class WebGLDoomBspLineSegmentElevationRenderer {
    private readonly sideRenderer: WebGLDoomLineSideElevationRenderer;
    private readonly spanRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the names of the side and of the line segment
    */
    public constructor(provider: LabelImageProvider) {
        this.sideRenderer = new WebGLDoomLineSideElevationRenderer(provider);
        this.spanRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the elevation is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLDoomLineSideElevationRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param elevation the wall of the side and the span of the line segment
    @param images the images of the map of the line segment
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        elevation: DoomBspLineSegmentElevation,
        images: WebGLDoomImageRenderer,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        await this.sideRenderer.draw(gl, elevation.getSide(), images, tic, viewportWidth, viewportHeight);
        this.list.clear();
        DoomBspLineSegmentElevationPainter.paintSpan(
            this.list,
            elevation,
            viewportWidth,
            viewportHeight,
            this.spanRenderer.getLabelImageCache(),
        );
        await this.spanRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Releases the images of the names. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.sideRenderer.release(gl);
        this.spanRenderer.disposeGlResources(gl);
    }
}
