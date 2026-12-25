import { IOException } from "../../../../java/io/IOException.js";
import { AudioCompressed } from "../../media/sound/AudioCompressed.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.sound.AudioCompressedPersistence`.

Reads the files of compressed sound (`.ogg`, `.mp3`) into memory, as they
are, and tells their format. The skeleton of their readers: the headers of
each format (the pages of Ogg, the frames of MP3) are not read yet
(`doc/audio.md`, section 5).
*/
export class AudioCompressedPersistence {
    private static readonly AUDIO_TYPE = "vsdk.toolkit.media.sound.AudioCompressed";

    private constructor() {}

    /**
    The sound of the next length bytes. Throws IOException when they can not be
    read or are of no known format.
    */
    /// OWN (return): new object; the caller owns it
    public static importAudio(input: PersistenceElement, length: number): AudioCompressed {
        if (length < 0) {
            throw new IOException("AudioCompressedPersistence: negative length");
        }
        const bytes = new Uint8Array(length);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(AudioCompressedPersistence.AUDIO_TYPE, "audio");
        try {
            input.readBytes(bytes, 0, length);
        } finally {
            input.endLabel(labelRef);
        }
        /// OWN: returned to the caller
        const audio = AudioCompressed.ofBytes(bytes);
        if (audio.getCompressionFormat() === AudioCompressed.COMPRESSION_UNKNOWN) {
            throw new IOException("AudioCompressedPersistence: neither Ogg Vorbis nor MP3");
        }
        return audio;
    }
}
