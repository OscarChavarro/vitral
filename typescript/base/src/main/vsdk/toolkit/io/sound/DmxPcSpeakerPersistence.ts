import { IOException } from "../../../../java/io/IOException.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { PcSpeakerSound } from "../../media/sound/PcSpeakerSound.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte.

The fields are read one by one inside a label named sound, and the tones in
one run. The bytes of the lump after the tones, and every byte after the
header of a lump that DMX does not play, are skipped, so that the reader never
reads past the lump.
*/
export class DmxPcSpeakerPersistence {
    public static readonly PC_SPEAKER = 0;
    public static readonly HEADER_SIZE = 4;

    private static readonly SOUND_TYPE = "vsdk.toolkit.media.sound.PcSpeakerSound";
    private static readonly TONES_TYPE = "byte[]";

    private constructor() {}

    /**
    The sound of a lump, or null when DMX does not play it: a lump shorter
    than the header, another format, or more tones than the lump has. Throws
    IOException when the lump can not be read.
    */
    /// OWN (return): new object; the caller owns it
    public static importSound(input: PersistenceElement, length: number): PcSpeakerSound | null {
        if (length < 0) {
            throw new IOException("DmxPcSpeakerPersistence: negative length");
        }
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = input.startLabel(DmxPcSpeakerPersistence.SOUND_TYPE, "sound");
        try {
            return DmxPcSpeakerPersistence.importFields(input, length);
        } finally {
            input.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller owns it
    private static importFields(input: PersistenceElement, length: number): PcSpeakerSound | null {
        const self = DmxPcSpeakerPersistence;
        if (length < self.HEADER_SIZE) {
            self.skipTheRest(input, length);
            return null;
        }
        const format = input.readUInt16LE();
        const toneCount = input.readUInt16LE();
        const remaining = length - self.HEADER_SIZE;
        if (format !== self.PC_SPEAKER || toneCount > remaining) {
            self.skipTheRest(input, remaining);
            return null;
        }
        const tones = new Uint8Array(toneCount);
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = input.startLabel(self.TONES_TYPE, "tones");
        try {
            input.readBytes(tones, 0, toneCount);
        } finally {
            input.endLabel(labelRef);
        }
        self.skipTheRest(input, remaining - toneCount);
        const values = new ArrayList<number>(toneCount);
        for (let i = 0; i < toneCount; i++) {
            values.add(tones[i]!);
        }
        return new PcSpeakerSound(values);
    }

    private static skipTheRest(input: PersistenceElement, count: number): void {
        if (count > 0) {
            input.skip(count);
        }
    }
}
