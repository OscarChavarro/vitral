import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import type { ArrayList } from "../../../../java/util/ArrayList.js";
import { Entity } from "../../common/Entity.js";
import { Audio } from "./Audio.js";

/**
Port of `vsdk.toolkit.media.sound.PcmSound`.

A digitized sound in memory, the uncompressed `Audio`, as a wave file (WAV)
keeps it: linear PCM samples at a sample rate, in frames of one sample for
each channel, one after the other. The samples of 8 bits are unsigned (128
is the silence), and the wider ones (16, 24 and 32 bits) are signed and
little endian.

The bytes are as the devices and the files take them (`getData`). Whoever
needs numbers takes the samples from -1 to 1 (`getSample`,
`getChannelSamples`), which do not depend on the bits of a sample. A sound
of several tracks is made of mono ones with `ofChannels`, and
`extractChannel` gives one of them back.
*/
export class PcmSound extends Audio {
    private readonly sampleRate: number;
    private readonly channels: number;
    private readonly bitsPerSample: number;
    private readonly data: Uint8Array;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes.
    The sound keeps the array, without a copy.
    */
    public constructor(inSampleRate: number, inChannels: number, inBitsPerSample: number, inData: Uint8Array) {
        super();
        this.sampleRate = inSampleRate;
        this.channels = inChannels;
        this.bitsPerSample = inBitsPerSample;
        this.data = inData;
    }

    /**
    The sound whose channels are the ones of some sounds, in their order: two
    mono sounds give a stereo one. They have the same sample rate and the same
    bits per sample, or an IllegalArgumentException is thrown; the shorter
    ones are followed by silence.
    */
    /// OWN (return): new object; the caller owns it
    public static ofChannels(tracks: ArrayList<PcmSound>): PcmSound {
        if (tracks.isEmpty()) {
            throw new IllegalArgumentException("PcmSound: no tracks");
        }
        const rate = tracks.get(0).getSampleRate();
        const bits = tracks.get(0).getBitsPerSample();
        let count = 0;
        let frames = 0;
        /// BORROW: element of `tracks`; valid in this function
        for (const trackRef of tracks) {
            if (trackRef.getSampleRate() !== rate || trackRef.getBitsPerSample() !== bits) {
                throw new IllegalArgumentException("PcmSound: the tracks have different formats");
            }
            count += trackRef.getChannels();
            frames = Math.max(frames, trackRef.getFrameCount());
        }
        const width = Math.trunc(bits / 8);
        const bytes = new Uint8Array(frames * count * width);
        let at = 0;
        for (let i = 0; i < frames; i++) {
            /// BORROW: element of `tracks`; valid in this function
            for (const trackRef of tracks) {
                const size = trackRef.getFrameSize();
                for (let j = 0; j < size; j++) {
                    bytes[at] = i < trackRef.getFrameCount() ? trackRef.data[i * size + j]! : PcmSound.silenceOf(bits);
                    at++;
                }
            }
        }
        return new PcmSound(rate, count, bits, bytes);
    }

    /** A sound of 16 bits made of its samples, one for each channel in each frame */
    /// OWN (return): new object; the caller owns it
    public static ofSamples(sampleRate: number, channels: number, samples: Int16Array): PcmSound {
        const bytes = new Uint8Array(2 * samples.length);
        for (let i = 0; i < samples.length; i++) {
            bytes[2 * i] = samples[i]! & 0xff;
            bytes[2 * i + 1] = (samples[i]! >> 8) & 0xff;
        }
        return new PcmSound(sampleRate, channels, 16, bytes);
    }

    private static silenceOf(bits: number): number {
        return bits <= 8 ? 128 : 0;
    }

    /** One channel, from 0, as a mono sound */
    /// OWN (return): new object; the caller owns it
    public extractChannel(channel: number): PcmSound {
        const width = Math.trunc(this.bitsPerSample / 8);
        const frames = this.getFrameCount();
        const bytes = new Uint8Array(frames * width);
        for (let i = 0; i < frames; i++) {
            const from = i * this.getFrameSize() + channel * width;
            bytes.set(this.data.subarray(from, from + width), i * width);
        }
        return new PcmSound(this.sampleRate, 1, this.bitsPerSample, bytes);
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getBitsPerSample(): number {
        return this.bitsPerSample;
    }

    /** The bytes of a frame */
    public getFrameSize(): number {
        return Math.trunc((this.channels * this.bitsPerSample) / 8);
    }

    public getFrameCount(): number {
        const frameSize = this.getFrameSize();
        return frameSize > 0 ? Math.trunc(this.data.length / frameSize) : 0;
    }

    /** The bytes of the samples, the array of the sound itself */
    public getData(): Uint8Array {
        return this.data;
    }

    public override getSizeInBytes(): number {
        return this.data.length + 3 * Entity.INT_SIZE_IN_BYTES + Entity.POINTER_SIZE_IN_BYTES;
    }

    /** A sample, from -1 to 1: its value over half the range of its bits */
    public getSample(frame: number, channel: number): number {
        const width = Math.trunc(this.bitsPerSample / 8);
        const at = frame * this.getFrameSize() + channel * width;
        if (width === 1) {
            return (this.data[at]! - 128) / 128.0;
        }
        const highest = this.data[at + width - 1]!;
        let value = highest < 128 ? highest : highest - 256;
        for (let i = width - 2; i >= 0; i--) {
            value = value * 256 + this.data[at + i]!;
        }
        let halfRange = 128.0;
        for (let i = 1; i < width; i++) {
            halfRange *= 256.0;
        }
        return value / halfRange;
    }

    /** The samples of one channel, from -1 to 1 */
    public getChannelSamples(channel: number): Float32Array<ArrayBuffer> {
        const samples = new Float32Array(this.getFrameCount());
        for (let i = 0; i < samples.length; i++) {
            samples[i] = this.getSample(i, channel);
        }
        return samples;
    }

    /** The format in words: `11025 Hz, 8 bits, mono` */
    public describeFormat(): string {
        return this.sampleRate + " Hz, " + this.bitsPerSample + " bits, " + Audio.nameOfChannels(this.channels);
    }
}
