import type { AudioCompressed } from "./AudioCompressed.js";
import type { PcmSound } from "./PcmSound.js";

/**
Port of `vsdk.toolkit.media.sound.AudioDecoder`.

A decoder of compressed sounds, which each adapter gives with the library of
its platform (libvorbisfile, the Web Audio API...), so that `base` depends on
none. The one of the browsers is `WebAudioDecoder`, in
`@vitral/webgl` (`doc/audio.md`, section 5).
*/
export interface AudioDecoder {
    /** Whether it decodes a format (`AudioCompressed.COMPRESSION_OGG_VORBIS`...) */
    accepts(compressionFormat: number): boolean;

    /**
    The whole sound, with its samples in memory: a promise, since the
    browsers decode in the background (`decodeAudioData`). It is rejected
    with an IOException when the bytes are wrong.
    */
    /// OWN (return): new object; the caller owns it
    decode(audio: AudioCompressed): Promise<PcmSound>;
}
