package vsdk.toolkit.io.sound;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.sound.PcmSound;

/**
Reads the digitized sounds of the DMX sound library of the Doom engine (the
DS* lumps of Doom, the sound lumps of Heretic, Hexen and Strife, and the
voices of Strife): the format (3, 16 bits), the sample rate (16 bits), the
number of samples (32 bits), and 8-bit unsigned mono samples. DMX does not
play the 16 samples at each end, so the sound has the ones between them.

The fields are read one by one inside a label named sound, and the samples
in three runs: leadingPadding, samples and trailingPadding. The bytes of the
lump after the samples, and every byte after the header of a lump that DMX
does not play, are skipped, so that the reader never reads past the lump.
*/
public final class DmxSoundPersistence
{
    public static final int DIGITIZED = 3;
    public static final int HEADER_SIZE = 8;
    // The samples skipped at each end
    public static final int PADDING = 16;
    // DMX does not play a sound with this number of samples or less
    public static final int SHORTEST = 48;

    private static final String SOUND_TYPE = "vsdk.toolkit.media.sound.PcmSound";
    private static final String BYTES_TYPE = "byte[]";

    private DmxSoundPersistence()
    {
    }

    /**
    The sound of a lump, or null when DMX does not play it: a lump shorter
    than the header, another format, more samples than the lump has, or
    SHORTEST samples or less. Throws IOException when the lump can not be
    read.
    */
    /// OWN (return): new object; the caller holds it.
    public static PcmSound importSound(PersistenceElement in, int length) throws IOException
    {
        if ( length < 0 ) {
            throw new IOException("DmxSoundPersistence: negative length");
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
    private static PcmSound importFields(PersistenceElement in, int length) throws IOException
    {
        if ( length < HEADER_SIZE ) {
            skipTheRest(in, length);
            return null;
        }
        final int format = in.readUInt16LE();
        final int sampleRate = in.readUInt16LE();
        final long sampleCount = in.readUInt32LE();
        final int remaining = length - HEADER_SIZE;
        if ( format != DIGITIZED || sampleCount > remaining || sampleCount <= SHORTEST ) {
            skipTheRest(in, remaining);
            return null;
        }
        final int count = (int)sampleCount;
        importBytes(in, PADDING, "leadingPadding");
        final byte[] samples = importBytes(in, count - 2 * PADDING, "samples");
        importBytes(in, PADDING, "trailingPadding");
        skipTheRest(in, remaining - count);
        return new PcmSound(sampleRate, 1, 8, samples);
    }

    /**
    A run of count bytes, read at once inside a label
    */
    private static byte[] importBytes(PersistenceElement in, int count, String name) throws IOException
    {
        final byte[] bytes = new byte[count];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(BYTES_TYPE, name);
        try {
            in.readBytes(bytes, 0, count);
        }
        finally {
            in.endLabel(labelRef);
        }
        return bytes;
    }

    private static void skipTheRest(PersistenceElement in, int count) throws IOException
    {
        if ( count > 0 ) {
            in.skip(count);
        }
    }
}
