import { Gizmo2DDrawList, type LabelImageProvider, RGBColorPalettePainter, type RGBColorPalette } from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4RGBColorPaletteRenderer`.

Draws an `RGBColorPalette` over a viewport, as a HUD: the bar of
`RGBColorPalettePainter` (one band per color, a white frame, the name of the
palette and, for a selected color, two white triangles that point to it
and its code `#RRGGBB`),
drawn by `WebGLGizmo2DDrawListRenderer` with the WebGL2 pipeline. It is the
WebGL presentation of a palette, as `AwtRGBColorPaletteRenderer` is the AWT
one. The state of WebGL it changes is restored.

`prepare` has no Java counterpart: the WebGL renderers load their shaders
over `fetch`, and a host that draws the bar over a scene compiles them first
so that the first frame with the bar does not wait for them between the
scene and the bar. Java's `disposeGlResources` is left to the label images
of `WebGLGizmo2DDrawListRenderer`.
*/
export class WebGLRGBColorPaletteRenderer {
    private readonly listRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the name of the palette and of the code of the color
    */
    public constructor(provider: LabelImageProvider) {
        this.listRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the bar is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param palette the palette to draw
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        palette: RGBColorPalette,
        name: string,
        selectedColor: number,
        viewportStartX: number,
        viewportStartY: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.list.clear();
        RGBColorPalettePainter.paint(
            this.list,
            palette,
            name,
            selectedColor,
            viewportWidth,
            viewportHeight,
            this.listRenderer.getLabelImageCache(),
        );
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
