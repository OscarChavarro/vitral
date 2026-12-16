import {
    DoomSectorFlatsPainter,
    Gizmo2DDrawList,
    Matrix4x4d,
    type DoomMapMedia,
    type DoomPicture,
    type DoomSector,
    type DoomSkyBackground,
    type LabelImageProvider,
    type RGBImageUncompressed,
} from "@vitral/base";
import type { WebGLDoomImageRenderer } from "./doom/WebGLDoomImageRenderer.js";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
Draws the flats of a `DoomSector` over a viewport, as a HUD: its ceiling over
its floor, in the upper left corner where `DoomSectorFlatsPainter` places
them, each one with its name, with the images of the renderer of the map
(`WebGLDoomImageRenderer`) at a tic of their animations, and the picture of
the sky of the map where the flat is the one of the sky. The texels are drawn
as squares, without interpolation. The viewport starts at the lower left
corner of the surface.
*/
export class WebGLDoomSectorFlatsRenderer {
    private readonly backgroundRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly frameRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly list = new Gizmo2DDrawList();
    /** The sky drawn last, and its RGB copy */
    private skyPicture: DoomPicture | null = null;
    private skyImage: RGBImageUncompressed | null = null;

    /**
    @param provider rasterizer of the names of the flats
    */
    public constructor(provider: LabelImageProvider) {
        this.backgroundRenderer = new WebGLGizmo2DDrawListRenderer(provider);
        this.frameRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the programs the flats are drawn with, without drawing. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    @param gl WebGL context
    @param sector the sector whose flats are drawn
    @param sky the sky of the map of the sector
    @param media the media of the map of the sector, with the picture of its sky
    @param images the images of the map of the sector
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public async draw(
        gl: WebGL2RenderingContext,
        sector: DoomSector,
        sky: DoomSkyBackground,
        media: DoomMapMedia,
        images: WebGLDoomImageRenderer,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.updateSky(gl, media);
        this.list.clear();
        DoomSectorFlatsPainter.paintBackground(this.list, viewportWidth, viewportHeight);
        await this.backgroundRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
        await this.drawFlats(gl, sector, sky, images, tic, viewportWidth, viewportHeight);
        this.list.clear();
        DoomSectorFlatsPainter.paintFrame(
            this.list,
            sector,
            sky,
            viewportWidth,
            viewportHeight,
            this.frameRenderer.getLabelImageCache(),
        );
        await this.frameRenderer.draw(gl, this.list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Keeps an RGB copy of the sky of a media, and releases the one of the media before */
    private updateSky(gl: WebGL2RenderingContext, media: DoomMapMedia): void {
        const picture = media.getSky();
        if (picture === this.skyPicture) {
            return;
        }
        this.releaseSky(gl);
        this.skyPicture = picture;
        this.skyImage = picture.isEmpty() ? null : picture.exportToRgbImage(media.getPalette());
    }

    private releaseSky(gl: WebGL2RenderingContext): void {
        if (this.skyImage !== null) {
            WebGLImageRenderer.unload(gl, this.skyImage);
        }
        this.skyPicture = null;
        this.skyImage = null;
    }

    private async drawFlats(
        gl: WebGL2RenderingContext,
        sector: DoomSector,
        sky: DoomSkyBackground,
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
        for (let flat = DoomSectorFlatsPainter.CEILING; flat <= DoomSectorFlatsPainter.FLOOR; flat++) {
            const image = DoomSectorFlatsPainter.isSky(sector, flat, sky)
                ? this.skyImage
                : images.activate(
                      gl,
                      images.frameAt(images.indexOf(DoomSectorFlatsPainter.getFlatName(sector, flat), true), tic),
                  );
            const texture = image === null ? null : WebGLImageRenderer.activate(gl, image);
            if (image === null || texture === null) {
                continue;
            }
            const [x0, y0, x1, y1] = DoomSectorFlatsPainter.calculateRectangle(flat, viewportWidth, viewportHeight);
            const [u0, v0, u1, v1] = DoomSectorFlatsPainter.calculateTextureCoordinates(
                image.getXSize(),
                image.getYSize(),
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

    /** Releases the images of the names and of the sky. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.releaseSky(gl);
        this.backgroundRenderer.disposeGlResources(gl);
        this.frameRenderer.disposeGlResources(gl);
    }
}
