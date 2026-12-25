import type { SoundSource } from "./SoundSource.js";

/**
Port of `vsdk.toolkit.media.sound.SoundDevice`.

The sound card of a platform, open with a format of its own, which asks a
`SoundSource` for the samples while they are heard, in a thread of the
device. Each adapter gives one: `JavaSoundDevice` (`awt`), and in C++
`AlsaSoundDevice` (`alsa`) and `CoreAudioSoundDevice` (`coreaudio`).
*/
export interface SoundDevice {
    /**
    Opens the device near a format, in periods of some frames, and starts to
    ask the source. False when there is no device or it does not take the
    format. The real format is the one of `getSampleRate`, `getChannels` and
    `getFramesPerPeriod`, known before the source is asked the first time.
    */
    /// BORROW: `sourceRef`: source of the caller; must live until `close`
    open(sampleRate: number, channels: number, framesPerPeriod: number, sourceRef: SoundSource): boolean;

    /** Stops asking the source and closes the device. When it returns, the source is not being asked. */
    close(): void;

    /** Whether it asks the source: false also when the device failed after it was open, until it is closed */
    isOpen(): boolean;

    getSampleRate(): number;

    getChannels(): number;

    getFramesPerPeriod(): number;
}
