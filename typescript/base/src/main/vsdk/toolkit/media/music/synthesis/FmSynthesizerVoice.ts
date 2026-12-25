import { FmPlayedVoice } from "./FmPlayedVoice.js";
import { FmSynthesizer } from "./FmSynthesizer.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import { FmVoice } from "./FmVoice.js";
import { GeneralMidi } from "../GeneralMidi.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmSynthesizerVoice`.

A note of `FmSynthesizer`, played with one of the voices of its instrument
*/
export class FmSynthesizerVoice extends FmPlayedVoice {
    /// The turns that a modulator at its maximum moves the phase of its carrier
    public static readonly MODULATION_DEPTH = 4.0;

    private readonly modulator: FmSynthesizerOperator;
    private readonly carrier: FmSynthesizerOperator;
    private active: boolean;
    private sampleRate: number;
    private pan: number;
    private audible: boolean;
    /// The semitones from the key to what sounds, without the bend
    private pitch: number;
    private feedback: number;
    /// Whether both operators are heard
    private added: boolean;
    private modulatorLevel: number;
    private carrierLevel: number;
    private last: number;
    private lastButOne: number;

    public constructor() {
        super();
        this.modulator = new FmSynthesizerOperator();
        this.carrier = new FmSynthesizerOperator();
        this.active = false;
        this.sampleRate = 1.0;
        this.pan = GeneralMidi.CENTERED_PAN;
        this.audible = true;
        this.pitch = 0.0;
        this.feedback = 0.0;
        this.added = false;
        this.modulatorLevel = 0.0;
        this.carrierLevel = 0.0;
        this.last = 0.0;
        this.lastButOne = 0.0;
    }

    /**
    The part of the sum of the last two samples of the modulator that moves its own phase, in turns: all of it with
    the strongest feedback
    */
    public static feedbackOf(data: FmVoice): number {
        return data.getFeedback() === 0 ? 0.0 : Math.pow(2.0, data.getFeedback() - FmVoice.LAST_FEEDBACK);
    }

    public setSampleRate(inSampleRate: number): void {
        this.sampleRate = inSampleRate;
    }

    public start(data: FmVoice, inPitch: number, bend: number): void {
        this.active = true;
        this.pitch = inPitch;
        this.added = data.isAdditive();
        this.feedback = FmSynthesizerVoice.feedbackOf(data);
        this.last = 0.0;
        this.lastButOne = 0.0;
        const frequency = FmSynthesizer.frequencyOf(this.pitch + bend);
        this.modulator.start(data.getModulator(), this.sampleRate, frequency);
        this.carrier.start(data.getCarrier(), this.sampleRate, frequency);
        this.modulatorLevel = this.modulator.getLevel();
        this.carrierLevel = this.carrier.getLevel();
    }

    public setLoss(decibels: number): void {
        this.carrier.setLevel(this.carrierLevel + decibels);
        if (this.added) {
            this.modulator.setLevel(Math.max(this.modulatorLevel, decibels));
        }
    }

    public setBend(bend: number): void {
        const frequency = FmSynthesizer.frequencyOf(this.pitch + bend);
        this.modulator.setFrequency(frequency);
        this.carrier.setFrequency(frequency);
    }

    public override releaseSound(): void {
        this.modulator.release();
        this.carrier.release();
    }

    public silence(): void {
        this.active = false;
    }

    public setPlace(inPan: number, inAudible: boolean): void {
        this.pan = inPan;
        this.audible = inAudible;
    }

    public isActive(): boolean {
        return this.active;
    }

    public getPan(): number {
        return this.pan;
    }

    public isAudible(): boolean {
        return this.audible;
    }

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    /// BORROW: `leftSideRef`, `rightSideRef`: valid during the call
    public addTo(
        leftSideRef: number[],
        rightSideRef: number[],
        samples: number,
        left: number,
        right: number,
        tremolo: number,
        vibrato: number,
    ): void {
        this.modulator.startBlock(samples, tremolo);
        this.carrier.startBlock(samples, tremolo);
        for (let i = 0; i < samples; i++) {
            const moved = this.modulator.nextSample((this.last + this.lastButOne) * this.feedback, vibrato);
            this.lastButOne = this.last;
            this.last = moved;
            const sample = this.added
                ? moved + this.carrier.nextSample(0.0, vibrato)
                : this.carrier.nextSample(moved * FmSynthesizerVoice.MODULATION_DEPTH, vibrato);
            leftSideRef[i]! += sample * left;
            rightSideRef[i]! += sample * right;
        }
        if (this.carrier.isOff() && (!this.added || this.modulator.isOff())) {
            this.active = false;
        }
    }
}
