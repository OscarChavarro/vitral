import { IOException } from "../../../../java/io/IOException.js";
import { PcmSound } from "../../media/sound/PcmSound.js";
import type { PersistenceElement } from "../PersistenceElement.js";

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
export class DmxSoundPersistence {
    public static readonly DIGITIZED = 3;
    public static readonly HEADER_SIZE = 8;
    // The samples skipped at each end
    public static readonly PADDING = 16;
    // DMX does not play a sound with this number of samples or less
    public static readonly SHORTEST = 48;

    private static readonly SOUND_TYPE = "vsdk.toolkit.media.sound.PcmSound";
    private static readonly BYTES_TYPE = "byte[]";

    private constructor() {}

    /**
    The sound of a lump, or null when DMX does not play it: a lump shorter
    than the header, another format, more samples than the lump has, or
    SHORTEST samples or less. Throws IOException when the lump can not be
    read.
    */
    /// OWN (return): new object; the caller owns it
    public static importSound(input: PersistenceElement, length: number): PcmSound | null {
        if (length < 0) {
            throw new IOException("DmxSoundPersistence: negative length");
        }
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = input.startLabel(DmxSoundPersistence.SOUND_TYPE, "sound");
        try {
            return DmxSoundPersistence.importFields(input, length);
        } finally {
            input.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller owns it
    private static importFields(input: PersistenceElement, length: number): PcmSound | null {
        const self = DmxSoundPersistence;
        if (length < self.HEADER_SIZE) {
            self.skipTheRest(input, length);
            return null;
        }
        const format = input.readUInt16LE();
        const sampleRate = input.readUInt16LE();
        const sampleCount = input.readUInt32LE();
        const remaining = length - self.HEADER_SIZE;
        if (format !== self.DIGITIZED || sampleCount > remaining || sampleCount <= self.SHORTEST) {
            self.skipTheRest(input, remaining);
            return null;
        }
        const count = sampleCount;
        self.importBytes(input, self.PADDING, "leadingPadding");
        const samples = self.importBytes(input, count - 2 * self.PADDING, "samples");
        self.importBytes(input, self.PADDING, "trailingPadding");
        self.skipTheRest(input, remaining - count);
        return new PcmSound(sampleRate, 1, 8, samples);
    }

    /**
    A run of count bytes, read at once inside a label
    */
    private static importBytes(input: PersistenceElement, count: number, name: string): Uint8Array {
        const bytes = new Uint8Array(count);
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = input.startLabel(DmxSoundPersistence.BYTES_TYPE, name);
        try {
            input.readBytes(bytes, 0, count);
        } finally {
            input.endLabel(labelRef);
        }
        return bytes;
    }

    private static skipTheRest(input: PersistenceElement, count: number): void {
        if (count > 0) {
            input.skip(count);
        }
    }
}
