package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.sound.PcSpeakerSound;

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte
*/
public final class DmxPcSpeakerPersistence
{
    public static final int PC_SPEAKER = 0;
    public static final int HEADER_SIZE = 4;

    private DmxPcSpeakerPersistence()
    {
    }

    /**
    The sound of a lump, or null when DMX does not play it: another format, or more tones than
    the lump has. Throws IOException when the lump can not be read.
    */
    public static PcSpeakerSound importSound(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxPcSpeakerPersistence",
            "vsdk.toolkit.media.sound.PcSpeakerSound", "sound");
        if ( lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != PC_SPEAKER ||
             lump.readUnsignedByte(1) != 0 ) {
            return null;
        }
        final int count = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
        if ( count > lump.size() - HEADER_SIZE ) {
            return null;
        }
        ArrayList<Integer> tones = new ArrayList<Integer>();
        for ( int i = 0; i < count; i++ ) {
            tones.add(lump.readUnsignedByte(HEADER_SIZE + i));
        }
        return new PcSpeakerSound(tones);
    }
}
