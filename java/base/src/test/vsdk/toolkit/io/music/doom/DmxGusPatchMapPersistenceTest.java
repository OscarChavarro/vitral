package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentMap;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of DmxGusPatchMapPersistence, with their helpers.
*/
class DmxGusPatchMapPersistenceTest
{
    static SampledInstrumentMap read(String text, int memory)
    {
        final byte[] bytes = text.getBytes(StandardCharsets.ISO_8859_1);
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes);
        SampledInstrumentMap map = null;
        try {
            map = DmxGusPatchMapPersistence.importPatchMap(in, bytes.length, memory);
        }
        catch ( IOException e ) {
            map = null;
        }
        return map;
    }

    @Test
    void readsTheLinesOfThePatches()
    {
        // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
        final String text = "# The patches\r\n" +
                            "\r\n" +
                            "0, 2, 1, 0, 0, acpiano # a comment\r\n" +
                            "1,2,3\r\n" +
                            "2, 2, 1, 2, 2, eguitar\r\n" +
                            " 163 , 128, 129, 130, 163 , bdrum1\r\n" +
                            "155, 128, 128, 128, 128, highq\r\n" +
                            "128, 128, 128, 128, 128, blank";

        // Action
        SampledInstrumentMap small = read(text, 256);
        SampledInstrumentMap large = read(text, 1024);
        SampledInstrumentMap unlimited = read(text, DmxGusPatchMapPersistence.UNLIMITED_MEMORY);

        // Assert: the file of a patch is the one of the first line that has it
        expectNe(null, small);
        expectNe(null, large);
        expectNe(null, unlimited);
        expectEq("eguitar", unlimited.getProgramFile(2));
        expectEq("bdrum1", unlimited.getPercussionFile(35));
        expectEq("highq", unlimited.getPercussionFile(27));
        expectEq("", unlimited.getPercussionFile(0));
        expectEq("acpiano", small.getProgramFile(0));
        expectEq("", small.getProgramFile(1));
        expectEq("acpiano", small.getProgramFile(2));
        expectEq("eguitar", large.getProgramFile(2));
        expectEq("bdrum1", large.getPercussionFile(35));
        expectEq("", large.getPercussionFile(36));
    }

    @Test
    void theTextEndsAtItsFirstNullCharacter() throws IOException
    {
        // Arrange: a line, a null character and another line
        final String text = "0, 2, 1, 0, 0, acpiano\n\0" + "1, 2, 1, 0, 0, brpiano\n";
        final byte[] bytes = text.getBytes(StandardCharsets.ISO_8859_1);
        FilePersistenceElement in = FilePersistenceElement.ofBytes(bytes);

        // Action
        SampledInstrumentMap map = DmxGusPatchMapPersistence.importPatchMap(in, bytes.length, 1024);

        // Assert
        expectEq("acpiano", map.getProgramFile(0));
        expectEq("", map.getProgramFile(1));
    }

    @Test
    void aLineWithAWrongNumberIsNotRead()
    {
        // Arrange
        final String text = "0, 2, x, 0, 0, acpiano\n";

        // Action
        SampledInstrumentMap map = read(text, 1024);

        // Assert
        expectEq(null, map);
    }
}
