package vsdk.toolkit.io.music;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.DmxGusPatch;
import vsdk.toolkit.media.music.DmxGusPatchTable;

/**
Reads the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump, DMXGUSC in some IWADs): a text with a
line for each instrument and its fields separated by commas (the instrument, its patch with 256, 512, 768 and 1024
KB, and the name of the patch), up to the end of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer fields,
as the empty ones and the comments, are not patches.
*/
public final class DmxGusPatchTablePersistence
{
    /// The fields of a line of a patch
    public static final int FIELDS = 6;

    private DmxGusPatchTablePersistence()
    {
    }

    /**
    The fields of a line without its comment, separated by commas and without the spaces at their ends
    */
    private static ArrayList<String> splitLine(String line)
    {
        ArrayList<String> fields = new ArrayList<String>();
        final int comment = line.indexOf('#');
        final String text = comment < 0 ? line : line.substring(0, comment);
        int start = 0;

        for ( int comma = text.indexOf(','); comma >= 0; comma = text.indexOf(',', start) ) {
            fields.add(text.substring(start, comma).trim());
            start = comma + 1;
        }
        fields.add(text.substring(start).trim());
        return fields;
    }

    /**
    The table of the lump. Throws IOException when the lump can not be read or a number
    of a patch is not a number.
    */
    public static DmxGusPatchTable importPatchTable(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxGusPatchTablePersistence",
            "vsdk.toolkit.media.music.DmxGusPatchTable", "patches");
        ArrayList<DmxGusPatch> patches = new ArrayList<DmxGusPatch>();
        StringBuilder line = new StringBuilder();

        boolean ended = false;
        for ( int i = 0; i <= lump.size() && !ended; i++ ) {
            final char c = i < lump.size() ? (char)lump.readUnsignedByte(i) : 0;
            ended = c == 0;
            if ( !ended && c != '\n' ) {
                line.append(c);
                continue;
            }
            final ArrayList<String> fields = splitLine(line.toString());
            line = new StringBuilder();
            if ( fields.size() < FIELDS ) {
                continue;
            }
            try {
                int[] memory = new int[DmxGusPatch.MEMORY_SIZES];
                for ( int k = 0; k < DmxGusPatch.MEMORY_SIZES; k++ ) {
                    memory[k] = Integer.parseInt(fields.get(k + 1));
                }
                patches.add(new DmxGusPatch(Integer.parseInt(fields.get(0)), memory, fields.get(FIELDS - 1)));
            }
            catch ( NumberFormatException e ) {
                lump.fail("a number of a patch is not a number");
            }
        }
        return new DmxGusPatchTable(patches);
    }
}
