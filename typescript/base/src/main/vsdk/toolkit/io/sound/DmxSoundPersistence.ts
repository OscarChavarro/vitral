import { ArrayList } from "../../../../java/util/ArrayList.js";
import { PcmSound } from "../../media/sound/PcmSound.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads the digitized sounds of the DMX sound library of the Doom engine (the
DS* lumps of Doom, the sound lumps of Heretic, Hexen and Strife, and the
voices of Strife): the format (3), the sample rate (16 bits), the number of
samples (32 bits), and 8-bit unsigned mono samples. DMX does not play the 16
samples at each end, so the sound has the ones between them.
*/
export class DmxSoundPersistence {
    public static readonly DIGITIZED = 3;
    public static readonly HEADER_SIZE = 8;
    // The samples skipped at each end
    public static readonly PADDING = 16;
    // DMX does not play a sound with this number of samples or less
    public static readonly SHORTEST = 48;

    /**
    The sound of a lump, or null when DMX does not play it: another format, more samples
    than the lump has, or SHORTEST samples or less. Throws IOException when the lump can not be read.
    */
    public static importSound(input: PersistenceElement, length: number): PcmSound | null {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxSoundPersistence",
            "vsdk.toolkit.media.sound.PcmSound",
            "sound",
        );
        if (
            lump.size() < DmxSoundPersistence.HEADER_SIZE ||
            lump.readUnsignedByte(0) !== DmxSoundPersistence.DIGITIZED ||
            lump.readUnsignedByte(1) !== 0
        ) {
            return null;
        }
        const sampleRate = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
        // An unsigned number of 32 bits, as in C++
        let samples = 0;
        for (let i = 7; i >= 4; i--) {
            samples = ((samples << 8) | lump.readUnsignedByte(i)) >>> 0;
        }
        if (
            samples > (lump.size() - DmxSoundPersistence.HEADER_SIZE) >>> 0 ||
            samples <= DmxSoundPersistence.SHORTEST
        ) {
            return null;
        }
        const data = new ArrayList<number>();
        const last = DmxSoundPersistence.HEADER_SIZE + (samples | 0) - DmxSoundPersistence.PADDING;
        for (let i = DmxSoundPersistence.HEADER_SIZE + DmxSoundPersistence.PADDING; i < last; i++) {
            data.add(lump.readUnsignedByte(i));
        }
        return new PcmSound(sampleRate, 1, 8, data);
    }
}
