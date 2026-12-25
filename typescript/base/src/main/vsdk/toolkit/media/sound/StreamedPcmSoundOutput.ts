import type { PcmSound } from "./PcmSound.js";
import { PcmSoundConverter } from "./PcmSoundConverter.js";
import type { PcmSoundOutput } from "./PcmSoundOutput.js";
import type { SoundDevice } from "./SoundDevice.js";
import type { SoundSource } from "./SoundSource.js";

/**
Port of `vsdk.toolkit.media.sound.StreamedPcmSoundOutput`.

Plays one `PcmSound` on a `SoundDevice`: the device is opened near the format
of the sound when it starts, and asks this source for the samples, which are
converted to the real format of the device (`PcmSoundConverter`).

After the sound there is silence, until the device is closed with `stop`: it
is heard whole because it ends PERIODS_OF_SILENCE periods after its last
sample, when the buffers between the device and the speakers have played it.
*/
export class StreamedPcmSoundOutput implements PcmSoundOutput, SoundSource {
    /** The periods of a second: how often the device asks for samples */
    public static readonly PERIODS_PER_SECOND = 50;
    /** The periods given to the device that are not heard yet */
    public static readonly PERIODS_AHEAD = 2;
    /** The periods of silence after the sound, before it ends */
    public static readonly PERIODS_OF_SILENCE = 5;

    private readonly sound: PcmSound;
    private readonly device: SoundDevice;
    private started = false;
    /** Where it started, in frames of the sound */
    private firstFrame = 0.0;
    /** The frames of the device given to it since it started */
    private framesGiven = 0;

    /** The device is of this output, which opens it and closes it */
    public constructor(inSound: PcmSound, inDevice: SoundDevice) {
        this.sound = inSound;
        this.device = inDevice;
    }

    public start(seconds: number): boolean {
        this.stop();
        const rate = this.sound.getSampleRate();
        if (rate <= 0) {
            return false;
        }
        this.firstFrame = seconds * rate;
        this.framesGiven = 0;
        const period = Math.max(1, Math.trunc(rate / StreamedPcmSoundOutput.PERIODS_PER_SECOND));
        this.started = this.device.open(rate, this.sound.getChannels(), period, this);
        return this.started;
    }

    public stop(): void {
        if (this.started) {
            this.started = false;
            this.device.close();
        }
    }

    public isPlaying(): boolean {
        if (!this.started || !this.device.isOpen()) {
            return false;
        }
        const frames = StreamedPcmSoundOutput.PERIODS_OF_SILENCE * this.device.getFramesPerPeriod();
        return this.getPosition() < this.sound.getDuration() + frames / this.device.getSampleRate();
    }

    public getPosition(): number {
        if (!this.started) {
            return 0.0;
        }
        const ahead = StreamedPcmSoundOutput.PERIODS_AHEAD * this.device.getFramesPerPeriod();
        const heard = Math.max(0, this.framesGiven - ahead);
        return this.firstFrame / this.sound.getSampleRate() + heard / this.device.getSampleRate();
    }

    public dispose(): void {
        this.stop();
    }

    /// BORROW: `samplesRef`: valid during the call
    public fill(samplesRef: Int16Array, frames: number): void {
        const channels = this.device.getChannels();
        const step = this.sound.getSampleRate() / this.device.getSampleRate();
        const given = this.framesGiven;
        let at = 0;
        for (let i = 0; i < frames; i++) {
            const frame = this.firstFrame + (given + i) * step;
            for (let channel = 0; channel < channels; channel++) {
                samplesRef[at] = PcmSoundConverter.sampleAt(this.sound, frame, channel, channels);
                at++;
            }
        }
        this.framesGiven += frames;
    }

    public isLive(): boolean {
        return false;
    }
}
