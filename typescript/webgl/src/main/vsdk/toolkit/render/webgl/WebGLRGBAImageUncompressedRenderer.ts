import { Logger, RGBAImageUncompressed, VSDK } from "@vitral/base";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { Mipmaps, WebGLImageUploader } from "./WebGLImageUploader.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4RGBAImageUncompressedRenderer`. The
identity map and the texture-object sentinel follow the same two runtime
boundaries documented in {@link WebGLRGBImageUncompressedRenderer}.
*/
export class WebGLRGBAImageUncompressedRenderer {
    private static readonly compiledImages = new _WebGLContextCache<WeakMap<RGBAImageUncompressed, WebGLTexture>>();

    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @param mipmaps where the smaller levels come from when the texture is made
    @return the texture, made the first time that the image is activated, or
    null if it can not be made
    */
    public static activate(
        gl: WebGL2RenderingContext,
        img: RGBAImageUncompressed | null,
        unit = 0,
        mipmaps = Mipmaps.HARDWARE,
    ): WebGLTexture | null {
        if (img === null) {
            return null;
        }

        const compiledImages = WebGLRGBAImageUncompressedRenderer.getCompiledImages(gl);
        let texture = compiledImages.get(img);
        if (texture === undefined) {
            const uploaded = WebGLRGBAImageUncompressedRenderer.upload(gl, img, mipmaps);
            if (uploaded === null) {
                return null;
            }
            texture = uploaded;
            compiledImages.set(img, texture);
        }

        gl.activeTexture(gl.TEXTURE0 + unit);
        gl.bindTexture(gl.TEXTURE_2D, texture);
        return texture;
    }

    public static deactivate(gl: WebGL2RenderingContext, img: RGBAImageUncompressed | null): void {
        if (img !== null && WebGLRGBAImageUncompressedRenderer.getCompiledImages(gl).has(img)) {
            gl.bindTexture(gl.TEXTURE_2D, null);
        }
    }

    public static unload(gl: WebGL2RenderingContext, img: RGBAImageUncompressed | null): void {
        if (img === null) {
            return;
        }
        const compiledImages = WebGLRGBAImageUncompressedRenderer.getCompiledImages(gl);
        const texture = compiledImages.get(img);
        if (texture === undefined) {
            return;
        }
        compiledImages.delete(img);

        gl.deleteTexture(texture);
    }

    public static async draw(gl: WebGL2RenderingContext, img: RGBAImageUncompressed): Promise<void> {
        const texture = WebGLRGBAImageUncompressedRenderer.activate(gl, img);
        if (texture === null) {
            return;
        }

        gl.disable(gl.DEPTH_TEST);
        gl.disable(gl.CULL_FACE);
        gl.enable(gl.BLEND);
        gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);

        await WebGLImageRenderer.drawLowerLeftOverlay(gl, texture, img.getXSize(), img.getYSize());

        gl.disable(gl.BLEND);
        gl.enable(gl.DEPTH_TEST);
    }

    private static upload(
        gl: WebGL2RenderingContext,
        img: RGBAImageUncompressed,
        mipmaps: Mipmaps,
    ): WebGLTexture | null {
        const texture = WebGLImageUploader.createTexture(gl, img, mipmaps);
        if (texture === null) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "WebGLRGBAImageUncompressedRenderer.upload",
                "RGBAImageUncompressed has no raw image data",
            );
            return null;
        }
        texture.setFilters(gl, WebGLImageRenderer.minFilterParam(gl), WebGLImageRenderer.magFilterParam(gl));
        texture.deactivate(gl, 0);
        return texture.detach();
    }

    private static getCompiledImages(gl: WebGL2RenderingContext): WeakMap<RGBAImageUncompressed, WebGLTexture> {
        let compiledImages = WebGLRGBAImageUncompressedRenderer.compiledImages.get(gl);
        if (compiledImages === undefined) {
            compiledImages = new WeakMap<RGBAImageUncompressed, WebGLTexture>();
            WebGLRGBAImageUncompressedRenderer.compiledImages.set(gl, compiledImages);
        }
        return compiledImages;
    }
}
