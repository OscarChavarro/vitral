//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

package vsdk.toolkit.io.geometry;

import java.io.ByteArrayInputStream;
import java.io.InputStream;

import vsdk.toolkit.io.FilePersistenceElement;

/**
A chunk of a 3DS file ([VANV1997]): a 16-bit identifier, a 32-bit length
that counts the 6 bytes of the header too, and the content, which holds data,
sub-chunks or both. The content is read whole when the chunk is read, so a
chunk that is skipped or read in part cannot move the reading of the next one.

<p>Only the identifiers that Reader3ds interprets are listed; [VANV1997] has
the complete list.</p>
*/
final class _Reader3dsChunk
{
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

    final int id;
    private final ByteArrayInputStream content;

    private _Reader3dsChunk(int id, byte[] content)
    {
        this.id = id;
        this.content = new ByteArrayInputStream(content);
    }

    /**
    Reads the next chunk of the stream. When the stream ends before the
    length of the chunk, the content is what remains of the stream.
    */
    static _Reader3dsChunk read(InputStream in) throws Exception
    {
        int id = readWord(in);
        long length = FilePersistenceElement.readLongLE(in);
        long contentSize = Math.max(0, length - HEADER_SIZE);

        return new _Reader3dsChunk(id,
            in.readNBytes((int)Math.min(contentSize, Integer.MAX_VALUE)));
    }

    /** Unsigned 16-bit little endian integer. */
    static int readWord(InputStream in) throws Exception
    {
        return FilePersistenceElement.readSignedShortLE(in);
    }

    /** True when the content still holds the header of a sub-chunk. */
    boolean hasSubChunk()
    {
        return content.available() >= HEADER_SIZE;
    }

    _Reader3dsChunk nextSubChunk() throws Exception
    {
        return read(content);
    }

    int readWord() throws Exception
    {
        return readWord(content);
    }

    float readFloat() throws Exception
    {
        return FilePersistenceElement.readFloatLE(content);
    }

    int readByte() throws Exception
    {
        return FilePersistenceElement.readByteUnsignedInt(content);
    }

    /** Zero terminated string. */
    String readString() throws Exception
    {
        return FilePersistenceElement.readAsciiString(content);
    }
}
