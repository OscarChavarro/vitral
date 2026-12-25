import { PcmSound } from "./PcmSound.js";

/**
Port of `vsdk.toolkit.media.sound.PcmSoundConverter`.

Converts a `PcmSound` to the format that a `SoundDevice` or a `SoundMixer`
takes: 16 bits, and the sample rate and the channels of the device.

- The bits: a sample of 8 or 16 bits is exact.
- The sample rate: each sample is interpolated between the two nearest ones
  of the sound.
- The channels: a mono sound goes to every channel, a mono device has the
  mean of the channels of the sound, and otherwise each channel goes to its
  own, the ones that the sound does not have being silent.
*/
export class PcmSoundConverter {
    private static readonly SAMPLE_RANGE = 32768.0;

    private constructor() {}

    /**
    The sample of 16 bits of a channel of a device with some channels, at a
    frame of the sound that may be between two of them; 0 after the end
    */
    public static sampleAt(sound: PcmSound, frame: number, channel: number, deviceChannels: number): number {
        const count = sound.getFrameCount();
        const before = Math.floor(frame);
        if (before >= count) {
            return 0;
        }
        const part = frame - before;
        let value = PcmSoundConverter.channelSample(sound, before, channel, deviceChannels);
        if (part > 0.0 && before + 1 < count) {
            value += part * (PcmSoundConverter.channelSample(sound, before + 1, channel, deviceChannels) - value);
        }
        const range = PcmSoundConverter.SAMPLE_RANGE;
        return Math.max(-range, Math.min(range - 1.0, Math.floor(value * range + 0.5)));
    }

    private static channelSample(sound: PcmSound, frame: number, channel: number, deviceChannels: number): number {
        const channels = sound.getChannels();
        if (channels === 1) {
            return sound.getSample(frame, 0);
        }
        if (deviceChannels === 1) {
            let sum = 0.0;
            for (let i = 0; i < channels; i++) {
                sum += sound.getSample(frame, i);
            }
            return sum / channels;
        }
        return channel < channels ? sound.getSample(frame, channel) : 0.0;
    }

    /** The whole sound in another format, of 16 bits; without samples when a sample rate is not positive */
    /// OWN (return): new object; the caller owns it
    public static convert(sound: PcmSound, sampleRate: number, channels: number): PcmSound {
        if (sound.getSampleRate() <= 0 || sampleRate <= 0) {
            return PcmSound.ofSamples(sampleRate, channels, new Int16Array(0));
        }
        const frames = Math.floor((sound.getFrameCount() * sampleRate) / sound.getSampleRate());
        const step = sound.getSampleRate() / sampleRate;
        const samples = new Int16Array(frames * channels);
        let at = 0;
        for (let i = 0; i < frames; i++) {
            for (let channel = 0; channel < channels; channel++) {
                samples[at] = PcmSoundConverter.sampleAt(sound, i * step, channel, channels);
                at++;
            }
        }
        return PcmSound.ofSamples(sampleRate, channels, samples);
    }
}
