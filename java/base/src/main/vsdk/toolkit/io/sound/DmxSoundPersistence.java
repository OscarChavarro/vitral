package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.sound.PcmSound;

/**
Reads the digitized sounds of the DMX sound library of the Doom engine (the
DS* lumps of Doom, the sound lumps of Heretic, Hexen and Strife, and the
voices of Strife): the format (3), the sample rate (16 bits), the number of
samples (32 bits), and 8-bit unsigned mono samples. DMX does not play the 16
samples at each end, so the sound has the ones between them.
*/
public final class DmxSoundPersistence
{
    public static final int DIGITIZED = 3;
    public static final int HEADER_SIZE = 8;
    // The samples skipped at each end
    public static final int PADDING = 16;
    // DMX does not play a sound with this number of samples or less
    public static final int SHORTEST = 48;

    private DmxSoundPersistence()
    {
    }

    /**
    The sound of a lump, or null when DMX does not play it: another format, more samples
    than the lump has, or SHORTEST samples or less. Throws IOException when the lump can not be read.
    */
    public static PcmSound importSound(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxSoundPersistence",
            "vsdk.toolkit.media.sound.PcmSound", "sound");
        if ( lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != DIGITIZED || lump.readUnsignedByte(1) != 0 ) {
            return null;
        }
        final int sampleRate = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
        // An unsigned 32 bits number
        int samples = 0;
        for ( int i = 7; i >= 4; i-- ) {
            samples = (samples << 8) | lump.readUnsignedByte(i);
        }
        if ( Integer.compareUnsigned(samples, lump.size() - HEADER_SIZE) > 0 ||
             Integer.compareUnsigned(samples, SHORTEST) <= 0 ) {
            return null;
        }
        ArrayList<Integer> data = new ArrayList<Integer>();
        final int last = HEADER_SIZE + samples - PADDING;
        for ( int i = HEADER_SIZE + PADDING; i < last; i++ ) {
            data.add(lump.readUnsignedByte(i));
        }
        return new PcmSound(sampleRate, 1, 8, data);
    }
}
