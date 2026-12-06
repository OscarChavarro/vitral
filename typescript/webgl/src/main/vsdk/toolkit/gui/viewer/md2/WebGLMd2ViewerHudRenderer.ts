import { RGBImageUncompressed } from "@vitral/base";
import { WebGLImageRenderer } from "../../../render/webgl/WebGLImageRenderer.js";
import type { Md2ViewerModel } from "./Md2ViewerModel.js";

/**
The HUD of `Md2AssetViewer`: a black strip across the top of the viewport
with the selected animation on the left and the object the XYZ keys move on
the right. It comes from the `Jogl4DebuggerHudRenderer` of
`java/testsuite/Jogl4Examples/MD2Example`, where `java.awt.Graphics2D` draws
the text on a `BufferedImage`; here an offscreen 2D canvas does, and its
pixels are copied into an `RGBImageUncompressed` that `WebGLImageRenderer`
draws.
*/
export class WebGLMd2ViewerHudRenderer {
    private static readonly HUD_HEIGHT = 64;
    private static readonly HUD_LEFT = 16;
    private static readonly HUD_BASELINE = 42;
    private static readonly HUD_FONT = "bold 20px sans-serif";

    private hudImage: RGBImageUncompressed | null = null;
    private hudContext: CanvasRenderingContext2D | null = null;
    private hudWidth = 0;
    private hudHeight = 0;

    public constructor(private readonly model: Md2ViewerModel) {}

    /** Compiles the program of `WebGLImageRenderer`, without drawing. */
    public async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
    }

    public async draw(gl: WebGL2RenderingContext): Promise<void> {
        const viewport: Int32Array = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const targetWidth: number = Math.max(1, viewport[2]!);
        const targetHeight: number = Math.min(WebGLMd2ViewerHudRenderer.HUD_HEIGHT, Math.max(1, viewport[3]!));
        this.ensureHudBuffers(targetWidth, targetHeight);

        const md2Mesh = this.model.getMd2Mesh();
        const totalAnimations: number = Math.max(1, md2Mesh.getMaxAnimationInd() + 1);
        const selectedAnimation: number = Math.min(md2Mesh.getCurrentAnimationInd() + 1, totalAnimations);
        const animationName: string =
            md2Mesh.numFrames > 0 ? md2Mesh.getAnimationName(md2Mesh.getCurrentAnimationInd()) : "";
        const msg: string =
            "Selected animation [1, 2]: " +
            String(selectedAnimation) +
            "/" +
            String(totalAnimations) +
            " " +
            animationName.toUpperCase();
        const selectedObjectMsg: string = "Selected object to move with XYZ [3, 4]: " + this.getSelectedObjectName();

        const g: CanvasRenderingContext2D = this.hudContext!;
        g.fillStyle = "#000000";
        g.fillRect(0, 0, this.hudWidth, this.hudHeight);
        g.fillStyle = "#ffffff";
        g.font = WebGLMd2ViewerHudRenderer.HUD_FONT;
        g.textBaseline = "alphabetic";
        g.fillText(msg, WebGLMd2ViewerHudRenderer.HUD_LEFT, WebGLMd2ViewerHudRenderer.HUD_BASELINE);
        const rightX: number = Math.max(
            WebGLMd2ViewerHudRenderer.HUD_LEFT,
            this.hudWidth - WebGLMd2ViewerHudRenderer.HUD_LEFT - g.measureText(selectedObjectMsg).width,
        );
        g.fillText(selectedObjectMsg, rightX, WebGLMd2ViewerHudRenderer.HUD_BASELINE);

        const rendered: Uint8ClampedArray = g.getImageData(0, 0, this.hudWidth, this.hudHeight).data;
        const hudImage: RGBImageUncompressed = this.hudImage!;
        for (let y = 0; y < this.hudHeight; y++) {
            for (let x = 0; x < this.hudWidth; x++) {
                const base: number = (y * this.hudWidth + x) * 4;
                hudImage.putPixel(x, y, rendered[base]!, rendered[base + 1]!, rendered[base + 2]!);
            }
        }

        WebGLImageRenderer.unload(gl, hudImage);
        gl.viewport(viewport[0]!, viewport[1]! + viewport[3]! - this.hudHeight, this.hudWidth, this.hudHeight);
        await WebGLImageRenderer.draw(gl, hudImage);
        gl.viewport(viewport[0]!, viewport[1]!, viewport[2]!, viewport[3]!);
    }

    public dispose(gl: WebGL2RenderingContext): void {
        if (this.hudImage !== null) {
            WebGLImageRenderer.unload(gl, this.hudImage);
        }
        this.hudImage = null;
        this.hudContext = null;
    }

    private ensureHudBuffers(width: number, height: number): void {
        if (
            this.hudImage !== null &&
            this.hudContext !== null &&
            this.hudWidth === width &&
            this.hudHeight === height
        ) {
            return;
        }
        this.hudWidth = width;
        this.hudHeight = height;
        this.hudImage = new RGBImageUncompressed();
        this.hudImage.init(width, height);
        const canvas = document.createElement("canvas");
        canvas.width = width;
        canvas.height = height;
        const context = canvas.getContext("2d", { willReadFrequently: true });
        if (context === null) {
            throw new Error("The MD2 viewer needs a 2D canvas context for its HUD");
        }
        this.hudContext = context;
    }

    private getSelectedObjectName(): string {
        const selected = this.model.getSelectedObject();
        return selected < 0 ? "Camera" : "Light " + String(selected + 1);
    }
}
