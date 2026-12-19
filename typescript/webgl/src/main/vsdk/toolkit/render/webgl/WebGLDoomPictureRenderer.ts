import { Matrix4x4d, type DoomPicture, type RGBColorPalette, type RGBImageUncompressed } from "@vitral/base";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
Draws pictures of the Doom engine in rectangles of a viewport, as part of a
HUD: their texels are squares, without interpolation, in the colors of a
palette, black where they are transparent. It keeps the image of each picture
until another palette is used or `releaseImages` is called.
*/
export class WebGLDoomPictureRenderer {
    private palette: RGBColorPalette | null = null;
    private readonly images = new Map<DoomPicture, RGBImageUncompressed>();

    /** Compiles the program the pictures are drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
    }

    /** The RGB image of a picture, made once */
    private imageOf(
        gl: WebGL2RenderingContext,
        picture: DoomPicture,
        palette: RGBColorPalette,
    ): RGBImageUncompressed | null {
        if (palette !== this.palette) {
            this.releaseImages(gl);
            this.palette = palette;
        }
        if (picture.isEmpty()) {
            return null;
        }
        let image = this.images.get(picture);
        if (image === undefined) {
            image = picture.exportToRgbImage(palette);
            this.images.set(picture, image);
        }
        return image;
    }

    /**
    @param gl WebGL context
    @param picture the picture to draw; an empty one draws nothing
    @param palette the colors of its texels
    @param rectangle left, top, right and bottom, in pixels from the upper left corner of the viewport
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        picture: DoomPicture,
        palette: RGBColorPalette,
        rectangle: [number, number, number, number],
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        const image = this.imageOf(gl, picture, palette);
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

    /** Releases the images of the pictures. PRE: the context that drew them is the given one. */
    public releaseImages(gl: WebGL2RenderingContext): void {
        for (const image of this.images.values()) {
            WebGLImageRenderer.unload(gl, image);
        }
        this.images.clear();
        this.palette = null;
    }
}
