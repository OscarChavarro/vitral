import type { SoundDevice } from "./SoundDevice.js";
import { SoundMixer } from "./SoundMixer.js";
import type { SoundSource } from "./SoundSource.js";

/**
Port of `vsdk.toolkit.media.sound.VirtualSoundDevice`.

A `SoundDevice` that is not a sound card: what its source gives is heard in a
`SoundMixer`, over its channels and with a volume of its own. It is for what
opens a device and gives it its samples, as `MidiSequencer`, when the card is
already open and has other sounds. The device of a platform is the one of
`JavaSoundDevice` (`awt`).

The mixer has to be open before this device: the sample rate
and the periods are the ones of the mixer, whatever `open` asks for.
*/
export class VirtualSoundDevice implements SoundDevice, SoundSource {
    private readonly mixer: SoundMixer;
    /** The source, or null when the device is closed */
    /// BORROW: source of the caller; must live until `close`; null when closed
    private sourceRef: SoundSource | null = null;
    /** The format of the mixer when the device was opened */
    private sampleRate = 0;
    private framesPerPeriod = 0;
    private volume = SoundMixer.MAX_VOLUME;

    public constructor(inMixer: SoundMixer) {
        this.mixer = inMixer;
    }

    /** The volume of the source, from 0 to SoundMixer.MAX_VOLUME (the default) */
    public setVolume(inVolume: number): void {
        this.volume = inVolume;
    }

    /** False when the mixer is closed or the source is not stereo */
    /// BORROW: `inSourceRef`: source of the caller; must live until `close`
    public open(_rate: number, channels: number, _periodFrames: number, inSourceRef: SoundSource): boolean {
        this.close();
        if (!this.mixer.isOpen() || channels !== SoundMixer.STEREO) {
            return false;
        }
        this.sampleRate = this.mixer.getSampleRate();
        this.framesPerPeriod = this.mixer.getFramesPerPeriod();
        this.sourceRef = inSourceRef;
        this.mixer.addEffect(this);
        return true;
    }

    public close(): void {
        if (this.sourceRef !== null) {
            this.mixer.removeEffect(this);
            this.sourceRef = null;
        }
    }

    public isOpen(): boolean {
        return this.sourceRef !== null;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return SoundMixer.STEREO;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }

    /// BORROW: `samplesRef`: valid during the call
    public fill(samplesRef: Int16Array, frames: number): void {
        if (this.sourceRef === null) {
            SoundMixer.silence(samplesRef, frames * SoundMixer.STEREO);
            return;
        }
        this.sourceRef.fill(samplesRef, frames);
        SoundMixer.scale(samplesRef, frames * SoundMixer.STEREO, this.volume);
    }

    /** As the mixer: it is heard with sounds that start while they are heard */
    public isLive(): boolean {
        return true;
    }
}
