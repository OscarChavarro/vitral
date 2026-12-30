import { AudioCompressed, IOException, PcmSound, type AudioDecoder } from "@vitral/base";

/**
The `AudioDecoder` of the browsers, with `decodeAudioData` of the Web Audio API: MP3, and Ogg Vorbis in most of them.
`decode` also takes other files that the browser knows, such as FLAC, or a wave file with samples of floating point,
although `AudioCompressed` has no name for their formats.

The samples are of 16 bits. The browser gives them at the sample rate that it is asked for, and not at the one of the
file: it converts the sounds that have another one.
*/
export class WebAudioDecoder implements AudioDecoder {
    public static readonly DEFAULT_SAMPLE_RATE = 44100;
    private static readonly LARGEST_SAMPLE = 32767;

    /**
    @param sampleRate the sample rate of the sounds that it gives
    */
    public constructor(private readonly sampleRate: number = WebAudioDecoder.DEFAULT_SAMPLE_RATE) {}

    public accepts(compressionFormat: number): boolean {
        return (
            compressionFormat === AudioCompressed.COMPRESSION_MP3 ||
            compressionFormat === AudioCompressed.COMPRESSION_OGG_VORBIS
        );
    }

    public async decode(audio: AudioCompressed): Promise<PcmSound> {
        const context = new OfflineAudioContext(1, 1, this.sampleRate);
        let decoded: AudioBuffer;
        try {
            // The context takes the bytes out of their array, so it gets a copy
            decoded = await context.decodeAudioData(Uint8Array.from(audio.getData()).buffer);
        } catch (error) {
            throw new IOException(
                "WebAudioDecoder: the browser can not decode the sound: " +
                    (error instanceof Error ? error.message : String(error)),
            );
        }
        const channels = decoded.numberOfChannels;
        const samples = new Int16Array(channels * decoded.length);
        for (let channel = 0; channel < channels; channel++) {
            const values = decoded.getChannelData(channel);
            for (let i = 0; i < values.length; i++) {
                const value = Math.max(-1.0, Math.min(1.0, values[i]!));
                samples[channels * i + channel] = Math.round(WebAudioDecoder.LARGEST_SAMPLE * value);
            }
        }
        return PcmSound.ofSamples(decoded.sampleRate, channels, samples);
    }
}
