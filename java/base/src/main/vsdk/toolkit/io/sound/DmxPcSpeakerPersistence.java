package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.sound.PcSpeakerSound;

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte.

The fields are read one by one inside a label named sound, and the tones in
one run. The bytes of the lump after the tones, and every byte after the
header of a lump that DMX does not play, are skipped, so that the reader never
reads past the lump.
*/
public final class DmxPcSpeakerPersistence
{
    public static final int PC_SPEAKER = 0;
    public static final int HEADER_SIZE = 4;

    private static final String SOUND_TYPE = "vsdk.toolkit.media.sound.PcSpeakerSound";
    private static final String TONES_TYPE = "byte[]";

    private DmxPcSpeakerPersistence()
    {
    }

    /**
    The sound of a lump, or null when DMX does not play it: a lump shorter
    than the header, another format, or more tones than the lump has. Throws
    IOException when the lump can not be read.
    */
    /// OWN (return): new object; the caller holds it.
    public static PcSpeakerSound importSound(PersistenceElement in, int length) throws IOException
    {
        if ( length < 0 ) {
            throw new IOException("DmxPcSpeakerPersistence: negative length");
        }
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(SOUND_TYPE, "sound");
        try {
            return importFields(in, length);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private static PcSpeakerSound importFields(PersistenceElement in, int length) throws IOException
    {
        if ( length < HEADER_SIZE ) {
            skipTheRest(in, length);
            return null;
        }
        final int format = in.readUInt16LE();
        final int toneCount = in.readUInt16LE();
        final int remaining = length - HEADER_SIZE;
        if ( format != PC_SPEAKER || toneCount > remaining ) {
            skipTheRest(in, remaining);
            return null;
        }
        final byte[] tones = new byte[toneCount];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(TONES_TYPE, "tones");
        try {
            in.readBytes(tones, 0, toneCount);
        }
        finally {
            in.endLabel(labelRef);
        }
        skipTheRest(in, remaining - toneCount);
        ArrayList<Integer> values = new ArrayList<Integer>(toneCount);
        for ( int i = 0; i < toneCount; i++ ) {
            values.add(tones[i] & 0xFF);
        }
        return new PcSpeakerSound(values);
    }

    private static void skipTheRest(PersistenceElement in, int count) throws IOException
    {
        if ( count > 0 ) {
            in.skip(count);
        }
    }
}
