import { RGBImageUncompressed, type Vector3Dd } from "@vitral/base";
import { WebGLImageRenderer } from "../../../render/webgl/WebGLImageRenderer.js";
import type { Md2ViewerModel } from "./Md2ViewerModel.js";
import type { Md2ViewerSelectionGeometry } from "./Md2ViewerSelectionGeometry.js";

/** A text painted on an image, with the key of what was painted. */
interface HudText {
    readonly key: string;
    readonly image: RGBImageUncompressed;
}

/**
The HUD of `Md2AssetViewer`: a black strip across the top of the viewport
with the selected animation on the left and the object the XYZ keys move on
the right and, when an element of the model is selected, a strip across the
bottom that describes it and a label at each of its vertices (red for the
emphasized one). It comes from the `Jogl4DebuggerHudRenderer` of
`java/testsuite/Jogl4Examples/MD2Example`, where `java.awt.Graphics2D` draws
the text on a `BufferedImage`; here an offscreen 2D canvas does, and its
pixels are copied into an `RGBImageUncompressed` that `WebGLImageRenderer`
draws in a viewport of its own. A text is painted again only when it or its
size changes.
*/
export class WebGLMd2ViewerHudRenderer {
    private static readonly HUD_HEIGHT = 64;
    private static readonly HUD_LEFT = 16;
    private static readonly HUD_BASELINE = 42;
    private static readonly HUD_FONT = "bold 20px sans-serif";
    private static readonly LABEL_FONT = "bold 16px sans-serif";
    private static readonly LABEL_HEIGHT = 24;
    private static readonly LABEL_PADDING = 6;
    private static readonly LABEL_BASELINE = 17;
    private static readonly LABEL_OFFSET = 8;
    private static readonly MAX_LABELS = 64;

    private context: CanvasRenderingContext2D | null = null;
    private top: HudText | null = null;
    private bottom: HudText | null = null;
    private readonly labels = new Map<string, HudText>();

    public constructor(private readonly model: Md2ViewerModel) {}

    /** Compiles the program of `WebGLImageRenderer`, without drawing. */
    public async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
    }

    public async draw(gl: WebGL2RenderingContext, selection: Md2ViewerSelectionGeometry | null): Promise<void> {
        const viewport: Int32Array = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const x = viewport[0]!;
        const y = viewport[1]!;
        const width: number = Math.max(1, viewport[2]!);
        const height: number = Math.max(1, viewport[3]!);
        const stripHeight: number = Math.min(WebGLMd2ViewerHudRenderer.HUD_HEIGHT, height);

        if (selection !== null) {
            for (const corner of selection.getCorners()) {
                await this.drawLabel(gl, x, y, width, height, corner.position, corner.text, corner.emphasized);
            }
            this.bottom = this.strip(gl, this.bottom, width, stripHeight, selection.getDescription(), "");
            await this.drawImage(gl, this.bottom.image, x, y);
        }
        this.top = this.strip(gl, this.top, width, stripHeight, this.animationMessage(), this.selectedObjectMessage());
        await this.drawImage(gl, this.top.image, x, y + height - stripHeight);
        gl.viewport(x, y, width, height);
    }

    public dispose(gl: WebGL2RenderingContext): void {
        WebGLImageRenderer.unload(gl, this.top?.image ?? null);
        WebGLImageRenderer.unload(gl, this.bottom?.image ?? null);
        this.labels.forEach((label) => WebGLImageRenderer.unload(gl, label.image));
        this.labels.clear();
        this.top = null;
        this.bottom = null;
        this.context = null;
    }

    private animationMessage(): string {
        const md2Mesh = this.model.getMd2Mesh();
        const totalAnimations: number = Math.max(1, md2Mesh.getMaxAnimationInd() + 1);
        const selectedAnimation: number = Math.min(md2Mesh.getCurrentAnimationInd() + 1, totalAnimations);
        const animationName: string =
            md2Mesh.getNumFrames() > 0 ? md2Mesh.getAnimationName(md2Mesh.getCurrentAnimationInd()) : "";
        return (
            "Selected animation [1, 2]: " +
            String(selectedAnimation) +
            "/" +
            String(totalAnimations) +
            " " +
            animationName.toUpperCase()
        );
    }

    private selectedObjectMessage(): string {
        const selected = this.model.getSelectedObject();
        return (
            "Selected object to move with XYZ [3, 4]: " + (selected < 0 ? "Camera" : "Light " + String(selected + 1))
        );
    }

    /** A black strip with a text on the left and another on the right, painted again only when they change. */
    private strip(
        gl: WebGL2RenderingContext,
        current: HudText | null,
        width: number,
        height: number,
        left: string,
        right: string,
    ): HudText {
        const key = String(width) + "x" + String(height) + "|" + left + "|" + right;
        if (current !== null && current.key === key) {
            return current;
        }
        WebGLImageRenderer.unload(gl, current?.image ?? null);
        const image = this.paint(width, height, (g) => {
            g.fillStyle = "#000000";
            g.fillRect(0, 0, width, height);
            g.fillStyle = "#ffffff";
            g.font = WebGLMd2ViewerHudRenderer.HUD_FONT;
            g.fillText(left, WebGLMd2ViewerHudRenderer.HUD_LEFT, WebGLMd2ViewerHudRenderer.HUD_BASELINE);
            const rightX: number = Math.max(
                WebGLMd2ViewerHudRenderer.HUD_LEFT,
                width - WebGLMd2ViewerHudRenderer.HUD_LEFT - g.measureText(right).width,
            );
            g.fillText(right, rightX, WebGLMd2ViewerHudRenderer.HUD_BASELINE);
        });
        return { key, image };
    }

    /** A label next to the projection of a vertex; none when the vertex or the label is out of the viewport. */
    private async drawLabel(
        gl: WebGL2RenderingContext,
        x: number,
        y: number,
        width: number,
        height: number,
        position: Vector3Dd,
        text: string,
        emphasized: boolean,
    ): Promise<void> {
        const pixel = this.model.getCamera().projectPoint(position);
        if (pixel === null) {
            return;
        }
        const label = this.label(gl, text, emphasized);
        const left = Math.round(pixel.x()) + WebGLMd2ViewerHudRenderer.LABEL_OFFSET;
        const bottom = height - Math.round(pixel.y()) + WebGLMd2ViewerHudRenderer.LABEL_OFFSET;
        if (left + label.image.getXSize() > width || bottom + label.image.getYSize() > height) {
            return;
        }
        await this.drawImage(gl, label.image, x + left, y + bottom);
    }

    private label(gl: WebGL2RenderingContext, text: string, emphasized: boolean): HudText {
        const key = (emphasized ? "!" : " ") + text;
        const cached = this.labels.get(key);
        if (cached !== undefined) {
            return cached;
        }
        if (this.labels.size >= WebGLMd2ViewerHudRenderer.MAX_LABELS) {
            this.labels.forEach((label) => WebGLImageRenderer.unload(gl, label.image));
            this.labels.clear();
        }
        const measure = this.scratch(1, 1);
        measure.font = WebGLMd2ViewerHudRenderer.LABEL_FONT;
        const width = Math.ceil(measure.measureText(text).width) + 2 * WebGLMd2ViewerHudRenderer.LABEL_PADDING;
        const height = WebGLMd2ViewerHudRenderer.LABEL_HEIGHT;
        const image = this.paint(width, height, (g) => {
            g.fillStyle = emphasized ? "#b00000" : "#000000";
            g.fillRect(0, 0, width, height);
            g.fillStyle = "#ffffff";
            g.font = WebGLMd2ViewerHudRenderer.LABEL_FONT;
            g.fillText(text, WebGLMd2ViewerHudRenderer.LABEL_PADDING, WebGLMd2ViewerHudRenderer.LABEL_BASELINE);
        });
        const label = { key, image };
        this.labels.set(key, label);
        return label;
    }

    private async drawImage(
        gl: WebGL2RenderingContext,
        image: RGBImageUncompressed,
        x: number,
        y: number,
    ): Promise<void> {
        gl.viewport(x, y, image.getXSize(), image.getYSize());
        await WebGLImageRenderer.draw(gl, image);
    }

    private paint(width: number, height: number, painter: (g: CanvasRenderingContext2D) => void): RGBImageUncompressed {
        const g = this.scratch(width, height);
        g.textBaseline = "alphabetic";
        painter(g);
        const rendered: Uint8ClampedArray = g.getImageData(0, 0, width, height).data;
        const image = new RGBImageUncompressed();
        image.init(width, height);
        for (let row = 0; row < height; row++) {
            for (let column = 0; column < width; column++) {
                const base: number = (row * width + column) * 4;
                image.putPixel(column, row, rendered[base]!, rendered[base + 1]!, rendered[base + 2]!);
            }
        }
        return image;
    }

    private scratch(width: number, height: number): CanvasRenderingContext2D {
        if (this.context === null) {
            const context = document.createElement("canvas").getContext("2d", { willReadFrequently: true });
            if (context === null) {
                throw new Error("The MD2 viewer needs a 2D canvas context for its HUD");
            }
            this.context = context;
        }
        const canvas = this.context.canvas;
        if (canvas.width < width || canvas.height < height) {
            canvas.width = Math.max(canvas.width, width);
            canvas.height = Math.max(canvas.height, height);
        }
        this.context.clearRect(0, 0, canvas.width, canvas.height);
        return this.context;
    }
}
