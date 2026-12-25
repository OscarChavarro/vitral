package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentMap;

/**
Reads which patch of the Gravis UltraSound plays each instrument in the Doom engine (the DMXGUS lump, DMXGUSC in some
IWADs) as a `SampledInstrumentMap`. The lump is a text with a line for each instrument and its fields separated by
commas (the instrument, its patch with 256, 512, 768 and 1024 KB in the card, and the name of the patch), up to the end
of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer
fields, as the empty ones and the comments, are not patches.

What is of DMX stays here: its instruments are the programs of General MIDI and then 128 plus each key of the
percussion, the patch depends on the memory of the card, and its file is the one named in the first line that has that
patch, which is not always the line of the patch itself.
*/
public final class DmxGusPatchMapPersistence
{
    /// The fields of a line of a patch
    public static final int FIELDS = 6;
    /// The memory of the cards with all the patches, in kilobytes
    public static final int WHOLE_MEMORY = 1024;
    /// The memory of a synthesizer that is not a card: each instrument has its own patch
    public static final int UNLIMITED_MEMORY = 0;

    private static final int MEMORY_STEP = 256;
    private static final int MEMORY_SIZES = 4;
    private static final int FIRST_PERCUSSION = 128;
    /// The percussion of the driver of the card, which has more keys than the one of General MIDI
    private static final int FIRST_PATCHED_KEY = 27;
    private static final int LAST_PATCHED_KEY = 87;
    private static final int INSTRUMENTS = FIRST_PERCUSSION + GeneralMidi.KEYS;

    private DmxGusPatchMapPersistence()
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
    The map of the lump. Throws IOException when the lump can not be read or a number of a patch is not a number.
    @param memory the memory of the card, in kilobytes, or UNLIMITED_MEMORY
    */
    /// OWN (return): new object; the caller holds it.
    public static SampledInstrumentMap importPatchMap(PersistenceElement in, int length, int memory) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxGusPatchMapPersistence",
            "vsdk.toolkit.media.music.synthesis.SampledInstrumentMap", "patches");
        final SampledInstrumentMap map = new SampledInstrumentMap();
        final String[] fileOfPatch = new String[INSTRUMENTS];
        for ( int i = 0; i < INSTRUMENTS; i++ ) {
            fileOfPatch[i] = "";
        }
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
                addPatch(map, fileOfPatch, fields, memory);
            }
            catch ( NumberFormatException e ) {
                lump.fail("a number of a patch is not a number");
            }
        }
        return map;
    }

    /// BORROW: `fileOfPatchRef`: valid during the call.
    private static void addPatch(SampledInstrumentMap map, String[] fileOfPatchRef, ArrayList<String> fields, int memory)
    {
        final int[] numbers = new int[1 + MEMORY_SIZES];
        for ( int i = 0; i < numbers.length; i++ ) {
            numbers[i] = Integer.parseInt(fields.get(i));
        }
        final int instrument = numbers[0];
        final int patch = numbers[Math.max(1, Math.min(MEMORY_SIZES, memory / MEMORY_STEP))];
        if ( !isInstrument(instrument) || patch < 0 || patch >= INSTRUMENTS ) {
            return;
        }
        if ( fileOfPatchRef[patch].length() == 0 ) {
            fileOfPatchRef[patch] = fields.get(FIELDS - 1);
        }
        final String file = memory == UNLIMITED_MEMORY ? fields.get(FIELDS - 1) : fileOfPatchRef[patch];
        if ( instrument < FIRST_PERCUSSION ) {
            map.setProgramFile(instrument, file);
        }
        else {
            map.setPercussionFile(instrument - FIRST_PERCUSSION, file);
        }
    }

    private static boolean isInstrument(int instrument)
    {
        final int key = instrument - FIRST_PERCUSSION;
        return instrument >= 0 && instrument < FIRST_PERCUSSION ||
            key >= FIRST_PATCHED_KEY && key <= LAST_PATCHED_KEY;
    }
}
