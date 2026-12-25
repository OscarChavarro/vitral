import type { MidiEvent } from "./MidiEvent.js";
import type { MidiLiveEngine } from "./MidiLiveEngine.js";
import type { MidiSynthesizer } from "./MidiSynthesizer.js";
import type { SoundDevice } from "../sound/SoundDevice.js";
import type { SoundSource } from "../sound/SoundSource.js";

/**
Port of `vsdk.toolkit.media.music.MidiLiveSynthesizer`.

The `MidiLiveEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens with the first message and asks it for
the samples in its thread
*/
export class MidiLiveSynthesizer implements MidiLiveEngine, SoundSource {
    public static readonly SAMPLE_RATE = 44100;
    public static readonly STEREO = 2;
    /// The periods of a second: the shorter they are, the sooner a note is heard
    public static readonly PERIODS_PER_SECOND = 100;
    /// The frames of the wave that are kept
    public static readonly WAVE_FRAMES = 8192;

    private readonly synthesizer: MidiSynthesizer;
    private readonly device: SoundDevice;
    /// The last samples, around `nextFrame`, where the next one goes
    private readonly wave: number[];
    private nextFrame: number;
    private sampleRate: number;
    private playing: boolean;

    /**
    The device is of this engine, which opens it and closes it
    */
    public constructor(inSynthesizer: MidiSynthesizer, inDevice: SoundDevice) {
        this.synthesizer = inSynthesizer;
        this.device = inDevice;
        this.wave = new Array<number>(MidiLiveSynthesizer.WAVE_FRAMES).fill(0);
        this.nextFrame = 0;
        this.sampleRate = MidiLiveSynthesizer.SAMPLE_RATE;
        this.playing = false;
    }

    public processEvent(event: MidiEvent): void {
        if (!this.playing || !this.device.isOpen()) {
            this.open();
        }
        this.give(event);
    }

    private give(event: MidiEvent): void {
        this.synthesizer.processEvent(event);
    }

    private open(): void {
        this.synthesizer.reset(MidiLiveSynthesizer.SAMPLE_RATE);
        this.sampleRate = MidiLiveSynthesizer.SAMPLE_RATE;
        this.playing = this.device.open(
            MidiLiveSynthesizer.SAMPLE_RATE,
            MidiLiveSynthesizer.STEREO,
            MidiLiveSynthesizer.SAMPLE_RATE / MidiLiveSynthesizer.PERIODS_PER_SECOND,
            this,
        );
        // The rate of the device is known only after it is open
        if (this.playing && this.device.getSampleRate() !== MidiLiveSynthesizer.SAMPLE_RATE) {
            this.changeRate(this.device.getSampleRate());
        }
    }

    private changeRate(rate: number): void {
        this.sampleRate = rate;
        this.synthesizer.reset(rate);
    }

    public stop(): void {
        if (this.playing) {
            this.playing = false;
            this.device.close();
            this.synthesizer.reset(MidiLiveSynthesizer.SAMPLE_RATE);
            for (let i = 0; i < MidiLiveSynthesizer.WAVE_FRAMES; i++) {
                this.wave[i] = 0.0;
            }
        }
    }

    /// BORROW: `samplesRef`: valid during the call
    public fill(samplesRef: Int16Array, frames: number): void {
        this.synthesizer.render(samplesRef, 0, frames);
        for (let i = 0; i < frames; i++) {
            this.wave[this.nextFrame] = (samplesRef[2 * i]! + samplesRef[2 * i + 1]!) / 65536.0;
            this.nextFrame = (this.nextFrame + 1) % MidiLiveSynthesizer.WAVE_FRAMES;
        }
    }

    public isLive(): boolean {
        return true;
    }

    /// BORROW: `samplesRef`: valid during the call
    public readWave(samplesRef: number[]): void {
        for (let i = 0; i < samplesRef.length; i++) {
            const age = samplesRef.length - i;
            samplesRef[i] =
                age > MidiLiveSynthesizer.WAVE_FRAMES
                    ? 0.0
                    : this.wave[
                          (this.nextFrame + MidiLiveSynthesizer.WAVE_FRAMES - age) % MidiLiveSynthesizer.WAVE_FRAMES
                      ]!;
        }
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }
}
