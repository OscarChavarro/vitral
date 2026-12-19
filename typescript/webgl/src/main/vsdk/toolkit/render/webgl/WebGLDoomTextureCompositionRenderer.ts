import {
    DoomTextureCompositionLayout,
    DoomTextureCompositionPainter,
    Gizmo2DDrawList,
    type DoomTextureComposition,
    type LabelImageProvider,
    type RGBColorPalette,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLDoomPictureRenderer } from "./WebGLDoomPictureRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Draws a `DoomTextureComposition` over a viewport, as a HUD: the wall texture
and its patches taken apart, where `DoomTextureCompositionLayout` places them,
with the frames and the labels of `DoomTextureCompositionPainter`. The
viewport starts at the lower left corner of the surface.
*/
export class WebGLDoomTextureCompositionRenderer {
    private readonly frameRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly pictureRenderer = new WebGLDoomPictureRenderer();
    private readonly list = new Gizmo2DDrawList();
    /** The places of the last composition, kept while it and the size of the viewport are the same */
    private composition: DoomTextureComposition | null = null;
    private layout: DoomTextureCompositionLayout | null = null;
    private layoutWidth = 0;
    private layoutHeight = 0;

    /**
    @param provider rasterizer of the labels
    */
    public constructor(provider: LabelImageProvider) {
        this.frameRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the composition is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLDoomPictureRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param composition the texture to draw
    @param palette the colors of its texels
    @param selectedPatch the patch to highlight, or -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        composition: DoomTextureComposition,
        palette: RGBColorPalette,
        selectedPatch: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        const measurer = this.frameRenderer.getLabelImageCache();
        if (composition !== this.composition) {
            this.pictureRenderer.releaseImages(gl);
        }
        let layout = this.layout;
        if (
            layout === null ||
            composition !== this.composition ||
            viewportWidth !== this.layoutWidth ||
            viewportHeight !== this.layoutHeight
        ) {
            layout = new DoomTextureCompositionLayout(composition, viewportWidth, viewportHeight, measurer);
            this.layout = layout;
            this.composition = composition;
            this.layoutWidth = viewportWidth;
            this.layoutHeight = viewportHeight;
        }
        const pictures = this.pictureRenderer;
        const whole = layout.getTextureRectangle();
        await pictures.draw(gl, composition.getTexture(), palette, whole, viewportWidth, viewportHeight);
        for (let patch = 0; patch < composition.getPatchCount(); patch++) {
            const rectangle = layout.getPatchRectangle(patch);
            const picture = composition.getPatchPicture(patch);
            await pictures.draw(gl, picture, palette, rectangle, viewportWidth, viewportHeight);
        }
        this.list.clear();
        DoomTextureCompositionPainter.paint(this.list, composition, layout, selectedPatch, viewportWidth, measurer);
        await this.frameRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Releases the images of the pictures and of the labels. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.pictureRenderer.releaseImages(gl);
        this.frameRenderer.disposeGlResources(gl);
        this.composition = null;
        this.layout = null;
    }
}
