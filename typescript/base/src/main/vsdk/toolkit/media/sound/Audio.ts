import { MediaEntity } from "../MediaEntity.js";

/**
Port of `vsdk.toolkit.media.sound.Audio`.

What every digitized sound of the toolkit has, as `Image` is for the images: a sample rate, a number of channels
and a length in frames, a frame being one sample of each channel. The channels are the tracks of the sound: one
for a mono sound, two for a stereo one (left and right), and as many as needed for the sounds of several tracks.

- `PcmSound` is the uncompressed one: the samples are in memory, as a wave file keeps them, and can be played.
- `AudioCompressed` keeps the bytes of a compressed format (Ogg Vorbis, MP3), without access to its samples: an
  `AudioDecoder` turns it into a `PcmSound`.
*/
export abstract class Audio extends MediaEntity {
    /** Frames per second */
    public abstract getSampleRate(): number;

    public abstract getChannels(): number;

    public abstract getFrameCount(): number;

    /** The length in seconds, 0 when the sample rate is not known */
    public getDuration(): number {
        return this.getSampleRate() > 0 ? this.getFrameCount() / this.getSampleRate() : 0.0;
    }

    /** The channels in words: mono, stereo or their number */
    public static nameOfChannels(channels: number): string {
        switch (channels) {
            case 1:
                return "mono";
            case 2:
                return "stereo";
            default:
                return channels + " channels";
        }
    }
}
