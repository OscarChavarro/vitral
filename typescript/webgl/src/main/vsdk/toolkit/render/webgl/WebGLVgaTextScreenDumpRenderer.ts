import { Matrix4x4d, type RGBImageUncompressed, type VgaFont, VgaTextScreenDump } from "@vitral/base";
import { TextureFilterMode, WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4VgaTextScreenDumpRenderer`.

Draws a `VgaTextScreenDump` over a viewport: the image that
`VgaTextScreenDump.computeImage` gives, scaled by the largest whole factor
that fits in the viewport (`getScale`), centered, and with the nearest texel,
so that each pixel of the screen of text is a square of the same size. The
image is computed again only when the screen or the font change. The state
of WebGL it changes is restored.

`prepare` has no Java counterpart, as in `WebGLRGBColorPaletteRenderer`: a
host that draws the screen over a scene compiles the program first.
*/
export class WebGLVgaTextScreenDumpRenderer {
    // The rows of the image go up in its texture: its first row is the lower one
    private static readonly QUAD_UVS = new Float32Array([0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1]);

    private dump: VgaTextScreenDump | null = null;
    private font: VgaFont | null = null;
    private image: RGBImageUncompressed | null = null;

    /** Compiles the program the image is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param dump the screen of text
    @param font the font of its characters
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        dump: VgaTextScreenDump,
        font: VgaFont,
        viewportStartX: number,
        viewportStartY: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        if (dump !== this.dump || font !== this.font || this.image === null) {
            this.disposeGlResources(gl);
            this.dump = dump;
            this.font = font;
            this.image = dump.computeImage(font, true);
        }
        const image = this.image;
        const width = image.getXSize();
        const height = image.getYSize();
        const scale = VgaTextScreenDump.getScale(width, height, viewportWidth, viewportHeight);
        const x0 = viewportStartX + VgaTextScreenDump.getOffset(width, scale, viewportWidth);
        const y0 = viewportStartY + VgaTextScreenDump.getOffset(height, scale, viewportHeight);
        const x1 = x0 + width * scale;
        const y1 = y0 + height * scale;

        const viewport = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const surfaceWidth = viewport[0]! + viewport[2]!;
        const surfaceHeight = viewport[1]! + viewport[3]!;
        const depthTestWasEnabled = gl.isEnabled(gl.DEPTH_TEST);
        const cullFaceWasEnabled = gl.isEnabled(gl.CULL_FACE);
        gl.viewport(0, 0, surfaceWidth, surfaceHeight);
        gl.disable(gl.DEPTH_TEST);
        gl.disable(gl.CULL_FACE);

        // Pixels of the surface (from its lower left corner) to clip space
        const toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / surfaceWidth)
            .withVal(0, 3, -1.0)
            .withVal(1, 1, 2.0 / surfaceHeight)
            .withVal(1, 3, -1.0);
        const positions = new Float32Array([x0, y0, 0, x1, y0, 0, x1, y1, 0, x0, y0, 0, x1, y1, 0, x0, y1, 0]);
        const previousMode = WebGLImageRenderer.getTextureFilterMode();
        let texture: WebGLTexture | null;
        WebGLImageRenderer.setTextureFilterMode(TextureFilterMode.NEAREST);
        try {
            texture = WebGLImageRenderer.activate(gl, image);
        } finally {
            WebGLImageRenderer.setTextureFilterMode(previousMode);
        }
        await WebGLImageRenderer.drawTexturedQuad(
            gl,
            texture,
            toClip,
            positions,
            WebGLVgaTextScreenDumpRenderer.QUAD_UVS,
            1.0,
            1.0,
            1.0,
        );

        if (cullFaceWasEnabled) {
            gl.enable(gl.CULL_FACE);
        }
        if (depthTestWasEnabled) {
            gl.enable(gl.DEPTH_TEST);
        }
        gl.viewport(viewport[0]!, viewport[1]!, viewport[2]!, viewport[3]!);
    }

    /**
    Deletes the texture of the image.
    @param gl WebGL context
    */
    public disposeGlResources(gl: WebGL2RenderingContext): void {
        if (this.image !== null) {
            WebGLImageRenderer.unload(gl, this.image);
        }
        this.dump = null;
        this.font = null;
        this.image = null;
    }
}
