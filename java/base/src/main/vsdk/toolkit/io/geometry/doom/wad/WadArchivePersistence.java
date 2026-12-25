package vsdk.toolkit.io.geometry.doom.wad;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;

/**
Reads and writes the header and the directory of a WAD file, and reads the
bytes of its lumps.

The element holds the whole file and is seekable: the positions of the file
count from its first byte. The reader labels the header and every entry, so
that a MonitoredPersistenceElement can describe the bytes. A read or a write
that fails throws IOException.
*/
public final class WadArchivePersistence
{
    // Sizes, in bytes: the header (identification, lump count, position of the
    // directory), an entry of the directory (position, size, name) and a name
    public static final int HEADER_SIZE = 12;
    public static final int ENTRY_SIZE = 16;
    public static final int NAME_SIZE = 8;
    public static final int IDENTIFICATION_SIZE = 4;

    // Type names of the labels, as the classes are named in VITRAL
    private static final String DIRECTORY_TYPE = "vsdk.toolkit.common.archive.WadDirectory";
    private static final String LUMP_TYPE = "vsdk.toolkit.common.archive.WadLump";

    /**
    An operation of the element that fails with an IOException
    */
    private interface Operation
    {
        void run() throws IOException;
    }

    /**
    A read of the element that fails with an IOException
    */
    private interface Reading<T>
    {
        T read() throws IOException;
    }

    private WadArchivePersistence()
    {
    }

    /**
    Runs an operation of the element; its failure throws an IOException that
    says what could not be done (the status of the C++ port is the message of
    the exception of the element)
    */
    private static void check(Operation operation, String what) throws IOException
    {
        try {
            operation.run();
        }
        catch ( IOException e ) {
            throw new IOException("WadArchivePersistence: can not " + what + " (" + e.getMessage() + ")", e);
        }
    }

    private static <T> T check(Reading<T> reading, String what) throws IOException
    {
        try {
            return reading.read();
        }
        catch ( IOException e ) {
            throw new IOException("WadArchivePersistence: can not " + what + " (" + e.getMessage() + ")", e);
        }
    }

    private static int readInt(PersistenceElement in) throws IOException
    {
        return check(() -> in.readInt32LE(), "read the directory");
    }

    /**
    The text and null characters up to its size
    */
    private static void writeText(PersistenceElement out, String text, int size) throws IOException
    {
        byte[] bytes = new byte[WadArchivePersistence.NAME_SIZE];
        final byte[] characters = text.getBytes(StandardCharsets.ISO_8859_1);
        final int length = characters.length < size ? characters.length : size;
        System.arraycopy(characters, 0, bytes, 0, length);
        check(() -> out.writeBytes(bytes, 0, size), "write the directory");
    }

    /**
    The header and then the directory, wherever the header says it is
    */
    public static WadDirectory importDirectory(PersistenceElement in) throws IOException
    {
        final WadHeader header = importHeader(in);
        check(() -> in.seek(header.getDirectoryPosition()), "seek the directory");
        return importEntries(in, header);
    }

    /**
    The header, at the start of the file
    */
    public static WadHeader importHeader(PersistenceElement in) throws IOException
    {
        check(() -> in.seek(0), "seek the header");
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel directoryLabelRef = in.startLabel(DIRECTORY_TYPE, "header");
        final String identification = check(() -> in.readFixedSizeAsciiString(IDENTIFICATION_SIZE),
            "read the header");
        final int count = readInt(in);
        final int directoryPosition = readInt(in);
        in.endLabel(directoryLabelRef);
        if ( count < 0 || directoryPosition < 0 ) {
            throw new IOException("WadArchivePersistence: not a WAD file");
        }
        return new WadHeader(identification, count, directoryPosition);
    }

    /**
    The entries of the directory of the header, at the position of the element
    */
    public static WadDirectory importEntries(PersistenceElement in, WadHeader header) throws IOException
    {
        final int count = header.getLumpCount();
        final String identification = header.getIdentification();
        ArrayList<WadLump> lumps = new ArrayList<WadLump>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpsLabelRef = in.startLabel(DIRECTORY_TYPE, "lumps");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(LUMP_TYPE, "lump");
            final int position = readInt(in);
            final int size = readInt(in);
            final String name = check(() -> in.readFixedSizeAsciiString(NAME_SIZE), "read the directory");
            lumps.add(new WadLump(name, position, size));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpsLabelRef);
        return new WadDirectory(identification, lumps);
    }

    /**
    The bytes of a lump, unsigned, from 0 to 255
    */
    public static ArrayList<Integer> importLump(PersistenceElement in, WadLump lump) throws IOException
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        if ( lump.getSize() <= 0 ) {
            return bytes;
        }
        /// OWN: used only in this method; released at its end.
        byte[] data = new byte[lump.getSize()];
        check(() -> {
            in.seek(lump.getPosition());
            in.readBytes(data, 0, lump.getSize());
        }, "read a lump");
        for ( int i = 0; i < lump.getSize(); i++ ) {
            bytes.add(data[i] & 0xFF);
        }
        return bytes;
    }

    /**
    The header, at the position of the element, with the position of the
    directory in the file
    */
    public static void exportHeader(PersistenceElement out, WadDirectory directory, int directoryPosition)
        throws IOException
    {
        writeText(out, directory.getIdentification(), IDENTIFICATION_SIZE);
        check(() -> out.writeInt32LE(directory.getLumpCount()), "write the header");
        check(() -> out.writeInt32LE(directoryPosition), "write the header");
    }

    /**
    The entries of the directory, at the position of the element
    */
    public static void exportDirectory(PersistenceElement out, WadDirectory directory) throws IOException
    {
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final WadLump lump = directory.getLump(i);
            check(() -> out.writeInt32LE(lump.getPosition()), "write the directory");
            check(() -> out.writeInt32LE(lump.getSize()), "write the directory");
            writeText(out, lump.getName(), NAME_SIZE);
        }
    }
}
