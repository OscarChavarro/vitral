package vsdk.toolkit.io.geometry.doom;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomWadPersistence, with their helpers.
*/
class DoomWadPersistenceTest
{
    private static final int HEADER_SIZE = 12;
    private static final int LUMP_SIZE = 4;

    static void addInt(ByteArrayOutputStream bytes, int value)
    {
        for ( int i = 0; i < 4; i++ ) {
            bytes.write((value >> (8 * i)) & 0xFF);
        }
    }

    static void addText(ByteArrayOutputStream bytes, String text, int size)
    {
        final byte[] characters = text.getBytes(StandardCharsets.ISO_8859_1);
        for ( int i = 0; i < size; i++ ) {
            bytes.write(i < characters.length ? characters[i] : 0);
        }
    }

    /**
    A WAD whose lumps are one integer 0: a table that counts no elements
    */
    static byte[] wadOf(String[] names)
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addText(bytes, "PWAD", 4);
        addInt(bytes, names.length);
        addInt(bytes, HEADER_SIZE + LUMP_SIZE * names.length);
        for ( int i = 0; i < names.length; i++ ) {
            addInt(bytes, 0);
        }
        for ( int i = 0; i < names.length; i++ ) {
            addInt(bytes, HEADER_SIZE + LUMP_SIZE * i);
            addInt(bytes, LUMP_SIZE);
            addText(bytes, names[i], 8);
        }
        return bytes.toByteArray();
    }

    /**
    The folders and the lumps of contents, in the order in which they are read, each one after the > of its depth
    */
    static String contentsOf(byte[] wad) throws IOException
    {
        StringBuilder contents = new StringBuilder();
        Map<Integer, Integer> depths = new HashMap<Integer, Integer>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(wad), e -> {
            if ( e.operation() != PersistenceOperation.LABEL_START ) {
                return;
            }
            final Integer parent = depths.get(e.parentLabelId());
            if ( e.labelName().equals("contents") ) {
                depths.put(e.labelId(), 0);
            }
            else if ( parent != null && parent < 2 ) {
                depths.put(e.labelId(), parent + 1);
                contents.append(">".repeat(parent + 1) + e.labelName() + ":" + e.labelType() + " ");
            }
        });
        DoomWadPersistence.importWad(in);
        return contents.toString();
    }

    @Test
    void putsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst() throws IOException
    {
        // Arrange
        final String[] names = { "TEXTURE1", "TEXTURE2", "PNAMES" };

        // Action
        final String contents = contentsOf(wadOf(names));

        // Assert
        expectEq(">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames " +
            ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] " +
            ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ", contents);
    }
}
