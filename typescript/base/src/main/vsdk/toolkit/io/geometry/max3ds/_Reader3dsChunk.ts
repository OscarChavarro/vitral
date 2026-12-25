//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

import type { PersistenceElement, PersistenceLabelType } from "../../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsChunk`: a chunk of a 3DS file
([VANV1997]): a 16-bit identifier, a 32-bit length that counts the 6 bytes
of the header too, and the content, which holds data, sub-chunks or both.
The content is read from the `PersistenceElement` as the reader walks it;
`end` keeps a chunk that is skipped or read in part from moving the reading
of the next one.

The reader labels each chunk `chunk`, around its `header` and its content,
and the content of the chunks it interprets with its role (`material`,
`vertices`...), as the Java reader does. Only the identifiers that Reader3ds
interprets are listed; [VANV1997] has the complete list.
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

    /** The label type of the chunks: Java's qualified class name. */
    public static readonly TYPE = "vsdk.toolkit.io.geometry._Reader3dsChunk";

    /// BORROW: `dataRef`: data of the caller being read; must outlive this chunk
    private constructor(
        private readonly dataRef: PersistenceElement,
        private readonly id: number,
        /** The position after the chunk, within the chunk that holds it. */
        private readonly end: number,
    ) {}

    /**
    Reads the header of the chunk at the position of the data.
    @param limit the position where the chunk that holds it ends: a chunk
    longer than its holder ends with it
    */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the chunk
    public static read(dataRef: PersistenceElement, limit: number): _Reader3dsChunk {
        return _Reader3dsChunk.labeled(dataRef, _Reader3dsChunk.TYPE, "header", () => {
            const start = dataRef.position();
            const id = dataRef.readUInt16LE();
            const length = dataRef.readUInt32LE();
            const end = Math.max(start + _Reader3dsChunk.HEADER_SIZE, Math.min(start + length, limit));
            return new _Reader3dsChunk(dataRef, id, end);
        });
    }

    /** The chunk at the start of the data, which ends with them. */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the chunk
    public static readMain(dataRef: PersistenceElement): _Reader3dsChunk {
        const length = dataRef.length();
        if (dataRef.position() !== 0) {
            dataRef.seek(0);
        }
        return _Reader3dsChunk.read(dataRef, length < 0 ? Number.MAX_SAFE_INTEGER : length);
    }

    /** True when the rest of the content holds the header of a sub-chunk. */
    public hasSubChunk(): boolean {
        return this.dataRef.position() + _Reader3dsChunk.HEADER_SIZE <= this.end;
    }

    /** Reads the header of the next sub-chunk. */
    public nextSubChunk(): _Reader3dsChunk {
        return _Reader3dsChunk.read(this.dataRef, this.end);
    }

    /** The number of bytes of the chunk that are still to be read. */
    public remaining(): number {
        return this.end - this.dataRef.position();
    }

    /**
    Walks the sub-chunks of the chunk, each inside a `chunk` label: reads its
    header, gives it to the body, and skips what the body did not read of it.
    */
    public readSubChunks(body: (chunk: _Reader3dsChunk) => void): void {
        while (this.hasSubChunk()) {
            _Reader3dsChunk.labeled(this.dataRef, _Reader3dsChunk.TYPE, "chunk", () => {
                const chunk = this.nextSubChunk();
                body(chunk);
                chunk.skipRest();
            });
        }
    }

    /** Skips what was not read of the chunk. */
    public skipRest(): void {
        const rest = this.remaining();
        if (rest > 0) {
            this.dataRef.skip(rest);
        }
    }

    /** Runs the body inside a label, as Java's try-with-resources over `startLabel`. */
    public static labeled<T>(data: PersistenceElement, type: PersistenceLabelType, name: string, body: () => T): T {
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = data.startLabel(type, name);
        try {
            return body();
        } finally {
            data.endLabel(labelRef);
        }
    }

    /// BORROW (return): data being read, owned by the caller of the reader
    public getData(): PersistenceElement {
        return this.dataRef;
    }

    public getId(): number {
        return this.id;
    }

    public getEnd(): number {
        return this.end;
    }
}
