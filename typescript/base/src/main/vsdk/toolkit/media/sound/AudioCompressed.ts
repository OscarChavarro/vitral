import { IOException } from "../../../../java/io/IOException.js";
import { Entity } from "../../common/Entity.js";
import { Audio } from "./Audio.js";
import type { AudioDecoder } from "./AudioDecoder.js";
import type { PcmSound } from "./PcmSound.js";

/**
Port of `vsdk.toolkit.media.sound.AudioCompressed`.

A compressed sound, the counterpart of `RGBAImageCompressed` for the
`Audio`: it keeps the bytes of the file in memory, as they are, and the
format that compresses them. There is no access to its samples; an
`AudioDecoder` of its format gives them, as a `PcmSound` (`decompress`).

The sample rate, the channels and the frames are the ones that whoever makes
it knows: 0 until the headers of the format are read or the sound is decoded.

This class is the place prepared for the compressed formats, which an
`AudioDecoder` decodes (`doc/audio.md`, section 5).
*/
export class AudioCompressed extends Audio {
    public static readonly COMPRESSION_UNKNOWN = 0;
    public static readonly COMPRESSION_OGG_VORBIS = 1;
    public static readonly COMPRESSION_MP3 = 2;

    private readonly compressionFormat: number;
    private readonly sampleRate: number;
    private readonly channels: number;
    private readonly frameCount: number;
    private readonly data: Uint8Array;

    /** It keeps the array, without a copy */
    public constructor(
        inCompressionFormat: number,
        inSampleRate: number,
        inChannels: number,
        inFrameCount: number,
        inData: Uint8Array,
    ) {
        super();
        this.compressionFormat = inCompressionFormat;
        this.sampleRate = inSampleRate;
        this.channels = inChannels;
        this.frameCount = inFrameCount;
        this.data = inData;
    }

    /**
    A sound of which only the bytes are known, of the format that they tell
    (`formatOf`): the constructor of the bytes of Java
    */
    /// OWN (return): new object; the caller owns it
    public static ofBytes(bytes: Uint8Array): AudioCompressed {
        return new AudioCompressed(AudioCompressed.formatOf(bytes), 0, 0, 0, bytes);
    }

    /**
    The format of some bytes, from their first ones: an Ogg page starts with
    `OggS`, and an MP3 file with an `ID3` tag or with the header of a frame
    (11 bits in 1, the synchronism, and the layer III)
    */
    public static formatOf(bytes: Uint8Array): number {
        if (AudioCompressed.startsWith(bytes, "OggS")) {
            return AudioCompressed.COMPRESSION_OGG_VORBIS;
        }
        if (
            AudioCompressed.startsWith(bytes, "ID3") ||
            (bytes.length >= 2 && bytes[0] === 0xff && (bytes[1]! & 0xe6) === 0xe2)
        ) {
            return AudioCompressed.COMPRESSION_MP3;
        }
        return AudioCompressed.COMPRESSION_UNKNOWN;
    }

    private static startsWith(bytes: Uint8Array, text: string): boolean {
        if (bytes.length < text.length) {
            return false;
        }
        for (let i = 0; i < text.length; i++) {
            if (bytes[i] !== text.charCodeAt(i)) {
                return false;
            }
        }
        return true;
    }

    public getCompressionFormat(): number {
        return this.compressionFormat;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getFrameCount(): number {
        return this.frameCount;
    }

    /** The compressed bytes, the array of the sound itself */
    public getData(): Uint8Array {
        return this.data;
    }

    public override getSizeInBytes(): number {
        return this.data.length + 4 * Entity.INT_SIZE_IN_BYTES + Entity.POINTER_SIZE_IN_BYTES;
    }

    /**
    The sound with its samples in memory. Throws IOException when the decoder
    does not take this format or the bytes are wrong.
    */
    /// OWN (return): new sound of the decoder; the caller owns it
    public async decompress(decoder: AudioDecoder): Promise<PcmSound> {
        if (!decoder.accepts(this.compressionFormat)) {
            throw new IOException("AudioCompressed: the decoder does not take the format " + this.compressionFormat);
        }
        return decoder.decode(this);
    }
}
