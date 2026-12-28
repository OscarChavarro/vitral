import { ImageOperations, Logger, VSDK, type RGBAImageCompressed } from "@vitral/base";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLImageTexture } from "./WebGLImageTexture.js";
import { Mipmaps, WebGLImageUploader } from "./WebGLImageUploader.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4RGBAImageCompressedRenderer`.

This is the renderer that keeps a DXT-compressed image compressed all the way
to the GPU; for contexts where the hardware cannot, the image is decoded in
CPU by `RGBAImageCompressed.decompressToRgba`.

Runtime boundaries:

  - The identity map and the texture-object failure sentinel follow the same
    two adaptations documented in {@link WebGLRGBImageUncompressedRenderer}.
  - Java asks `gl.isExtensionAvailable` for the S3TC names; WebGL exposes the
    same functionality, and the very same enum values, through
    `getExtension("WEBGL_compressed_texture_s3tc")`, whose returned object is
    also where the enums live. Requesting the extension is what enables it, so
    availability and the enum lookup are one step here instead of two.
  - Java calls `glGenerateMipmap` on a compressed texture of a single level.
    WebGL forbids mipmap generation for compressed internal formats, so that
    texture only has its level and uses a non-mipmapped minification filter.
    With the levels of the file (`activateLevels`), all of them are used.
*/
export class WebGLRGBAImageCompressedRenderer {
    private static readonly compiledImages = new _WebGLContextCache<WeakMap<RGBAImageCompressed, WebGLTexture>>();

    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @return the texture, made the first time that the image is activated, or
    null if it can not be made
    */
    public static activate(gl: WebGL2RenderingContext, img: RGBAImageCompressed | null, unit = 0): WebGLTexture | null {
        return img === null ? null : WebGLRGBAImageCompressedRenderer.activateLevels(gl, [img], unit);
    }

    /**
    The same, for a texture that has the given levels.
    @param levels from the image to its smallest version, as
    `ImagePersistenceDds.importLevels` gives them; the first one is the key
    for the other operations. They are used only the first time
    */
    public static activateLevels(
        gl: WebGL2RenderingContext,
        levels: readonly RGBAImageCompressed[],
        unit: number,
    ): WebGLTexture | null {
        const img = levels[0];
        if (img === undefined) {
            return null;
        }

        const compiledImages = WebGLRGBAImageCompressedRenderer.getCompiledImages(gl);
        let texture = compiledImages.get(img);
        if (texture === undefined) {
            const uploaded = WebGLRGBAImageCompressedRenderer.upload(gl, levels);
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

    public static deactivate(gl: WebGL2RenderingContext, img: RGBAImageCompressed | null): void {
        if (img !== null && WebGLRGBAImageCompressedRenderer.getCompiledImages(gl).has(img)) {
            gl.bindTexture(gl.TEXTURE_2D, null);
        }
    }

    public static unload(gl: WebGL2RenderingContext, img: RGBAImageCompressed | null): void {
        if (img === null) {
            return;
        }
        const compiledImages = WebGLRGBAImageCompressedRenderer.getCompiledImages(gl);
        const texture = compiledImages.get(img);
        if (texture === undefined) {
            return;
        }
        compiledImages.delete(img);

        gl.deleteTexture(texture);
    }

    public static async draw(gl: WebGL2RenderingContext, img: RGBAImageCompressed): Promise<void> {
        const texture = WebGLRGBAImageCompressedRenderer.activate(gl, img);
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

    /// OWN (return): new object, or null if it can not be made; the caller disposes it.
    private static createDecompressed(
        gl: WebGL2RenderingContext,
        levels: readonly RGBAImageCompressed[],
    ): WebGLImageTexture | null {
        // S3TC not available (e.g. a context without the extension): decode in CPU
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "WebGLRGBAImageCompressedRenderer.upload",
            "S3TC extension not available; decoding compressed texture in CPU.",
        );
        /// OWN: returned to the caller.
        let texture: WebGLImageTexture | null = null;
        for (let i = 0; i < levels.length; i++) {
            const image = ImageOperations.decompress(levels[i]!);
            if (image.getXSize() < 1) {
                texture?.dispose(gl);
                return null;
            }
            if (levels.length === 1) {
                texture = WebGLImageUploader.createTexture(gl, image, Mipmaps.HARDWARE);
            } else {
                texture ??= new WebGLImageTexture(
                    gl,
                    gl.TEXTURE_2D,
                    gl.RGBA8,
                    image.getXSize(),
                    image.getYSize(),
                    1,
                    levels.length,
                );
                texture.write(gl, i, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(image.getRawImageDirectBuffer()));
            }
        }
        return texture;
    }

    private static upload(gl: WebGL2RenderingContext, levels: readonly RGBAImageCompressed[]): WebGLTexture | null {
        if (levels[0]!.getCompressedDataSize() <= 0) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "WebGLRGBAImageCompressedRenderer.upload",
                "Invalid compressed texture size.",
            );
            return null;
        }
        const texture =
            WebGLImageUploader.createTextureOfLevels(gl, levels) ??
            WebGLRGBAImageCompressedRenderer.createDecompressed(gl, levels);
        if (texture === null) {
            return null;
        }
        texture.setFilters(
            gl,
            texture.getLevelCount() > 1
                ? WebGLImageRenderer.minFilterParam(gl)
                : WebGLImageRenderer.minFilterParamWithoutMipmaps(gl),
            WebGLImageRenderer.magFilterParam(gl),
        );
        texture.deactivate(gl, 0);
        return texture.detach();
    }

    private static getCompiledImages(gl: WebGL2RenderingContext): WeakMap<RGBAImageCompressed, WebGLTexture> {
        let compiledImages = WebGLRGBAImageCompressedRenderer.compiledImages.get(gl);
        if (compiledImages === undefined) {
            compiledImages = new WeakMap<RGBAImageCompressed, WebGLTexture>();
            WebGLRGBAImageCompressedRenderer.compiledImages.set(gl, compiledImages);
        }
        return compiledImages;
    }
}
