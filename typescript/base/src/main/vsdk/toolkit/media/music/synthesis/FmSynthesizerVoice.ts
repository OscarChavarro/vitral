import { FmSynthesizer } from "./FmSynthesizer.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import { FmVoice } from "./FmVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmSynthesizerVoice`.

A note of `FmSynthesizer`, played with one of the voices of its instrument
*/
export class FmSynthesizerVoice {
    /// The turns that a modulator at its maximum moves the phase of its carrier
    public static readonly MODULATION_DEPTH = 4.0;
    private readonly modulator: FmSynthesizerOperator;
    private readonly carrier: FmSynthesizerOperator;
    private active: boolean;
    private released: boolean;
    private channel: number;
    private key: number;
    private velocity: number;

    /// The semitones from the key to what sounds, without the bend
    private pitch: number;
    private feedback: number;

    /// Whether both operators are heard
    private added: boolean;
    private modulatorLevel: number;
    private carrierLevel: number;
    private last: number;
    private lastButOne: number;

    /// The order in which the notes started
    private order: number;

    public constructor() {
        this.modulator = new FmSynthesizerOperator();
        this.carrier = new FmSynthesizerOperator();
        this.active = false;
        this.released = false;
        this.channel = 0;
        this.key = 0;
        this.velocity = 0;
        this.pitch = 0.0;
        this.feedback = 0.0;
        this.added = false;
        this.modulatorLevel = 0.0;
        this.carrierLevel = 0.0;
        this.last = 0.0;
        this.lastButOne = 0.0;
        this.order = 0;
    }

    /**
    Starts a note
    @param inPitch the key that sounds, with the part of a semitone of the tuning of the voice
    @param bend the semitones of the pitch bend of the channel
    */
    public start(
        data: FmVoice,
        inChannel: number,
        inKey: number,
        inVelocity: number,
        inPitch: number,
        bend: number,
        sampleRate: number,
        inOrder: number,
    ): void {
        this.active = true;
        this.released = false;
        this.channel = inChannel;
        this.key = inKey;
        this.velocity = inVelocity;
        this.pitch = inPitch;
        this.order = inOrder;
        this.added = data.isAdditive();
        // The strongest feedback moves the phase as much as the sum of the last two samples of the modulator
        this.feedback = data.getFeedback() === 0 ? 0.0 : Math.pow(2.0, data.getFeedback() - FmVoice.LAST_FEEDBACK);
        this.last = 0.0;
        this.lastButOne = 0.0;
        const frequency = FmSynthesizer.frequencyOf(this.pitch + bend);
        this.modulator.start(data.getModulator(), sampleRate, frequency);
        this.carrier.start(data.getCarrier(), sampleRate, frequency);
        this.modulatorLevel = this.modulator.getLevel();
        this.carrierLevel = this.carrier.getLevel();
    }

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
    */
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

    public release(): void {
        this.released = true;
        this.modulator.release();
        this.carrier.release();
    }

    public silence(): void {
        this.active = false;
    }

    public isActive(): boolean {
        return this.active;
    }

    public isReleased(): boolean {
        return this.released;
    }

    public getChannel(): number {
        return this.channel;
    }

    public getKey(): number {
        return this.key;
    }

    public getVelocity(): number {
        return this.velocity;
    }

    public getOrder(): number {
        return this.order;
    }

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    public addTo(
        leftSide: Float64Array,
        rightSide: Float64Array,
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
            leftSide[i]! += sample * left;
            rightSide[i]! += sample * right;
        }
        if (this.carrier.isOff() && (!this.added || this.modulator.isOff())) {
            this.active = false;
        }
    }
}
