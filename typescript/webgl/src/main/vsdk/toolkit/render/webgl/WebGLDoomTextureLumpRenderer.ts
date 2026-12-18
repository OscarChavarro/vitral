import {
    DoomTextureLumpPainter,
    Gizmo2DDrawList,
    Matrix4x4d,
    type DoomPicture,
    type DoomTextureLump,
    type LabelImageProvider,
    type RGBColorPalette,
    type RGBImageUncompressed,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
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
    /** The texture and the palette of the images kept, and the RGB image of each of its frames */
    private texture: DoomTextureLump | null = null;
    private palette: RGBColorPalette | null = null;
    private readonly images = new Map<DoomPicture, RGBImageUncompressed>();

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
        await WebGLImageRenderer.prepare(gl);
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
        if (texture !== this.texture || palette !== this.palette) {
            this.releaseImages(gl);
            this.texture = texture;
            this.palette = palette;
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
            await this.drawPicture(gl, picture, rectangle, viewportWidth, viewportHeight);
        }
        this.list.clear();
        DoomTextureLumpPainter.paint(this.list, texture, tic, viewportWidth, viewportHeight, measurer);
        await this.frameRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** The RGB image of a picture of the texture, made once */
    private imageOf(picture: DoomPicture): RGBImageUncompressed | null {
        if (picture.isEmpty() || this.palette === null) {
            return null;
        }
        let image = this.images.get(picture);
        if (image === undefined) {
            image = picture.exportToRgbImage(this.palette);
            this.images.set(picture, image);
        }
        return image;
    }

    private async drawPicture(
        gl: WebGL2RenderingContext,
        picture: DoomPicture,
        rectangle: [number, number, number, number],
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        const image = this.imageOf(picture);
        const texture = image === null ? null : WebGLImageRenderer.activate(gl, image);
        if (image === null || texture === null) {
            return;
        }
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
        const depthTestWasEnabled = gl.isEnabled(gl.DEPTH_TEST);
        const cullFaceWasEnabled = gl.isEnabled(gl.CULL_FACE);
        gl.disable(gl.DEPTH_TEST);
        gl.disable(gl.CULL_FACE);
        // Pixels of the viewport (from its upper left corner) to clip space
        const toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / viewportWidth)
            .withVal(0, 3, -1.0)
            .withVal(1, 1, -2.0 / viewportHeight)
            .withVal(1, 3, 1.0);
        const [x0, y0, x1, y1] = rectangle;
        await WebGLImageRenderer.drawTexturedQuad(
            gl,
            texture,
            toClip,
            new Float32Array([x0, y1, 0, x1, y1, 0, x1, y0, 0, x0, y1, 0, x1, y0, 0, x0, y0, 0]),
            new Float32Array([0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1]),
            1.0,
            1.0,
            1.0,
        );
        WebGLImageRenderer.deactivate(gl, image);
        if (cullFaceWasEnabled) {
            gl.enable(gl.CULL_FACE);
        }
        if (depthTestWasEnabled) {
            gl.enable(gl.DEPTH_TEST);
        }
    }

    private releaseImages(gl: WebGL2RenderingContext): void {
        for (const image of this.images.values()) {
            WebGLImageRenderer.unload(gl, image);
        }
        this.images.clear();
        this.texture = null;
        this.palette = null;
    }

    /** Releases the images of the texture and of the labels. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.releaseImages(gl);
        this.frameRenderer.disposeGlResources(gl);
    }
}
