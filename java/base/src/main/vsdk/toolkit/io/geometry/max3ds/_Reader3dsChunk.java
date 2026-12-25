//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

package vsdk.toolkit.io.geometry.max3ds;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;

/**
A chunk of a 3DS file ([VANV1997]): a 16-bit identifier, a 32-bit length
that counts the 6 bytes of the header too, and the content, which holds data,
sub-chunks or both. The content is read from the `PersistenceElement` as the
reader walks it; `end` keeps a chunk that is skipped or read in part from
moving the reading of the next one.

<p>The reader labels each chunk `chunk`, around its `header` and its
content, and the content of the chunks it interprets with its role
(`material`, `vertices`...), so that elements that report labels show the
tree of chunks of the file. Only the identifiers that Reader3ds interprets are
listed; [VANV1997] has the complete list.</p>
*/
final class _Reader3dsChunk
{
    /**
    The type of the labels of the chunks: the name the class had in the
    vsdk.toolkit.io.geometry package, the one that all the ports give
    */
    static final String TYPE = "vsdk.toolkit.io.geometry._Reader3dsChunk";

    static final int HEADER_SIZE = 6;

    static final int ID_MAIN = 0x4D4D;
    static final int ID_MESH = 0x3D3D;
    static final int ID_OBJECT_BLOCK = 0x4000;
    static final int ID_TRIANGLE_MESH = 0x4100;
    static final int ID_VERTEX_LIST = 0x4110;
    static final int ID_TRIANGLE_LIST = 0x4120;
    static final int ID_MATERIAL_MAPPING_TABLE = 0x4130;
    static final int ID_MAP_LIST = 0x4140;

    static final int ID_MATERIAL = 0xAFFF;
    static final int ID_MATERIAL_NAME = 0xA000;
    static final int ID_MATERIAL_AMBIENT = 0xA010;
    static final int ID_MATERIAL_DIFFUSE = 0xA020;
    static final int ID_MATERIAL_SPECULAR = 0xA030;
    static final int ID_MATERIAL_SHININESS = 0xA040;
    static final int ID_MATERIAL_TRANSPARENCY = 0xA050;
    static final int ID_MATERIAL_TWO_SIDED = 0xA081;
    static final int ID_MATERIAL_TEXTURE1 = 0xA200;
    static final int ID_MATERIAL_BUMP_MAP = 0xA230;
    static final int ID_MATERIAL_TEXTURE2 = 0xA33A;
    static final int ID_MATERIAL_MAP_FILENAME = 0xA300;

    static final int ID_COLOR_FLOAT = 0x0010;
    static final int ID_COLOR_BYTES = 0x0011;
    static final int ID_PERCENTAGE = 0x0030;

    /// BORROW: data of the caller being read; must outlive this chunk.
    private final PersistenceElement dataRef;
    private final int id;
    /** The position after the chunk, within the chunk that holds it. */
    private final long end;

    private _Reader3dsChunk(PersistenceElement data, int id, long end)
    {
        this.dataRef = data;
        this.id = id;
        this.end = end;
    }

    /**
    Reads the header of the chunk at the position of the data.
    @param limit the position where the chunk that holds it ends: a chunk
    longer than its holder ends with it
    */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the
    /// chunk.
    static _Reader3dsChunk read(PersistenceElement dataRef, long limit)
        throws IOException
    {
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(_Reader3dsChunk.TYPE,
            "header") ) {
            long start = dataRef.position();
            int id = dataRef.readUInt16LE();
            long length = dataRef.readUInt32LE();
            long end = Math.max(start + HEADER_SIZE,
                Math.min(start + length, limit));
            return new _Reader3dsChunk(dataRef, id, end);
        }
    }

    /** The chunk at the start of the data, which ends with them. */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the
    /// chunk.
    static _Reader3dsChunk readMain(PersistenceElement dataRef)
        throws IOException
    {
        long length = dataRef.length();
        if ( dataRef.position() != 0 ) {
            dataRef.seek(0);
        }
        return read(dataRef, length < 0 ? Long.MAX_VALUE : length);
    }

    /** True when the rest of the content holds the header of a sub-chunk. */
    boolean hasSubChunk() throws IOException
    {
        return dataRef.position() + HEADER_SIZE <= end;
    }

    /** Reads the header of the next sub-chunk. */
    _Reader3dsChunk nextSubChunk() throws IOException
    {
        return read(dataRef, end);
    }

    /** The number of bytes of the chunk that are still to be read. */
    long remaining() throws IOException
    {
        return end - dataRef.position();
    }

    /// BORROW (return): data being read, owned by the caller of the reader.
    public PersistenceElement getData()
    {
        return dataRef;
    }

    public int getId()
    {
        return id;
    }

    public long getEnd()
    {
        return end;
    }
}
