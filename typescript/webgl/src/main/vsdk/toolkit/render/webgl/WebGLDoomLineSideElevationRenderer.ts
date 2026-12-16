import {
    DoomLineSideElevationPainter,
    Gizmo2DDrawList,
    Matrix4x4d,
    type DoomLineSideElevation,
    type LabelImageProvider,
} from "@vitral/base";
import type { WebGLDoomImageRenderer } from "./doom/WebGLDoomImageRenderer.js";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the renderer of
the map (`WebGLDoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface.
*/
export class WebGLDoomLineSideElevationRenderer {
    private readonly backgroundRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly frameRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the name of the edge
    */
    public constructor(provider: LabelImageProvider) {
        this.backgroundRenderer = new WebGLGizmo2DDrawListRenderer(provider);
        this.frameRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the elevation is drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        elevation: DoomLineSideElevation,
        images: WebGLDoomImageRenderer,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.list.clear();
        DoomLineSideElevationPainter.paintBackground(this.list, elevation, viewportWidth, viewportHeight);
        await this.backgroundRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
        await WebGLDoomLineSideElevationRenderer.drawParts(gl, elevation, images, tic, viewportWidth, viewportHeight);
        this.list.clear();
        DoomLineSideElevationPainter.paintFrame(
            this.list,
            elevation,
            viewportWidth,
            viewportHeight,
            this.frameRenderer.getLabelImageCache(),
        );
        await this.frameRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    private static async drawParts(
        gl: WebGL2RenderingContext,
        elevation: DoomLineSideElevation,
        images: WebGLDoomImageRenderer,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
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
        for (let i = 0; i < elevation.getParts().size(); i++) {
            const part = elevation.getParts().get(i);
            const image = images.activate(gl, images.frameAt(images.indexOf(part.getImage(), false), tic));
            const texture = image === null ? null : WebGLImageRenderer.activate(gl, image);
            if (image === null || texture === null) {
                continue;
            }
            const [x0, y0, x1, y1] = DoomLineSideElevationPainter.calculateRectangle(
                elevation,
                part,
                viewportWidth,
                viewportHeight,
            );
            const [u0, v0, u1, v1] = DoomLineSideElevationPainter.calculateTextureCoordinates(
                part,
                image.getXSize(),
                image.getYSize(),
                tic,
            );
            // The renderers of the map share the texture, and keep their own filter
            const filter = gl.getTexParameter(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER) as number;
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
            await WebGLImageRenderer.drawTexturedQuad(
                gl,
                texture,
                toClip,
                new Float32Array([x0, y1, 0, x1, y1, 0, x1, y0, 0, x0, y1, 0, x1, y0, 0, x0, y0, 0]),
                new Float32Array([u0, v1, u1, v1, u1, v0, u0, v1, u1, v0, u0, v0]),
                1.0,
                1.0,
                1.0,
            );
            WebGLImageRenderer.activate(gl, image);
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, filter);
            WebGLImageRenderer.deactivate(gl, image);
        }
        if (cullFaceWasEnabled) {
            gl.enable(gl.CULL_FACE);
        }
        if (depthTestWasEnabled) {
            gl.enable(gl.DEPTH_TEST);
        }
    }

    /** Releases the images of the names. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.backgroundRenderer.disposeGlResources(gl);
        this.frameRenderer.disposeGlResources(gl);
    }
}
