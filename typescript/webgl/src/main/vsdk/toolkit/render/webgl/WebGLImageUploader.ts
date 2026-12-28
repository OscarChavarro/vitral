import {
    CubeMapBackground,
    ImageOperations,
    MipmapSizes,
    RGBAImageCompressed,
    Rounding,
    type Image,
} from "@vitral/base";
import { WebGLImageTexture } from "./WebGLImageTexture.js";

/** Where the smaller levels of a texture come from. */
export enum Mipmaps {
    /** There is only the image itself. */
    NONE,
    /** The graphics card makes them. */
    HARDWARE,
    /** Means of four pixels, rounded down (`ImageOperations.halve`). */
    ROUNDED_DOWN,
    /** Means of four pixels, rounded to the nearest. */
    ROUNDED_NEAREST,
}

/**
Port of `vsdk.toolkit.render.jogl.Jogl4ImageUploader`.

Makes the textures of the images in memory, with the levels of their mipmaps:
the ones that their file has (`ImagePersistenceDds.importLevels`), the ones
that the graphics card makes, or the ones made here, which are the same with
every driver. The image is not needed once it is in a texture.

By default, the bottom row of an image is the one of the coordinate 0, as in
OpenGL.

Runtime boundaries:

  - A gray image has a texture of one channel in Java, and one of gray and
    alpha has two, which the programs read as red, green and blue with
    `GL_TEXTURE_SWIZZLE_RGBA`. WebGL does not have it: they are written as
    `RGBA8`, so that the programs read the same.
  - Cube maps always filter through the edges between their sides in WebGL 2,
    with nothing to turn on.
*/
export class WebGLImageUploader {
    public static readonly Mipmaps = Mipmaps;

    private static findDataFormat(gl: WebGL2RenderingContext, bytesPerPixel: number): number {
        return bytesPerPixel === 3 ? gl.RGB : gl.RGBA;
    }

    /** @return `RGB8` for 3 bytes, or `RGBA8` */
    public static findFormat(gl: WebGL2RenderingContext, bytesPerPixel: number): number {
        return bytesPerPixel === 3 ? gl.RGB8 : gl.RGBA8;
    }

    /**
    @param compressionFormat `RGBAImageCompressed.COMPRESSION_DXT1`...
    @return `COMPRESSED_RGBA_S3TC_DXT1_EXT`..., or 0 for an unknown one, or
    without the extension that has them
    */
    public static findCompressedFormat(gl: WebGL2RenderingContext, compressionFormat: number): number {
        const extension = gl.getExtension("WEBGL_compressed_texture_s3tc");
        if (extension === null) {
            return 0;
        }
        switch (compressionFormat) {
            case RGBAImageCompressed.COMPRESSION_DXT1:
                return extension.COMPRESSED_RGBA_S3TC_DXT1_EXT;
            case RGBAImageCompressed.COMPRESSION_DXT3:
                return extension.COMPRESSED_RGBA_S3TC_DXT3_EXT;
            case RGBAImageCompressed.COMPRESSION_DXT5:
                return extension.COMPRESSED_RGBA_S3TC_DXT5_EXT;
            default:
                return 0;
        }
    }

    /** @return true if the context has textures compressed with DXT1, DXT3 and DXT5 */
    public static isCompressionSupported(gl: WebGL2RenderingContext): boolean {
        return gl.getExtension("WEBGL_compressed_texture_s3tc") !== null;
    }

    /**
    The memory for images of that size and that kind of pixels and, unless
    there are no mipmaps, for all their smaller levels.
    @param target `TEXTURE_2D` or `TEXTURE_CUBE_MAP`
    @param bytesPerPixel of `Image.getBytesPerPixel`
    */
    /// OWN (return): new object; the caller disposes it while its context is current.
    public static createEmptyTexture(
        gl: WebGL2RenderingContext,
        target: number,
        width: number,
        height: number,
        bytesPerPixel: number,
        mipmaps: Mipmaps,
    ): WebGLImageTexture {
        const levelCount = mipmaps === Mipmaps.NONE ? 1 : MipmapSizes.computeLevelCount(width, height);
        return new WebGLImageTexture(
            gl,
            target,
            WebGLImageUploader.findFormat(gl, bytesPerPixel),
            width,
            height,
            1,
            levelCount,
        );
    }

    /** The pixels as the texture has them: what the swizzle of the other ports does, for the gray images. */
    /// OWN (return): new array.
    private static pixelsOf(image: Image): Uint8Array<ArrayBuffer> {
        const bytesPerPixel = image.getBytesPerPixel();
        const raw = image.getRawImageDirectBuffer()!;
        if (bytesPerPixel >= 3) {
            return new Uint8Array(raw);
        }
        const pixels = new Uint8Array(image.getXSize() * image.getYSize() * 4);
        for (let i = 0; i < pixels.length / 4; i++) {
            pixels.fill(raw[i * bytesPerPixel]!, 4 * i, 4 * i + 3);
            pixels[4 * i + 3] = bytesPerPixel === 2 ? raw[i * bytesPerPixel + 1]! : 255;
        }
        return pixels;
    }

    /**
    An image and as many smaller levels as the texture has. With
    `Mipmaps.HARDWARE`, the levels of all the layers are made each time.
    @param imageRef with an array of bytes, of the size of the texture
    @param layer slice, picture of the array or side of the cube; 0 for two dimensions
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    /// BORROW: `imageRef`, `textureRef`: valid during the call.
    public static write(
        gl: WebGL2RenderingContext,
        imageRef: Image,
        layer: number,
        mipmaps: Mipmaps,
        textureRef: WebGLImageTexture,
        fromTop = false,
    ): void {
        const dataFormat = WebGLImageUploader.findDataFormat(gl, imageRef.getBytesPerPixel());
        let source: Image =
            imageRef.isRawImageFromTop() === fromTop ? imageRef : ImageOperations.createReversed(imageRef)!;
        const here = mipmaps === Mipmaps.ROUNDED_DOWN || mipmaps === Mipmaps.ROUNDED_NEAREST;
        const levelCount = here ? textureRef.getLevelCount() : 1;
        for (let level = 0; level < levelCount; level++) {
            textureRef.write(gl, level, layer, dataFormat, gl.UNSIGNED_BYTE, WebGLImageUploader.pixelsOf(source));
            if (level + 1 < levelCount) {
                source = ImageOperations.halve(
                    source,
                    mipmaps === Mipmaps.ROUNDED_DOWN ? Rounding.DOWN : Rounding.NEAREST,
                )!;
            }
        }
        if (mipmaps === Mipmaps.HARDWARE) {
            textureRef.makeLevels(gl);
        }
    }

    /**
    The levels of a compressed image in one layer of a texture of its format.
    Those that the texture does not have are not used.
    */
    /// BORROW: `levelsRef`, `textureRef`: valid during the call.
    public static writeLevels(
        gl: WebGL2RenderingContext,
        levelsRef: readonly RGBAImageCompressed[],
        layer: number,
        textureRef: WebGLImageTexture,
    ): void {
        for (let i = 0; i < levelsRef.length && i < textureRef.getLevelCount(); i++) {
            const level = levelsRef[i]!;
            textureRef.writeCompressed(
                gl,
                i,
                layer,
                level.getCompressedDataSize(),
                new Uint8Array(level.getRawImageDirectBuffer()!),
            );
        }
    }

    /**
    A texture of two dimensions, which repeats at its borders and filters
    between its pixels and its levels.
    @param imageRef with an array of bytes
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object, or null if the image is empty or has no array of bytes; the caller
    /// disposes it while its context is current.
    public static createTexture(
        gl: WebGL2RenderingContext,
        imageRef: Image,
        mipmaps: Mipmaps,
        fromTop = false,
    ): WebGLImageTexture | null {
        if (
            imageRef.getRawImageDirectBuffer() === null ||
            imageRef.getBytesPerPixel() < 1 ||
            imageRef.getXSize() < 1 ||
            imageRef.getYSize() < 1
        ) {
            return null;
        }
        /// OWN: returned to the caller.
        const texture = WebGLImageUploader.createEmptyTexture(
            gl,
            gl.TEXTURE_2D,
            imageRef.getXSize(),
            imageRef.getYSize(),
            imageRef.getBytesPerPixel(),
            mipmaps,
        );
        WebGLImageUploader.write(gl, imageRef, 0, mipmaps, texture, fromTop);
        return texture;
    }

    /**
    A texture of two dimensions which stays compressed. The first row of its
    data is the one of the coordinate 0.
    @param levelsRef from the largest one to the smallest one; only the first one for a texture without
    mipmaps
    */
    /// BORROW: `levelsRef`: valid during the call.
    /// OWN (return): new object, or null if there are no levels, or the graphics card does not have
    /// their format; the caller disposes it while its context is current.
    public static createTextureOfLevels(
        gl: WebGL2RenderingContext,
        levelsRef: readonly RGBAImageCompressed[],
    ): WebGLImageTexture | null {
        const first = levelsRef[0];
        if (first === undefined || !WebGLImageUploader.isCompressionSupported(gl)) {
            return null;
        }
        const format = WebGLImageUploader.findCompressedFormat(gl, first.getCompressionFormat());
        if (format === 0) {
            return null;
        }
        /// OWN: returned to the caller.
        const texture = new WebGLImageTexture(
            gl,
            gl.TEXTURE_2D,
            format,
            first.getXSize(),
            first.getYSize(),
            1,
            levelsRef.length,
        );
        WebGLImageUploader.writeLevels(gl, levelsRef, 0, texture);
        return texture;
    }

    /**
    A cube map which filters through the edges between its sides.
    @param sidesRef six square images of the same size and kind: +X, -X, +Y, -Y, +Z, -Z
    */
    /// BORROW: `sidesRef`: six images; valid during the call.
    /// OWN (return): new object, or null if they are not such images; the caller disposes it while
    /// its context is current.
    public static createCubeMap(
        gl: WebGL2RenderingContext,
        sidesRef: readonly Image[],
        mipmaps: Mipmaps,
    ): WebGLImageTexture | null {
        const size = sidesRef[0]!.getXSize();
        const bytesPerPixel = sidesRef[0]!.getBytesPerPixel();
        for (let i = 0; i < WebGLImageTexture.CUBE_SIDE_COUNT; i++) {
            const side = sidesRef[i]!;
            if (
                side.getXSize() !== size ||
                side.getYSize() !== size ||
                side.getBytesPerPixel() !== bytesPerPixel ||
                bytesPerPixel < 1 ||
                size < 1 ||
                side.getRawImageDirectBuffer() === null
            ) {
                return null;
            }
        }
        /// OWN: returned to the caller.
        const texture = WebGLImageUploader.createEmptyTexture(
            gl,
            gl.TEXTURE_CUBE_MAP,
            size,
            size,
            bytesPerPixel,
            mipmaps,
        );
        for (let i = 0; i < WebGLImageTexture.CUBE_SIDE_COUNT; i++) {
            // The graphics card makes the levels when all the sides are there
            WebGLImageUploader.write(
                gl,
                sidesRef[i]!,
                i,
                mipmaps === Mipmaps.HARDWARE ? Mipmaps.NONE : mipmaps,
                texture,
            );
        }
        if (mipmaps === Mipmaps.HARDWARE) {
            texture.makeLevels(gl);
        }
        texture.setBorder(gl, gl.CLAMP_TO_EDGE);
        return texture;
    }

    /**
    The cube map of a background, in the axes of OpenGL, with y up: a program
    reads what is in the direction (x, y, z) of the background at (x, z, -y)
    (`CubeMapBackground.createCubeMapFace`).
    */
    /// BORROW: `backgroundRef`: valid during the call.
    /// OWN (return): new object, or null if its images are not six square ones of the same size;
    /// the caller disposes it while its context is current.
    public static createCubeMapOfBackground(
        gl: WebGL2RenderingContext,
        backgroundRef: CubeMapBackground,
        mipmaps: Mipmaps,
    ): WebGLImageTexture | null {
        const places = [
            CubeMapBackground.RIGHT,
            CubeMapBackground.LEFT,
            CubeMapBackground.UP,
            CubeMapBackground.DOWN,
            CubeMapBackground.BACK,
            CubeMapBackground.FRONT,
        ];
        const faces: Image[] = [];
        for (const place of places) {
            const face = backgroundRef.createCubeMapFace(place);
            if (face === null) {
                return null;
            }
            faces.push(face);
        }
        return WebGLImageUploader.createCubeMap(gl, faces, mipmaps);
    }
}
