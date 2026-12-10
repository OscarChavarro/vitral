import { ArrayList } from "../../../../java/util/ArrayList.js";
import { PcSpeakerSound } from "../../media/sound/PcSpeakerSound.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte
*/
export class DmxPcSpeakerPersistence {
    public static readonly PC_SPEAKER = 0;
    public static readonly HEADER_SIZE = 4;

    /**
    The sound of a lump, or null when DMX does not play it: another format, or more tones than
    the lump has. Throws IOException when the lump can not be read.
    */
    public static importSound(input: PersistenceElement, length: number): PcSpeakerSound | null {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxPcSpeakerPersistence",
            "vsdk.toolkit.media.sound.PcSpeakerSound",
            "sound",
        );
        if (
            lump.size() < DmxPcSpeakerPersistence.HEADER_SIZE ||
            lump.readUnsignedByte(0) !== DmxPcSpeakerPersistence.PC_SPEAKER ||
            lump.readUnsignedByte(1) !== 0
        ) {
            return null;
        }
        const count = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
        if (count > lump.size() - DmxPcSpeakerPersistence.HEADER_SIZE) {
            return null;
        }
        const tones = new ArrayList<number>(count);
        for (let i = 0; i < count; i++) {
            tones.add(lump.readUnsignedByte(DmxPcSpeakerPersistence.HEADER_SIZE + i));
        }
        return new PcSpeakerSound(tones);
    }
}
