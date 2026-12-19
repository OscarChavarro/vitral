import {
    DoomTextureLumpPainter,
    Gizmo2DDrawList,
    type DoomPicture,
    type DoomTextureLump,
    type LabelImageProvider,
    type RGBColorPalette,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLDoomPictureRenderer } from "./WebGLDoomPictureRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Draws a `DoomTextureLump` over a viewport, as a HUD, where
`DoomTextureLumpPainter` places it: its picture at its own size (a texel is a
pixel) in the upper right corner with its labels, when it is animated its
animation playing under it, and the same picture enlarged by a whole factor in
the room at the left of them. The texels are drawn as
squares, without interpolation, in the colors of a palette, black where they
are transparent. The viewport starts at the lower left corner of the surface.
*/
export class WebGLDoomTextureLumpRenderer {
    private readonly frameRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();
    private readonly pictureRenderer = new WebGLDoomPictureRenderer();
    /** The texture whose images are kept */
    private texture: DoomTextureLump | null = null;

    /**
    @param provider rasterizer of the labels
    */
    public constructor(provider: LabelImageProvider) {
        this.frameRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the texture is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLDoomPictureRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param texture the texture to draw
    @param palette the colors of its texels
    @param tic the tic of its animation, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        texture: DoomTextureLump,
        palette: RGBColorPalette,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        if (texture !== this.texture) {
            this.pictureRenderer.releaseImages(gl);
            this.texture = texture;
        }
        const measurer = this.frameRenderer.getLabelImageCache();
        const pictures: [number, DoomPicture][] = [
            [DoomTextureLumpPainter.MINI, texture.getPicture()],
            [DoomTextureLumpPainter.BIG, texture.getPicture()],
        ];
        if (texture.isAnimated()) {
            pictures.push([DoomTextureLumpPainter.ANIMATION, texture.getFrame(texture.getFrameAt(tic))]);
        }
        for (const [place, picture] of pictures) {
            const rectangle = DoomTextureLumpPainter.calculateRectangle(
                texture,
                place,
                tic,
                viewportWidth,
                viewportHeight,
                measurer,
            );
            await this.pictureRenderer.draw(gl, picture, palette, rectangle, viewportWidth, viewportHeight);
        }
        this.list.clear();
        DoomTextureLumpPainter.paint(this.list, texture, tic, viewportWidth, viewportHeight, measurer);
        await this.frameRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Releases the images of the texture and of the labels. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.pictureRenderer.releaseImages(gl);
        this.texture = null;
        this.frameRenderer.disposeGlResources(gl);
    }
}
