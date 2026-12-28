import { Logger, NormalMapTexture, RGBImageUncompressed, VSDK } from "@vitral/base";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { Mipmaps, WebGLImageUploader } from "./WebGLImageUploader.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4RGBImageUncompressedRenderer`.

Java keys its `IdentityHashMap<RGBImageUncompressed, Integer>` on the image and
holds one entry per process, because a JOGL application owns a single `GL4`
context. A texture object belongs to the context that created it, so here the
identity map is nested inside a per-context `WeakMap`. A WebGL texture is an
object rather than an int, so Java's `textureId <= 0` failure sentinel is
`null`.
*/
export class WebGLRGBImageUncompressedRenderer {
    private static readonly compiledImages = new _WebGLContextCache<WeakMap<RGBImageUncompressed, WebGLTexture>>();

    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @param mipmaps where the smaller levels come from when the texture is made
    @return the texture, made the first time that the image is activated, or
    null if it can not be made
    */
    public static activate(
        gl: WebGL2RenderingContext,
        img: RGBImageUncompressed | null,
        unit = 0,
        mipmaps = Mipmaps.HARDWARE,
    ): WebGLTexture | null {
        if (img === null) {
            return null;
        }

        const compiledImages = WebGLRGBImageUncompressedRenderer.getCompiledImages(gl);
        let texture = compiledImages.get(img);
        if (texture === undefined) {
            const uploaded = WebGLRGBImageUncompressedRenderer.upload(gl, img, mipmaps);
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

    public static deactivate(gl: WebGL2RenderingContext, img: RGBImageUncompressed | null): void {
        if (img !== null && WebGLRGBImageUncompressedRenderer.getCompiledImages(gl).has(img)) {
            gl.bindTexture(gl.TEXTURE_2D, null);
        }
    }

    public static unload(gl: WebGL2RenderingContext, img: RGBImageUncompressed | null): void {
        if (img === null) {
            return;
        }
        const compiledImages = WebGLRGBImageUncompressedRenderer.getCompiledImages(gl);
        const texture = compiledImages.get(img);
        if (texture === undefined) {
            return;
        }
        compiledImages.delete(img);

        gl.deleteTexture(texture);
    }

    public static async draw(gl: WebGL2RenderingContext, img: RGBImageUncompressed): Promise<void> {
        const texture = WebGLRGBImageUncompressedRenderer.activate(gl, img);
        if (texture === null) {
            return;
        }

        gl.disable(gl.DEPTH_TEST);
        gl.disable(gl.CULL_FACE);

        await WebGLImageRenderer.drawLowerLeftOverlay(gl, texture, img.getXSize(), img.getYSize());

        gl.enable(gl.DEPTH_TEST);
    }

    private static upload(
        gl: WebGL2RenderingContext,
        img: RGBImageUncompressed,
        mipmaps: Mipmaps,
    ): WebGLTexture | null {
        if (img instanceof NormalMapTexture) {
            return WebGLRGBImageUncompressedRenderer.uploadNormalMap(gl, img);
        }
        const texture = WebGLImageUploader.createTexture(gl, img, mipmaps);
        if (texture === null) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "WebGLRGBImageUncompressedRenderer.upload",
                "RGBImageUncompressed has no raw image data",
            );
            return null;
        }
        texture.setFilters(gl, WebGLImageRenderer.minFilterParam(gl), WebGLImageRenderer.magFilterParam(gl));
        texture.deactivate(gl, 0);
        return texture.detach();
    }

    private static uploadNormalMap(gl: WebGL2RenderingContext, img: NormalMapTexture): WebGLTexture {
        const texture = gl.createTexture();
        if (texture === null) {
            throw new Error("Failed to create texture");
        }

        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, texture);

        gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
        // WebGL 2 requires OES_texture_float_linear to filter RGB32F.
        // RGB16F retains linear filtering on contexts without the extension.
        const normalFormat = gl.getExtension("OES_texture_float_linear") ? gl.RGB32F : gl.RGB16F;
        gl.texImage2D(
            gl.TEXTURE_2D,
            0,
            normalFormat,
            img.getXSize(),
            img.getYSize(),
            0,
            gl.RGB,
            gl.FLOAT,
            img.getFloatSamples(),
        );

        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.REPEAT);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.REPEAT);

        gl.bindTexture(gl.TEXTURE_2D, null);

        return texture;
    }

    private static getCompiledImages(gl: WebGL2RenderingContext): WeakMap<RGBImageUncompressed, WebGLTexture> {
        let compiledImages = WebGLRGBImageUncompressedRenderer.compiledImages.get(gl);
        if (compiledImages === undefined) {
            compiledImages = new WeakMap<RGBImageUncompressed, WebGLTexture>();
            WebGLRGBImageUncompressedRenderer.compiledImages.set(gl, compiledImages);
        }
        return compiledImages;
    }
}
