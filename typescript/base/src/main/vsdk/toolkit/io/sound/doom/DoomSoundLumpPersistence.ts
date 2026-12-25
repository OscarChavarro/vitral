import { DoomSoundLump } from "../../../media/doom/DoomSoundLump.js";
import { PcSpeakerSoundSynthesizer } from "../../../media/sound/PcSpeakerSoundSynthesizer.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DmxPcSpeakerPersistence } from "../DmxPcSpeakerPersistence.js";
import { DmxSoundPersistence } from "../DmxSoundPersistence.js";

/**
Port of `vsdk.toolkit.io.sound.doom.DoomSoundLumpPersistence`.

Reads a sound lump of Doom as samples that can be played, whatever its kind:
a digitized one (DS*) with `DmxSoundPersistence`, and one of the PC speaker
(DP*) with `DmxPcSpeakerPersistence` and the square waves of
`PcSpeakerSoundSynthesizer`
*/
export class DoomSoundLumpPersistence {
    /** The sample rate of the square waves of the PC speaker */
    public static readonly PC_SPEAKER_SAMPLE_RATE = 44100;

    private static readonly PC_SPEAKER_PREFIX = "DP";

    private constructor() {}

    /**
    The sound of the next length bytes, the ones of the lump of a name, or
    null when DMX does not play it. Throws IOException when they can not be
    read.
    */
    /// OWN (return): new object; the caller owns it
    public static importSoundLump(input: PersistenceElement, length: number, name: string): DoomSoundLump | null {
        const self = DoomSoundLumpPersistence;
        if (name.startsWith(self.PC_SPEAKER_PREFIX)) {
            /// OWN: released at the end of this function
            const speaker = DmxPcSpeakerPersistence.importSound(input, length);
            if (speaker === null) {
                return null;
            }
            return new DoomSoundLump(
                name,
                PcSpeakerSoundSynthesizer.toPcmSound(speaker, self.PC_SPEAKER_SAMPLE_RATE),
                "PC speaker, " + speaker.getLength() + " tones",
            );
        }
        /// OWN: released at the end of this function
        const sound = DmxSoundPersistence.importSound(input, length);
        return sound === null ? null : new DoomSoundLump(name, sound, sound.describeFormat());
    }
}
