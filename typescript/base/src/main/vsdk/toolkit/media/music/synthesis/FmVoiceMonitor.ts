import type { FmInstrument } from "./FmInstrument.js";
import { FmSynthesizer } from "./FmSynthesizer.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmVoiceMonitor`.

Follows the envelopes of the two operators of a voice in a note, without its sound, so that a view shows them while a
synthesizer plays the note in another thread
*/
export class FmVoiceMonitor {
    private static readonly STEPS_PER_SECOND = 1000;
    private static readonly LONGEST_ADVANCE = 0.25;

    private readonly modulator: FmSynthesizerOperator;
    private readonly carrier: FmSynthesizerOperator;
    private additive: boolean;
    private active: boolean;
    private released: boolean;
    /// The seconds since the key was pressed, and since it was released
    private pressedSeconds: number;
    private releasedSeconds: number;

    public constructor() {
        this.modulator = new FmSynthesizerOperator();
        this.carrier = new FmSynthesizerOperator();
        this.additive = false;
        this.active = false;
        this.released = false;
        this.pressedSeconds = 0.0;
        this.releasedSeconds = 0.0;
    }

    /**
    @param voice 0 for the first voice and 1 for the second one
    */
    public start(instrument: FmInstrument, voice: number, key: number): void {
        const data = instrument.getVoice(voice);
        const frequency = FmSynthesizer.frequencyOf(FmSynthesizer.pitchOf(instrument, voice, key));
        this.modulator.start(data.getModulator(), FmVoiceMonitor.STEPS_PER_SECOND, frequency);
        this.carrier.start(data.getCarrier(), FmVoiceMonitor.STEPS_PER_SECOND, frequency);
        this.additive = data.isAdditive();
        this.active = true;
        this.released = false;
        this.pressedSeconds = 0.0;
        this.releasedSeconds = 0.0;
    }

    public release(): void {
        this.released = true;
        this.modulator.release();
        this.carrier.release();
    }

    public stop(): void {
        this.active = false;
    }

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    public advance(seconds: number): void {
        const advanced = Math.min(seconds, FmVoiceMonitor.LONGEST_ADVANCE);
        const steps = Math.round(advanced * FmVoiceMonitor.STEPS_PER_SECOND);
        for (let i = 0; this.active && i < steps; i++) {
            this.modulator.startBlock(1, 0.0);
            this.carrier.startBlock(1, 0.0);
            this.active = !this.carrier.isOff() || (this.additive && !this.modulator.isOff());
        }
        if (this.released) {
            this.releasedSeconds += advanced;
        } else {
            this.pressedSeconds += advanced;
        }
    }

    /**
    Whether the note is heard still
    */
    public isActive(): boolean {
        return this.active;
    }

    public isReleased(): boolean {
        return this.released;
    }

    public getPressedSeconds(): number {
        return this.pressedSeconds;
    }

    public getReleasedSeconds(): number {
        return this.releasedSeconds;
    }

    /**
    The decibels of the modulator under the maximum, up to FmSynthesizerOperator.SILENCE
    */
    public getModulatorLoss(): number {
        return this.modulator.getLoss();
    }

    public getCarrierLoss(): number {
        return this.carrier.getLoss();
    }
}
