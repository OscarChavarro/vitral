import { MipmapSizes } from "@vitral/base";

const COMPRESSED_RGB_S3TC_DXT1_EXT = 0x83f0;
const COMPRESSED_RGBA_S3TC_DXT5_EXT = 0x83f3;
const COMPRESSED_SRGB_S3TC_DXT1_EXT = 0x8c4c;
const COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT = 0x8c4f;
const COMPRESSED_RED_RGTC1_EXT = 0x8dbb;
const COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT = 0x8dbe;

/**
Port of `vsdk.toolkit.render.jogl.Jogl4Texture` (`OpenGL4Texture` in the C++
port, whose name is `WebGLTexture` here, the one of a type of the browser).

Any texture of the graphics card: of two or three dimensions, a cube or an
array, with the levels of its mipmap. The way it is seen (filters and borders)
is part of it. It must be disposed while its context is current.

All its methods but the ones that only give numbers leave it in a unit:
`activate` those of a drawing just before it. `WebGLImageUploader` makes the
textures of the images in memory.

Runtime boundaries:

  - The memory of the levels comes from `texStorage2D` and `texStorage3D`:
    OpenGL ES only accepts the kinds of data that go with each format in
    `texImage2D`, and these calls do not need one.
  - WebGL has no `GL_TEXTURE_SWIZZLE_RGBA`, so there is no `setSwizzle`:
    `WebGLImageUploader` writes the gray images as red, green, blue and alpha.
*/
export class WebGLImageTexture {
    public static readonly CUBE_SIDE_COUNT = 6;

    private readonly target: number;
    private readonly format: number;
    private readonly width: number;
    private readonly height: number;
    private readonly depth: number;
    private readonly levelCount: number;
    private identifier: WebGLTexture | null;

    /**
    The memory for all its pixels, which have no value yet. It repeats at its
    borders, and filters between its pixels and its levels, but the ones of
    integers.
    @param target `TEXTURE_2D`, `TEXTURE_3D`, `TEXTURE_2D_ARRAY` or
    `TEXTURE_CUBE_MAP`
    @param format with its size: `RGBA8`, `RGBA16F`, `DEPTH_COMPONENT32F`,
    `COMPRESSED_RGBA_S3TC_DXT5_EXT`...
    @param depth slices of three dimensions or pictures of the array; 1 for the
    others
    */
    public constructor(
        gl: WebGL2RenderingContext,
        target: number,
        format: number,
        width: number,
        height: number,
        depth = 1,
        levelCount = 1,
    ) {
        this.target = target;
        this.format = format;
        this.width = width;
        this.height = height;
        this.depth = depth;
        this.levelCount = levelCount;
        this.identifier = gl.createTexture();
        this.activate(gl, 0);
        // Compressed pictures get their memory with their data, but the ones of an
        // array
        if (this.hasLayers(gl)) {
            gl.texStorage3D(target, levelCount, format, width, height, depth);
        } else if (!WebGLImageTexture.isCompressed(format)) {
            gl.texStorage2D(target, levelCount, format, width, height);
        }
        gl.texParameteri(target, gl.TEXTURE_MAX_LEVEL, levelCount - 1);
        if (WebGLImageTexture.isInteger(gl, format)) {
            this.setFilters(gl, gl.NEAREST, gl.NEAREST);
        } else {
            this.setFilters(gl, levelCount > 1 ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR, gl.LINEAR);
        }
    }

    /**
    Deletes the texture (the destructor of the C++ port).
    PRE: its context is current.
    */
    public dispose(gl: WebGL2RenderingContext): void {
        if (this.identifier !== null) {
            gl.deleteTexture(this.identifier);
            this.identifier = null;
        }
    }

    private static isInteger(gl: WebGL2RenderingContext, format: number): boolean {
        // The two groups of numbers of these names: from three to four parts, and
        // of one and two
        return (format >= gl.RGBA32UI && format <= gl.RGB8I) || (format >= gl.R8I && format <= gl.RG32UI);
    }

    private static isCompressed(format: number): boolean {
        // Three groups of names: of plain colors, of the ones of a screen, and of one or two numbers
        return (
            (format >= COMPRESSED_RGB_S3TC_DXT1_EXT && format <= COMPRESSED_RGBA_S3TC_DXT5_EXT) ||
            (format >= COMPRESSED_SRGB_S3TC_DXT1_EXT && format <= COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT) ||
            (format >= COMPRESSED_RED_RGTC1_EXT && format <= COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT)
        );
    }

    /** Its pixels have a depth and the whole number that marks them (`DEPTH32F_STENCIL8`). */
    public hasStencil(gl: WebGL2RenderingContext): boolean {
        return this.format === gl.DEPTH32F_STENCIL8;
    }

    private hasLayers(gl: WebGL2RenderingContext): boolean {
        return this.target === gl.TEXTURE_3D || this.target === gl.TEXTURE_2D_ARRAY;
    }

    private getLevelDepth(gl: WebGL2RenderingContext, level: number): number {
        return this.target === gl.TEXTURE_3D ? MipmapSizes.computeSide(this.depth, level) : this.depth;
    }

    private getPictureTarget(gl: WebGL2RenderingContext, layer: number): number {
        return this.target === gl.TEXTURE_CUBE_MAP ? gl.TEXTURE_CUBE_MAP_POSITIVE_X + layer : this.target;
    }

    public getTarget(): number {
        return this.target;
    }

    public getIdentifier(): WebGLTexture | null {
        return this.identifier;
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getDepth(): number {
        return this.depth;
    }

    public getLevelCount(): number {
        return this.levelCount;
    }

    /** The texture is the one that the programs read from that unit, which is left as the active one. */
    public activate(gl: WebGL2RenderingContext, unit: number): void {
        gl.activeTexture(gl.TEXTURE0 + unit);
        gl.bindTexture(this.target, this.identifier);
    }

    /** Nothing is read from that unit, which is left as the active one. */
    public deactivate(gl: WebGL2RenderingContext, unit: number): void {
        gl.activeTexture(gl.TEXTURE0 + unit);
        gl.bindTexture(this.target, null);
    }

    /**
    Leaves the texture without an owner.
    @return its identifier, to be deleted with `deleteTexture`
    */
    public detach(): WebGLTexture | null {
        const detached = this.identifier;
        this.identifier = null;
        return detached;
    }

    /**
    One level of one picture.
    @param layer slice, picture of the array or side of the cube; 0 for two
    dimensions
    @param dataFormat `RGBA`, `RGB`, `RED`...
    @param dataType `UNSIGNED_BYTE`, `FLOAT`...
    @param dataRef rows without padding
    */
    /// BORROW: `dataRef`: valid during the call.
    public write(
        gl: WebGL2RenderingContext,
        level: number,
        layer: number,
        dataFormat: number,
        dataType: number,
        dataRef: ArrayBufferView<ArrayBuffer>,
    ): void {
        const levelWidth = MipmapSizes.computeSide(this.width, level);
        const levelHeight = MipmapSizes.computeSide(this.height, level);
        this.activate(gl, 0);
        gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
        if (this.hasLayers(gl)) {
            gl.texSubImage3D(
                this.target,
                level,
                0,
                0,
                layer,
                levelWidth,
                levelHeight,
                1,
                dataFormat,
                dataType,
                dataRef,
            );
        } else {
            gl.texSubImage2D(
                this.getPictureTarget(gl, layer),
                level,
                0,
                0,
                levelWidth,
                levelHeight,
                dataFormat,
                dataType,
                dataRef,
            );
        }
    }

    /**
    All the slices of a level of three dimensions, or all the pictures of the
    array.
    */
    /// BORROW: `dataRef`: rows without padding, valid during the call.
    public writeVolume(
        gl: WebGL2RenderingContext,
        level: number,
        dataFormat: number,
        dataType: number,
        dataRef: ArrayBufferView<ArrayBuffer>,
    ): void {
        this.activate(gl, 0);
        gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
        gl.texSubImage3D(
            this.target,
            level,
            0,
            0,
            0,
            MipmapSizes.computeSide(this.width, level),
            MipmapSizes.computeSide(this.height, level),
            this.getLevelDepth(gl, level),
            dataFormat,
            dataType,
            dataRef,
        );
    }

    /// BORROW: `dataRef`: `size` bytes in the format of the texture, valid
    /// during the call.
    public writeCompressed(
        gl: WebGL2RenderingContext,
        level: number,
        layer: number,
        size: number,
        dataRef: Uint8Array<ArrayBuffer>,
    ): void {
        const levelWidth = MipmapSizes.computeSide(this.width, level);
        const levelHeight = MipmapSizes.computeSide(this.height, level);
        const data = dataRef.subarray(0, size);
        this.activate(gl, 0);
        if (this.hasLayers(gl)) {
            gl.compressedTexSubImage3D(this.target, level, 0, 0, layer, levelWidth, levelHeight, 1, this.format, data);
        } else {
            gl.compressedTexImage2D(
                this.getPictureTarget(gl, layer),
                level,
                this.format,
                levelWidth,
                levelHeight,
                0,
                data,
            );
        }
    }

    /**
    @param smaller `NEAREST`, `LINEAR`, `LINEAR_MIPMAP_LINEAR`...
    @param larger `NEAREST` or `LINEAR`
    */
    public setFilters(gl: WebGL2RenderingContext, smaller: number, larger: number): void {
        this.activate(gl, 0);
        gl.texParameteri(this.target, gl.TEXTURE_MIN_FILTER, smaller);
        gl.texParameteri(this.target, gl.TEXTURE_MAG_FILTER, larger);
    }

    /** @param borderS `REPEAT`, `CLAMP_TO_EDGE`... in all the directions, unless the others are given */
    public setBorder(gl: WebGL2RenderingContext, borderS: number, borderT = borderS, borderR = borderS): void {
        this.activate(gl, 0);
        gl.texParameteri(this.target, gl.TEXTURE_WRAP_S, borderS);
        gl.texParameteri(this.target, gl.TEXTURE_WRAP_T, borderT);
        gl.texParameteri(this.target, gl.TEXTURE_WRAP_R, borderR);
    }

    /** Nothing if the card does not have it. */
    public setAnisotropy(gl: WebGL2RenderingContext, largest: number): void {
        const extension = gl.getExtension("EXT_texture_filter_anisotropic");
        if (extension === null) {
            return;
        }
        const offered = gl.getParameter(extension.MAX_TEXTURE_MAX_ANISOTROPY_EXT) as number;
        this.activate(gl, 0);
        gl.texParameterf(this.target, extension.TEXTURE_MAX_ANISOTROPY_EXT, largest < offered ? largest : offered);
    }

    /** The graphics card makes the smaller levels from the first one. */
    public makeLevels(gl: WebGL2RenderingContext): void {
        this.activate(gl, 0);
        gl.generateMipmap(this.target);
    }
}
