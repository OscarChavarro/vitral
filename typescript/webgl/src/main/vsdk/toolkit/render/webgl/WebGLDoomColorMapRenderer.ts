import {
    type DoomColorMap,
    DoomColorMapPainter,
    Gizmo2DDrawList,
    type LabelImageProvider,
    type RGBColorPalette,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4DoomColorMapRenderer`.

Draws a `DoomColorMap` over a viewport, as a HUD: the bars of
`DoomColorMapPainter` (a palette A, the palette B that the map gives it, and
"A", a hollow arrow and "B" over them), drawn by
`WebGLGizmo2DDrawListRenderer` with the WebGL2 pipeline. The state of WebGL
it changes is restored.

`prepare` has no Java counterpart, as in `WebGLRGBColorPaletteRenderer`: a
host that draws the bars over a scene compiles the programs first. Java's
`disposeGlResources` is left to the label images of
`WebGLGizmo2DDrawListRenderer`.
*/
export class WebGLDoomColorMapRenderer {
    private readonly listRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the letters A and B
    */
    public constructor(provider: LabelImageProvider) {
        this.listRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the bars are drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param original the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        original: RGBColorPalette,
        map: DoomColorMap,
        viewportStartX: number,
        viewportStartY: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.list.clear();
        DoomColorMapPainter.paint(this.list, original, map, viewportWidth, viewportHeight);
        await this.listRenderer.draw(
            gl,
            this.list,
            viewportStartX,
            viewportStartY,
            viewportWidth,
            viewportHeight,
            0,
            0,
        );
    }
}
