package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;

/**
The bytes of a lump of the Doom engine, read at once, with the little
endian numbers of its records. A read past the end throws
IOException, with the name of the reader.
*/
public class DoomLumpBytes
{
    private final String reader;
    private final ArrayList<Integer> bytes;

    /**
    Reads length bytes of the element, inside a label of the type
    */
    public DoomLumpBytes(PersistenceElement in, int length, String inReader, String type, String name)
        throws IOException
    {
        reader = inReader;
        bytes = new ArrayList<Integer>();
        if ( length < 0 ) {
            fail("negative length");
        }
        byte[] data = new byte[length];
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(type, name);
        boolean read = true;
        if ( length != 0 ) {
            try {
                in.readBytes(data, 0, length);
            }
            catch ( IOException e ) {
                read = false;
            }
        }
        in.endLabel(labelRef);
        if ( !read ) {
            fail("can not read the lump");
        }
        for ( int i = 0; i < length; i++ ) {
            bytes.add(data[i] & 0xFF);
        }
    }

    public int size()
    {
        return bytes.size();
    }

    public int readUnsignedByte(int position) throws IOException
    {
        if ( position < 0 || position >= size() ) {
            fail("read past the end of the lump");
        }
        return bytes.get(position);
    }

    public int readShort(int position) throws IOException
    {
        final int value = readUnsignedByte(position) | (readUnsignedByte(position + 1) << 8);
        return value >= 0x8000 ? value - 0x10000 : value;
    }

    public int readInt(int position) throws IOException
    {
        return readUnsignedByte(position) | (readUnsignedByte(position + 1) << 8) |
            (readUnsignedByte(position + 2) << 16) | (readUnsignedByte(position + 3) << 24);
    }

    /**
    A name of 8 characters at most, up to its first null character
    */
    public String readName(int position) throws IOException
    {
        return readText(position, 8);
    }

    /**
    A text of length characters at most, up to its first null character
    */
    public String readText(int position, int length) throws IOException
    {
        StringBuilder text = new StringBuilder();
        for ( int i = 0; i < length; i++ ) {
            final char c = (char)readUnsignedByte(position + i);
            if ( c == 0 ) {
                break;
            }
            text.append(c);
        }
        return text.toString();
    }

    /**
    Throws IOException with the message
    */
    public void fail(String message) throws IOException
    {
        throw new IOException(reader + ": " + message);
    }
}
