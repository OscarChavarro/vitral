//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsChunk`: a chunk of a 3DS file
([VANV1997]): a 16-bit identifier, a 32-bit length that counts the 6 bytes
of the header too, and the content, which holds data, sub-chunks or both.
The content is read whole when the chunk is read, so a chunk that is skipped
or read in part cannot move the reading of the next one.

Only the identifiers that Reader3ds interprets are listed; [VANV1997] has
the complete list.
*/
export class _Reader3dsChunk {
    public static readonly HEADER_SIZE = 6;

    public static readonly ID_MAIN = 0x4d4d;
    public static readonly ID_MESH = 0x3d3d;
    public static readonly ID_OBJECT_BLOCK = 0x4000;
    public static readonly ID_TRIANGLE_MESH = 0x4100;
    public static readonly ID_VERTEX_LIST = 0x4110;
    public static readonly ID_TRIANGLE_LIST = 0x4120;
    public static readonly ID_MATERIAL_MAPPING_TABLE = 0x4130;
    public static readonly ID_MAP_LIST = 0x4140;

    public static readonly ID_MATERIAL = 0xafff;
    public static readonly ID_MATERIAL_NAME = 0xa000;
    public static readonly ID_MATERIAL_AMBIENT = 0xa010;
    public static readonly ID_MATERIAL_DIFFUSE = 0xa020;
    public static readonly ID_MATERIAL_SPECULAR = 0xa030;
    public static readonly ID_MATERIAL_SHININESS = 0xa040;
    public static readonly ID_MATERIAL_TRANSPARENCY = 0xa050;
    public static readonly ID_MATERIAL_TWO_SIDED = 0xa081;
    public static readonly ID_MATERIAL_TEXTURE1 = 0xa200;
    public static readonly ID_MATERIAL_BUMP_MAP = 0xa230;
    public static readonly ID_MATERIAL_TEXTURE2 = 0xa33a;
    public static readonly ID_MATERIAL_MAP_FILENAME = 0xa300;

    public static readonly ID_COLOR_FLOAT = 0x0010;
    public static readonly ID_COLOR_BYTES = 0x0011;
    public static readonly ID_PERCENTAGE = 0x0030;

    public readonly id: number;
    private readonly content: ByteArrayInputStream;

    private constructor(id: number, content: Uint8Array) {
        this.id = id;
        this.content = new ByteArrayInputStream(content);
    }

    /**
    Reads the next chunk of the stream. When the stream ends before the
    length of the chunk, the content is what remains of the stream.
    */
    public static read(input: InputStream): _Reader3dsChunk {
        const id = _Reader3dsChunk.readWordOf(input);
        const length = FilePersistenceElement.readLongLE(input);
        const contentSize = Math.max(0, length - _Reader3dsChunk.HEADER_SIZE);

        return new _Reader3dsChunk(id, input.readNBytes(Math.min(contentSize, 0x7fffffff)));
    }

    /** Unsigned 16-bit little endian integer. */
    public static readWordOf(input: InputStream): number {
        return FilePersistenceElement.readSignedShortLE(input);
    }

    /** True when the content still holds the header of a sub-chunk. */
    public hasSubChunk(): boolean {
        return this.content.available() >= _Reader3dsChunk.HEADER_SIZE;
    }

    public nextSubChunk(): _Reader3dsChunk {
        return _Reader3dsChunk.read(this.content);
    }

    public readWord(): number {
        return _Reader3dsChunk.readWordOf(this.content);
    }

    public readFloat(): number {
        return FilePersistenceElement.readFloatLE(this.content);
    }

    public readByte(): number {
        return FilePersistenceElement.readByteUnsignedInt(this.content);
    }

    /** Zero terminated string. */
    public readString(): string {
        return FilePersistenceElement.readAsciiString(this.content);
    }
}
