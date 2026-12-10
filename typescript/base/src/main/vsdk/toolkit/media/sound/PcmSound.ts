import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
A digitized sound, as a wave file (WAV) keeps it: linear PCM samples at a
sample rate, in frames of one sample for each channel, one after the other.
The samples of 8 bits are unsigned (128 is the silence), and the wider ones
are signed and little endian.
*/
export class PcmSound {
    private readonly sampleRate: number;
    private readonly channels: number;
    private readonly bitsPerSample: number;
    private readonly data: ArrayList<number>;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    public constructor(inSampleRate: number, inChannels: number, inBitsPerSample: number, inData: ArrayList<number>) {
        this.sampleRate = inSampleRate;
        this.channels = inChannels;
        this.bitsPerSample = inBitsPerSample;
        this.data = new ArrayList<number>(inData);
    }

    /**
    Frames per second
    */
    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getBitsPerSample(): number {
        return this.bitsPerSample;
    }

    public getFrameCount(): number {
        const frameSize = Math.trunc((this.channels * this.bitsPerSample) / 8);
        return frameSize > 0 ? Math.trunc(this.data.size() / frameSize) : 0;
    }

    /**
    The bytes of the samples
    */
    public getData(): ArrayList<number> {
        return this.data;
    }
}
