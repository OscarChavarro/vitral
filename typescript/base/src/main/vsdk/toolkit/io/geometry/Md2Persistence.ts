import { IOException } from "../../../../java/io/IOException.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import type { Md2Mesh } from "../../environment/geometry/surface/Md2Mesh.js";
import type { Image } from "../../media/Image.js";
import { RGBImageUncompressed } from "../../media/RGBImageUncompressed.js";
import { ImageProcessing } from "../../processing/ImageProcessing.js";

/**
Port of `vsdk.toolkit.io.geometry.Md2Persistence`.

The Quake II MD2 reader: a header of sixteen little-endian 32-bit words, then
the skin names, the texture coordinates, the triangle list, one vertex block
per animation frame and finally the OpenGL command list, each at the byte
offset the header names.

Two boundaries, both of them the same one the `.obj` reader crosses. Java reads
the whole file into a little endian `ByteBuffer` and walks it with `position`
and `get`; a browser has no file system, and the resource it names is fetched
whole before anything is parsed, so what this class takes is the bytes rather
than a file name, and `_Md2ByteCursor` below plays the part of the
`ByteBuffer`. And
Java's `loadImagefile` reads the skin through `ImagePersistence.importRGB(File)`,
which is platform-bound in both editions: the caller decodes the skin and hands
it over, which is what `WebMd2Persistence` in `@vitral/webgl` and a Node caller
each do with their own importer. Both halves of Java's `loadImagefile` go with
it — the null answer for an unnamed skin and the 64x64 test pattern for one that
could not be read — since only the caller can tell those two apart.

One detail of the arithmetic is spelled out rather than inherited. Java
evaluates `coord * scale[k] + translate[k]` and `coord / skinWidth` in `float`,
rounding after every operation; TypeScript has only `number`, which is a
`double`, and a `Float32Array` store rounds once at the end. `Math.fround` puts
the intermediate rounding back, without which the frame vertices differ from
Java's in their last bits — which the reference-driver diff for this reader
measures.

Everything between those two boundaries — the header of 17 integers, the
signed texture coordinates, the unsigned triangle indices, the
`triangles[i * 2]` / `triangles[i * 2 + 1]` interleaving of vertex and texture
indices, the per-frame scale and translate, the sign of the OpenGL command
count telling a strip from a fan, the IOException of a file that ends before
its data, and the gamma correction of the second `read` overload — is the Java
one.
*/
export class Md2Persistence extends FilePersistenceElement {
    /** "IDP2" as a little endian integer. */
    private static readonly MD2_IDENT = 844121161;
    private static readonly MD2_VERSION = 8;
    private static readonly SKIN_NAME_SIZE = 64;
    private static readonly FRAME_NAME_SIZE = 16;

    /**
    Reads the model into the mesh, with the image as its only skin. Returns
    false when the bytes are not an MD2 file of version 8, and throws
    IOException when they end before their data.

    @param inFileContent the bytes of the MD2 resource, which Java reads
    from the file it names
    @param inTexture the already decoded skin, which Java reads itself through
    `ImagePersistence.importRGB`; null leaves the skin unset
    @param outMd2Mesh the mesh to fill
    */
    public read(inFileContent: Uint8Array, inTexture: Image | null, outMd2Mesh: Md2Mesh): boolean;
    public read(
        inFileContent: Uint8Array,
        inTexture: Image | null,
        outMd2Mesh: Md2Mesh,
        gammaCorrection: number,
    ): boolean;
    public read(
        inFileContent: Uint8Array,
        inTexture: Image | null,
        outMd2Mesh: Md2Mesh,
        gammaCorrection?: number,
    ): boolean {
        if (gammaCorrection !== undefined) {
            if (!this.read(inFileContent, inTexture, outMd2Mesh)) {
                return false;
            }
            if (outMd2Mesh.skins![0] instanceof RGBImageUncompressed) {
                ImageProcessing.gammaCorrection(outMd2Mesh.skins![0], gammaCorrection);
            }
            return true;
        }

        const data: _Md2ByteCursor = new _Md2ByteCursor(inFileContent);
        try {
            if (!Md2Persistence.readHeader(data, outMd2Mesh)) {
                return false;
            }
            Md2Persistence.readSkinNames(data, outMd2Mesh);
            Md2Persistence.readTexCoords(data, outMd2Mesh);
            Md2Persistence.readTriangles(data, outMd2Mesh);
            Md2Persistence.readFrames(data, outMd2Mesh);
            Md2Persistence.readGlCommands(data, outMd2Mesh);
        } catch (e) {
            if (e instanceof RangeError) {
                throw new IOException("MD2 file ends before its data");
            }
            throw e;
        }
        outMd2Mesh.skins = new Array<Image>(Math.max(outMd2Mesh.numSkins, 1));
        // Java's `loadImagefile` answers null for an unnamed skin, and the
        // array keeps that hole; here the slot is simply left unwritten, which
        // is the same hole in an `Image[]` that cannot hold null.
        if (inTexture !== null) {
            outMd2Mesh.skins[0] = inTexture;
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    private static readHeader(data: _Md2ByteCursor, mesh: Md2Mesh): boolean {
        mesh.ident = data.getInt();
        mesh.version = data.getInt();
        if (mesh.ident !== Md2Persistence.MD2_IDENT || mesh.version !== Md2Persistence.MD2_VERSION) {
            return false;
        }
        mesh.skinWidth = data.getInt();
        mesh.skinHeight = data.getInt();
        mesh.frameSize = data.getInt();
        mesh.numSkins = data.getInt();
        mesh.numVertices = data.getInt();
        mesh.numTexCoords = data.getInt();
        mesh.numTriangles = data.getInt();
        mesh.numGlCommands = data.getInt();
        mesh.numFrames = data.getInt();
        mesh.offsetSkins = data.getInt();
        mesh.offsetTexCoords = data.getInt();
        mesh.offsetTriangles = data.getInt();
        mesh.offsetFrames = data.getInt();
        mesh.offsetGlCommands = data.getInt();
        mesh.offsetEnd = data.getInt();
        return true;
    }

    /** A name padded with zeros, without the padding. */
    private static readName(data: _Md2ByteCursor, size: number): string {
        return Md2Persistence.trim(data.getAsciiString(size));
    }

    private static readSkinNames(data: _Md2ByteCursor, mesh: Md2Mesh): void {
        data.position(mesh.offsetSkins);
        for (let i = 0; i < mesh.numSkins; i++) {
            mesh.skinNames.push(Md2Persistence.readName(data, Md2Persistence.SKIN_NAME_SIZE));
        }
    }

    /** Pixel positions in the skin, as fractions of its size. */
    private static readTexCoords(data: _Md2ByteCursor, mesh: Md2Mesh): void {
        const texCoords = new Float32Array(2 * mesh.numTexCoords);

        mesh.texCoords = texCoords;
        data.position(mesh.offsetTexCoords);
        for (let i = 0; i < mesh.numTexCoords; i++) {
            texCoords[2 * i] = Math.fround(data.getShort() / mesh.skinWidth);
            texCoords[2 * i + 1] = Math.fround(data.getShort() / mesh.skinHeight);
        }
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    private static readTriangles(data: _Md2ByteCursor, mesh: Md2Mesh): void {
        const triangles: number[][] = [];

        mesh.triangles = triangles;
        data.position(mesh.offsetTriangles);
        for (let i = 0; i < 2 * mesh.numTriangles; i++) {
            const indices = [0, 0, 0];
            for (let j = 0; j < 3; j++) {
                indices[j] = data.getShort() & 0xffff;
            }
            triangles.push(indices);
        }
    }

    private static readFrames(data: _Md2ByteCursor, mesh: Md2Mesh): void {
        const scale: Float32Array = new Float32Array(3);
        const translate: Float32Array = new Float32Array(3);
        let k: number;

        data.position(mesh.offsetFrames);
        for (let i = 0; i < mesh.numFrames; i++) {
            const vertices = new Float32Array(3 * mesh.numVertices);
            const normalIndices = new Int16Array(mesh.numVertices);

            for (k = 0; k < 3; k++) {
                scale[k] = data.getFloat();
            }
            for (k = 0; k < 3; k++) {
                translate[k] = data.getFloat();
            }
            mesh.frameNames.push(Md2Persistence.readName(data, Md2Persistence.FRAME_NAME_SIZE));
            for (let j = 0; j < mesh.numVertices; j++) {
                for (k = 0; k < 3; k++) {
                    vertices[3 * j + k] = Math.fround(Math.fround((data.get() & 0xff) * scale[k]!) + translate[k]!);
                }
                normalIndices[j] = data.get() & 0xff;
            }
            mesh.frameVertices.push(vertices);
            mesh.frameNormalIndices.push(normalIndices);
        }
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    private static readGlCommands(data: _Md2ByteCursor, mesh: Md2Mesh): void {
        data.position(mesh.offsetGlCommands);
        for (let count = data.getInt(); count !== 0; count = data.getInt()) {
            const strip = count > 0;
            const numVertices = Math.abs(count);
            const texCoords = new Float32Array(2 * numVertices);
            const vertIndices = new Int32Array(numVertices);

            for (let i = 0; i < numVertices; i++) {
                texCoords[2 * i] = data.getFloat();
                texCoords[2 * i + 1] = data.getFloat();
                vertIndices[i] = data.getInt();
            }
            (strip ? mesh.glCmdTexCoordsStrip : mesh.glCmdTexCoordsFan).push(texCoords);
            (strip ? mesh.glCmdVertIndexStrip : mesh.glCmdVertIndexFan).push(vertIndices);
        }
    }

    /**
    Java's `String.trim()`, which strips every character at or below the space
    (U+0020) from both ends. The MD2 name fields are NUL padded, and that is
    the padding Java's `trim()` removes; JavaScript's own `trim` strips Unicode
    whitespace, which does not include NUL, so it is spelled out here rather
    than borrowed.
    */
    private static trim(value: string): string {
        let start = 0;
        let end: number = value.length;
        while (start < end && value.charCodeAt(start) <= 0x20) {
            start++;
        }
        while (end > start && value.charCodeAt(end - 1) <= 0x20) {
            end--;
        }
        return value.substring(start, end);
    }
}

/**
The little endian `java.nio.ByteBuffer` that Java's reader walks: the same
`position` and the same relative gets, over the bytes of the file. Reading
past the end throws a RangeError, where Java's buffer throws
`BufferUnderflowException`.
*/
export class _Md2ByteCursor {
    private offset = 0;
    private readonly view: DataView;

    public constructor(private readonly bytes: Uint8Array) {
        this.view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    }

    /** `position(int)`: Java's buffer refuses a position past its limit. */
    public position(position: number): void {
        if (position < 0 || position > this.bytes.length) {
            throw new RangeError("Position " + position + " out of " + this.bytes.length);
        }
        this.offset = position;
    }

    private advance(size: number): number {
        const at = this.offset;
        if (at + size > this.bytes.length) {
            throw new RangeError("Buffer underflow");
        }
        this.offset += size;
        return at;
    }

    /** `get()`: a signed byte. */
    public get(): number {
        return this.view.getInt8(this.advance(1));
    }

    /** `getShort()`: a signed 16-bit integer. */
    public getShort(): number {
        return this.view.getInt16(this.advance(2), true);
    }

    public getInt(): number {
        return this.view.getInt32(this.advance(4), true);
    }

    public getFloat(): number {
        return this.view.getFloat32(this.advance(4), true);
    }

    /**
    `get(byte[])` and `new String(bytes, US_ASCII)`, which keeps the NUL
    padding and turns the bytes that are not ASCII into U+FFFD.
    */
    public getAsciiString(length: number): string {
        const at = this.advance(length);
        let out = "";
        for (let i = 0; i < length; i++) {
            const b = this.bytes[at + i]!;
            out += b < 0x80 ? String.fromCharCode(b) : "\ufffd";
        }
        return out;
    }
}
