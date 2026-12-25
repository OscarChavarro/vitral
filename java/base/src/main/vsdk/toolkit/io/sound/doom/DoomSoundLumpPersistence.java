package vsdk.toolkit.io.sound.doom;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.sound.DmxPcSpeakerPersistence;
import vsdk.toolkit.io.sound.DmxSoundPersistence;
import vsdk.toolkit.media.doom.DoomSoundLump;
import vsdk.toolkit.media.sound.PcSpeakerSound;
import vsdk.toolkit.media.sound.PcSpeakerSoundSynthesizer;
import vsdk.toolkit.media.sound.PcmSound;

/**
Reads a sound lump of Doom as samples that can be played, whatever its kind:
a digitized one (DS*) with `DmxSoundPersistence`, and one of the PC speaker
(DP*) with `DmxPcSpeakerPersistence` and the square waves of
`PcSpeakerSoundSynthesizer`
*/
public final class DoomSoundLumpPersistence
{
    /// The sample rate of the square waves of the PC speaker
    public static final int PC_SPEAKER_SAMPLE_RATE = 44100;

    private static final String PC_SPEAKER_PREFIX = "DP";

    private DoomSoundLumpPersistence()
    {
    }

    /**
    The sound of the next length bytes, the ones of the lump of a name, or
    null when DMX does not play it. Throws IOException when they can not be
    read.
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomSoundLump importSoundLump(PersistenceElement in, int length, String name) throws IOException
    {
        if ( name.startsWith(PC_SPEAKER_PREFIX) ) {
            /// OWN: used only in this method; released at its end.
            final PcSpeakerSound speaker = DmxPcSpeakerPersistence.importSound(in, length);
            if ( speaker == null ) {
                return null;
            }
            return new DoomSoundLump(name, PcSpeakerSoundSynthesizer.toPcmSound(speaker, PC_SPEAKER_SAMPLE_RATE),
                "PC speaker, " + speaker.getLength() + " tones");
        }
        /// OWN: used only in this method; released at its end.
        final PcmSound sound = DmxSoundPersistence.importSound(in, length);
        return sound == null ? null : new DoomSoundLump(name, sound, sound.describeFormat());
    }
}
