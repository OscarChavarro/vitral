package vsdk.toolkit.io.geometry.doom.wad;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of WadArchivePersistence, with their helpers.
*/
class WadArchivePersistenceTest
{
    /**
    A WAD of two lumps: the header, the bytes of the lumps and the directory
    */
    static ByteArrayOutputStream writeSmallWad() throws IOException
    {
        ArrayList<WadLump> lumps = new ArrayList<WadLump>();
        lumps.add(new WadLump("FIRST", WadArchivePersistence.HEADER_SIZE, 3));
        lumps.add(new WadLump("SECOND", WadArchivePersistence.HEADER_SIZE + 3, 0));
        final WadDirectory directory = new WadDirectory("PWAD", lumps);
        final byte[] data = { 7, 8, 9 };
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, WadArchivePersistence.HEADER_SIZE + 3);
        out.writeBytes(data, 0, 3);
        WadArchivePersistence.exportDirectory(out, directory);
        return bytes;
    }

    @Test
    void readsWhatItWrites() throws IOException
    {
        // Arrange
        ByteArrayOutputStream bytes = writeSmallWad();
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes.toByteArray());

        // Action
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final ArrayList<Integer> first = WadArchivePersistence.importLump(in, directory.getLump(0));
        final ArrayList<Integer> second = WadArchivePersistence.importLump(in, directory.getLump(1));

        // Assert
        expectEq(WadArchivePersistence.HEADER_SIZE + 3 + 2 * WadArchivePersistence.ENTRY_SIZE, bytes.size());
        expectTrue(directory.getIdentification().equals("PWAD"));
        expectEq(2, directory.getLumpCount());
        expectTrue(directory.getLump(1).getName().equals("SECOND"));
        expectEq(1, directory.findLump("second"));
        expectEq(-1, directory.findLump("THIRD"));
        expectEq(3, first.size());
        expectEq(9, first.get(2));
        expectEq(0, second.size());
    }

    @Test
    void aShortFileIsNotAWad()
    {
        final byte[] bytes = { 'I', 'W', 'A', 'D', 1, 0 };
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes);
        expectThrow(IOException.class, () -> WadArchivePersistence.importDirectory(in));
    }

    /**
    The header and the directory of a WAD file of the tests, written as they were
    */
    static void expectTheDirectoryWrittenAsItWas(String fileName) throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound(fileName));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final ArrayList<Integer> header =
            WadArchivePersistence.importLump(in, new WadLump("", 0, WadArchivePersistence.HEADER_SIZE));
        final int directoryPosition =
            header.get(8) | (header.get(9) << 8) | (header.get(10) << 16) | (header.get(11) << 24);
        final ArrayList<Integer> entries = WadArchivePersistence.importLump(in,
            new WadLump("", directoryPosition, directory.getLumpCount() * WadArchivePersistence.ENTRY_SIZE));
        in.close();

        // Action
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, directoryPosition);
        WadArchivePersistence.exportDirectory(out, directory);

        // Assert
        expectTrue(directory.getIdentification().equals("IWAD"));
        expectGe(directory.findLump("E1M1"), 0);
        expectEq(header.size() + entries.size(), bytes.size());
        final byte[] written = bytes.toByteArray();
        boolean sameHeader = true;
        for ( int i = 0; i < header.size(); i++ ) {
            sameHeader = sameHeader && (written[i] & 0xFF) == header.get(i);
        }
        boolean sameEntries = true;
        for ( int i = 0; i < entries.size(); i++ ) {
            sameEntries = sameEntries && (written[header.size() + i] & 0xFF) == entries.get(i);
        }
        expectTrue(sameHeader);
        expectTrue(sameEntries);
    }

    @Test
    void writesTheDirectoryOfDoomAsItWas() throws IOException
    {
        expectTheDirectoryWrittenAsItWas("doom.wad");
    }

    @Test
    void writesTheDirectoryOfTheSharewareWadAsItWas() throws IOException
    {
        expectTheDirectoryWrittenAsItWas("doomShareware.wad");
    }
}
