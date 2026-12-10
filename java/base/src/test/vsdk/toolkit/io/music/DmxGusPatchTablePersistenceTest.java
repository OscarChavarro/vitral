package vsdk.toolkit.io.music;

import java.io.IOException;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.DmxGusPatchTable;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DmxGusPatchTablePersistence, with their helpers.
*/
class DmxGusPatchTablePersistenceTest
{
    static DmxGusPatchTable read(String text)
    {
        final byte[] bytes = text.getBytes(StandardCharsets.ISO_8859_1);
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes);
        DmxGusPatchTable table = null;
        try {
            table = DmxGusPatchTablePersistence.importPatchTable(in, bytes.length);
        }
        catch ( IOException e ) {
            table = null;
        }
        return table;
    }

    @Test
    void readsTheLinesOfThePatches()
    {
        // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
        final String text = "# The patches\r\n" +
                            "\r\n" +
                            "0, 2, 1, 0, 0, acpiano # a comment\r\n" +
                            "1,2,3\r\n" +
                            " 163 , 128, 129, 130, 163 , bdrum1";

        // Action
        DmxGusPatchTable table = read(text);

        // Assert
        expectNe(null, table);
        expectEq(2, table.getCount());
        expectEq(0, table.getPatch(0).getInstrument());
        expectEq(2, table.getPatch(0).getPatch(0));
        expectEq(1, table.getPatch(0).getPatch(1));
        expectTrue(table.getPatch(0).getName().equals("acpiano"));
        expectEq(163, table.getPatch(1).getPatch(3));
        expectTrue(table.getPatch(1).getName().equals("bdrum1"));
        expectEq(1, table.find(163));
        expectEq(-1, table.find(5));
    }

    @Test
    void theTextEndsAtItsFirstNullCharacter() throws IOException
    {
        // Arrange: a line, a null character and another line
        final String text = "0, 2, 1, 0, 0, acpiano\n\0" + "1, 2, 1, 0, 0, brpiano\n";
        final byte[] bytes = text.getBytes(StandardCharsets.ISO_8859_1);
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes);

        // Action
        DmxGusPatchTable table = DmxGusPatchTablePersistence.importPatchTable(in, bytes.length);

        // Assert
        expectEq(1, table.getCount());
        expectTrue(table.getPatch(0).getName().equals("acpiano"));
    }

    @Test
    void aLineWithAWrongNumberIsNotRead()
    {
        // Arrange
        final String text = "0, 2, x, 0, 0, acpiano\n";

        // Action
        DmxGusPatchTable table = read(text);

        // Assert
        expectEq(null, table);
    }
}
