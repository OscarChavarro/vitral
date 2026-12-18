import { IOException } from "../../../../java/io/IOException.js";
import { PcmSound } from "../../media/sound/PcmSound.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads and writes the wave files (WAV) of linear PCM samples: a RIFF file of
form WAVE, with a `fmt ` chunk (the format, 1 for PCM, the channels, the
sample rate, the bytes per second, the bytes of a frame and the bits of a
sample) and a `data` chunk with the samples. Every number is little endian,
and a chunk of an odd size is followed by a byte of padding.

The reader reads the fields one by one inside a label named wave, each chunk
inside a label named chunk, and skips the chunks it does not know (`LIST`,
`fact`...), the bytes of a `fmt ` chunk after its 16 bytes, and the bytes
after the RIFF file.
*/
export class WavPersistence {
    public static readonly PCM = 1;
    /// The bytes of a `fmt ` chunk of PCM
    public static readonly FORMAT_SIZE = 16;
    /// The bytes of the RIFF header, and of the header of a chunk
    public static readonly RIFF_HEADER_SIZE = 12;
    public static readonly CHUNK_HEADER_SIZE = 8;

    private static readonly RIFF = "RIFF";
    private static readonly WAVE = "WAVE";
    private static readonly FORMAT = "fmt ";
    private static readonly DATA = "data";
    private static readonly SOUND_TYPE = "vsdk.toolkit.media.sound.PcmSound";
    private static readonly CHUNK_TYPE = "riffChunk";
    private static readonly BYTES_TYPE = "byte[]";

    private constructor() {}

    /**
    Writes the sound as a wave file of PCM samples
    */
    public static exportWav(out: PersistenceElement, sound: PcmSound): void {
        const self = WavPersistence;
        const data = sound.toByteArray();
        const padding = data.length % 2;
        const blockAlign = sound.getChannels() * Math.trunc((sound.getBitsPerSample() + 7) / 8);
        self.writeTag(out, self.RIFF);
        out.writeInt32LE(
            4 + self.CHUNK_HEADER_SIZE + self.FORMAT_SIZE + self.CHUNK_HEADER_SIZE + data.length + padding,
        );
        self.writeTag(out, self.WAVE);
        self.writeTag(out, self.FORMAT);
        out.writeInt32LE(self.FORMAT_SIZE);
        out.writeInt16LE(self.PCM);
        out.writeInt16LE(sound.getChannels());
        out.writeInt32LE(sound.getSampleRate());
        out.writeInt32LE(sound.getSampleRate() * blockAlign);
        out.writeInt16LE(blockAlign);
        out.writeInt16LE(sound.getBitsPerSample());
        self.writeTag(out, self.DATA);
        out.writeInt32LE(data.length);
        out.writeBytes(data, 0, data.length);
        if (padding > 0) {
            out.writeInt8(0);
        }
    }

    private static writeTag(out: PersistenceElement, tag: string): void {
        const bytes = Uint8Array.from(tag, (c) => c.charCodeAt(0) & 0xff);
        out.writeBytes(bytes, 0, bytes.length);
    }

    /**
    The sound of the next length bytes, or null when its samples are not
    linear PCM. Throws IOException when they are not a RIFF file of form
    WAVE, a chunk goes past their end, or they have no `fmt ` or no `data`
    chunk.
    */
    public static importWav(input: PersistenceElement, length: number): PcmSound | null {
        if (length < WavPersistence.RIFF_HEADER_SIZE) {
            throw new IOException("WavPersistence: no RIFF header");
        }
        const label = input.startLabel(WavPersistence.SOUND_TYPE, "wave");
        try {
            return WavPersistence.importFields(input, length);
        } finally {
            input.endLabel(label);
        }
    }

    private static importFields(input: PersistenceElement, length: number): PcmSound | null {
        const self = WavPersistence;
        const riff = input.readFixedSizeAsciiString(4);
        const riffSize = input.readUInt32LE();
        const wave = input.readFixedSizeAsciiString(4);
        if (riff !== self.RIFF || wave !== self.WAVE) {
            throw new IOException("WavPersistence: not a RIFF file of form WAVE");
        }
        const end = Math.max(self.RIFF_HEADER_SIZE, Math.min(length, self.CHUNK_HEADER_SIZE + riffSize));
        let remaining = end - self.RIFF_HEADER_SIZE;
        let format: _WavFormat | null = null;
        let samples: Uint8Array | null = null;
        while (remaining >= self.CHUNK_HEADER_SIZE) {
            const chunkLabel = input.startLabel(self.CHUNK_TYPE, "chunk");
            try {
                const chunkId = input.readFixedSizeAsciiString(4);
                const chunkSize = input.readUInt32LE();
                remaining -= self.CHUNK_HEADER_SIZE;
                if (chunkSize > remaining) {
                    throw new IOException("WavPersistence: the chunk " + chunkId + " goes past the end");
                }
                if (chunkId === self.FORMAT) {
                    format = self.importFormat(input, chunkSize);
                } else if (chunkId === self.DATA) {
                    samples = self.importSamples(input, chunkSize);
                } else {
                    input.skip(chunkSize);
                }
                remaining -= chunkSize;
                if (chunkSize % 2 !== 0 && remaining > 0) {
                    input.skip(1);
                    remaining--;
                }
            } finally {
                input.endLabel(chunkLabel);
            }
        }
        self.skipTheRest(input, length - (end - remaining));
        if (format === null || samples === null) {
            throw new IOException("WavPersistence: no fmt or no data chunk");
        }
        if (format.code !== self.PCM) {
            return null;
        }
        return new PcmSound(format.sampleRate, format.channels, format.bitsPerSample, samples);
    }

    /**
    The fields of a `fmt ` chunk of chunkSize bytes
    */
    private static importFormat(input: PersistenceElement, chunkSize: number): _WavFormat {
        if (chunkSize < WavPersistence.FORMAT_SIZE) {
            throw new IOException("WavPersistence: a fmt chunk of " + chunkSize + " bytes");
        }
        const formatCode = input.readUInt16LE();
        const channels = input.readUInt16LE();
        const sampleRate = input.readUInt32LE();
        const byteRate = input.readUInt32LE();
        const blockAlign = input.readUInt16LE();
        const bitsPerSample = input.readUInt16LE();
        WavPersistence.skipTheRest(input, chunkSize - WavPersistence.FORMAT_SIZE);
        return new _WavFormat(formatCode, channels, sampleRate | 0, byteRate | 0, blockAlign, bitsPerSample);
    }

    private static importSamples(input: PersistenceElement, count: number): Uint8Array {
        const samples = new Uint8Array(count);
        const label = input.startLabel(WavPersistence.BYTES_TYPE, "samples");
        try {
            input.readBytes(samples, 0, count);
        } finally {
            input.endLabel(label);
        }
        return samples;
    }

    private static skipTheRest(input: PersistenceElement, count: number): void {
        if (count > 0) {
            input.skip(count);
        }
    }
}

/**
The fields of a `fmt ` chunk
*/
class _WavFormat {
    public readonly code: number;
    public readonly channels: number;
    public readonly sampleRate: number;
    public readonly byteRate: number;
    public readonly blockAlign: number;
    public readonly bitsPerSample: number;

    public constructor(
        inCode: number,
        inChannels: number,
        inSampleRate: number,
        inByteRate: number,
        inBlockAlign: number,
        inBitsPerSample: number,
    ) {
        this.code = inCode;
        this.channels = inChannels;
        this.sampleRate = inSampleRate;
        this.byteRate = inByteRate;
        this.blockAlign = inBlockAlign;
        this.bitsPerSample = inBitsPerSample;
    }
}
