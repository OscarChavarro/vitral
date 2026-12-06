import { Logger, RGBAImageCompressed, VSDK } from "@vitral/base";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
The subset of `WEBGL_compressed_texture_s3tc` this renderer needs. The
extension object carries the same `GL_COMPRESSED_*_S3TC_DXT*_EXT` enum values
the Java port reads from `com.jogamp.opengl.GL`.
*/
interface S3tcExtension {
    readonly COMPRESSED_RGBA_S3TC_DXT1_EXT: number;
    readonly COMPRESSED_RGBA_S3TC_DXT3_EXT: number;
    readonly COMPRESSED_RGBA_S3TC_DXT5_EXT: number;
}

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
  - Java calls `glGenerateMipmap` on the compressed texture. WebGL forbids
    mipmap generation for compressed internal formats, and only the top level
    is present in the file, so the compressed path uploads level 0 and uses a
    non-mipmapped minification filter. The CPU-decoded fallback path is
    uncompressed and keeps Java's `glGenerateMipmap` plus its filter choice.
  - The decoded bytes (Java's `byte[]`, an `Int8Array`) are uploaded through
    an unsigned view of the same buffer.
*/
export class WebGLRGBAImageCompressedRenderer {
    private static readonly compiledImages = new _WebGLContextCache<WeakMap<RGBAImageCompressed, WebGLTexture>>();

    public static activate(gl: WebGL2RenderingContext, img: RGBAImageCompressed | null): WebGLTexture | null {
        if (img === null) {
            return null;
        }

        const compiledImages = WebGLRGBAImageCompressedRenderer.getCompiledImages(gl);
        let texture = compiledImages.get(img);
        if (texture === undefined) {
            const uploaded = WebGLRGBAImageCompressedRenderer.upload(gl, img);
            if (uploaded === null) {
                return null;
            }
            texture = uploaded;
            compiledImages.set(img, texture);
        }

        gl.activeTexture(gl.TEXTURE0);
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

    private static upload(gl: WebGL2RenderingContext, img: RGBAImageCompressed): WebGLTexture | null {
        const imageSize = img.getCompressedDataSize();
        if (imageSize <= 0) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "WebGLRGBAImageCompressedRenderer.upload",
                "Invalid compressed texture size.",
            );
            return null;
        }

        const s3tc = gl.getExtension("WEBGL_compressed_texture_s3tc") as S3tcExtension | null;
        const s3tcAvailable = s3tc !== null;

        const internalFormat = WebGLRGBAImageCompressedRenderer.toOpenGlInternalFormat(
            s3tc,
            img.getCompressionFormat(),
        );

        const texture = gl.createTexture();
        if (texture === null) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "WebGLRGBAImageCompressedRenderer.upload",
                "Could not create texture object.",
            );
            return null;
        }

        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, texture);
        gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);

        if (s3tcAvailable && internalFormat !== 0) {
            const compressedData = img.getRawImageDirectBuffer();
            if (compressedData === null) {
                gl.deleteTexture(texture);
                gl.bindTexture(gl.TEXTURE_2D, null);
                return null;
            }
            gl.compressedTexImage2D(
                gl.TEXTURE_2D,
                0,
                internalFormat,
                img.getXSize(),
                img.getYSize(),
                0,
                compressedData.subarray(0, imageSize),
            );
            // Mipmap generation is unavailable for compressed formats in
            // WebGL, so only the file's top level exists.
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, WebGLImageRenderer.magFilterParam(gl));
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, WebGLImageRenderer.minFilterParamWithoutMipmaps(gl));
        } else {
            // S3TC not available (e.g. a context without the extension) —
            // decode in CPU
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "WebGLRGBAImageCompressedRenderer.upload",
                "S3TC extension not available; decoding compressed texture in CPU.",
            );
            const decoded: Int8Array | null = img.decompressToRgba();
            if (decoded === null) {
                gl.deleteTexture(texture);
                gl.bindTexture(gl.TEXTURE_2D, null);
                return null;
            }
            gl.texImage2D(
                gl.TEXTURE_2D,
                0,
                gl.RGBA8,
                img.getXSize(),
                img.getYSize(),
                0,
                gl.RGBA,
                gl.UNSIGNED_BYTE,
                new Uint8Array(decoded.buffer, decoded.byteOffset, decoded.length),
            );
            gl.generateMipmap(gl.TEXTURE_2D);

            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, WebGLImageRenderer.magFilterParam(gl));
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, WebGLImageRenderer.minFilterParam(gl));
        }

        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.REPEAT);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.REPEAT);

        gl.bindTexture(gl.TEXTURE_2D, null);

        return texture;
    }

    private static toOpenGlInternalFormat(s3tc: S3tcExtension | null, compressionFormat: number): number {
        if (s3tc === null) {
            return 0;
        }
        if (compressionFormat === RGBAImageCompressed.COMPRESSION_DXT1) {
            return s3tc.COMPRESSED_RGBA_S3TC_DXT1_EXT;
        }
        if (compressionFormat === RGBAImageCompressed.COMPRESSION_DXT3) {
            return s3tc.COMPRESSED_RGBA_S3TC_DXT3_EXT;
        }
        if (compressionFormat === RGBAImageCompressed.COMPRESSION_DXT5) {
            return s3tc.COMPRESSED_RGBA_S3TC_DXT5_EXT;
        }
        return 0;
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
