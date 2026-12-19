import { FmEnvelopeStage } from "./FmEnvelopeStage.js";
import type { FmOperator } from "./FmOperator.js";
import { FmWaveform } from "./FmWaveform.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmSynthesizerOperator`.

An operator of a note that plays, with the data of an `FmOperator`: a wave whose
phase another one may move, under an envelope in decibels, with the times of the
chips of the OPL family.

The envelope changes once in each block of samples, and goes smoothly from one
block to the next.
*/
export class FmSynthesizerOperator {
    /// The attenuation that is not heard, in decibels
    public static readonly SILENCE = 96.0;

    /// The seconds from silence to the maximum, and back, with the lowest rate that moves (4 of 63)
    private static readonly ATTACK_SECONDS = 2.826;
    private static readonly DECAY_SECONDS = 39.281;

    /// The rate, of 63, from which the attack takes no time
    private static readonly INSTANT_RATE = 60;

    /// The attack approaches the maximum by this many times e
    private static readonly ATTACK_SHAPE = 6.24;

    /// The attack ends when it is this near to the maximum, in decibels
    private static readonly ATTACK_END = 0.1875;

    /// The depth of the tremolo, in decibels
    private static readonly TREMOLO_DEPTH = 1.0;

    /// The vibrato moves the pitch this part of it
    private static readonly VIBRATO_DEPTH = 0.004;

    /// The frequency from which the level falls with the pitch
    private static readonly SCALING_FREQUENCY = 48.55;

    /// The times that the logarithmic sawtooth would halve in a whole turn
    private static readonly SAWTOOTH_OCTAVES = 32.0;
    private sampleRate: number;
    private stage: FmEnvelopeStage;
    private attenuation: number;

    /// The decibels under the maximum in the block, with the ones of the level and of the pitch
    private loss: number;

    /// The decibels of the level of the operator and of the pitch
    private level: number;
    private scaling: number;
    private sustainLevel: number;
    private stays: boolean;
    private trembles: boolean;
    private vibrates: boolean;
    private multiplier: number;
    private waveform: FmWaveform;
    private attackRate: number;
    private decayRate: number;
    private releaseRate: number;
    private scalesRates: boolean;
    private scale: number;

    /// The rate added by the pitch, of 63
    private rateOffset: number;

    /// The phase, in turns, and what it grows in each sample
    private phase: number;
    private phaseStep: number;

    /// The gain, and what it grows in each sample of the block
    private gain: number;
    private gainStep: number;

    public constructor() {
        this.sampleRate = 1.0;
        this.stage = FmEnvelopeStage.OFF;
        this.attenuation = FmSynthesizerOperator.SILENCE;
        this.loss = FmSynthesizerOperator.SILENCE;
        this.level = 0.0;
        this.scaling = 0.0;
        this.sustainLevel = 0.0;
        this.stays = false;
        this.trembles = false;
        this.vibrates = false;
        this.multiplier = 1.0;
        this.waveform = FmWaveform.SINE;
        this.attackRate = 0;
        this.decayRate = 0;
        this.releaseRate = 0;
        this.scalesRates = false;
        this.scale = 0.0;
        this.rateOffset = 0;
        this.phase = 0.0;
        this.phaseStep = 0.0;
        this.gain = 0.0;
        this.gainStep = 0.0;
    }

    /**
    Starts a note
    */
    public start(operator: FmOperator, inSampleRate: number, frequency: number): void {
        const envelope = operator.getEnvelope();
        this.sampleRate = inSampleRate;
        this.trembles = operator.hasTremolo();
        this.vibrates = operator.hasVibrato();
        this.stays = envelope.isHeld();
        this.scalesRates = envelope.isScaledByPitch();
        this.multiplier = operator.getFrequencyFactor();
        this.attackRate = envelope.getAttackRate();
        this.decayRate = envelope.getDecayRate();
        this.sustainLevel = envelope.getSustainLevel();
        this.releaseRate = envelope.getReleaseRate();
        this.waveform = operator.getWaveform();
        this.scale = operator.getLevelScaling();
        this.setLevel(operator.getLevel());
        this.setFrequency(frequency);
        this.phase = 0.0;
        this.gain = 0.0;
        this.attenuation = FmSynthesizerOperator.SILENCE;
        this.loss = FmSynthesizerOperator.SILENCE;
        this.stage = FmEnvelopeStage.ATTACK;
    }

    /**
    The decibels under the maximum, without the ones of the envelope
    */
    public setLevel(decibels: number): void {
        this.level = decibels;
    }

    public getLevel(): number {
        return this.level;
    }

    /**
    The frequency of the voice, before the multiplier
    */
    public setFrequency(frequency: number): void {
        this.phaseStep = (frequency * this.multiplier) / this.sampleRate;
        const octaves = Math.max(0.0, Math.log(frequency / FmSynthesizerOperator.SCALING_FREQUENCY) / Math.log(2.0));
        this.scaling = this.scale * octaves;
        // The chip adds two rates of 63 for each octave, or one for each two octaves
        const octave = Math.trunc(Math.floor(Math.min(7.0, octaves)));
        this.rateOffset = this.scalesRates ? 2 * octave + 1 : octave >> 1;
    }

    /**
    The key is released
    */
    public release(): void {
        if (this.stage !== FmEnvelopeStage.OFF) {
            this.stage = FmEnvelopeStage.RELEASE;
        }
    }

    public isOff(): boolean {
        return this.stage === FmEnvelopeStage.OFF;
    }

    /**
    The envelope and the gain of the next block of samples
    @param tremolo from 0 to 1, the moment of the tremolo of all the voices
    */
    public startBlock(samples: number, tremolo: number): void {
        this.advanceEnvelope(samples / this.sampleRate);
        const decibels =
            this.attenuation +
            this.level +
            this.scaling +
            (this.trembles ? tremolo * FmSynthesizerOperator.TREMOLO_DEPTH : 0.0);
        const silent = this.stage === FmEnvelopeStage.OFF || decibels >= FmSynthesizerOperator.SILENCE;
        this.loss = silent ? FmSynthesizerOperator.SILENCE : decibels;
        this.gainStep = (FmSynthesizerOperator.gainOf(this.loss) - this.gain) / samples;
    }

    /**
    The decibels under the maximum of the last block that was started, up to SILENCE
    */
    public getLoss(): number {
        return this.loss;
    }

    /**
    The part of the maximum that some decibels under it leave
    */
    public static gainOf(decibels: number): number {
        return decibels >= FmSynthesizerOperator.SILENCE ? 0.0 : Math.pow(10.0, -decibels / 20.0);
    }

    private advanceEnvelope(seconds: number): void {
        switch (this.stage) {
            case FmEnvelopeStage.ATTACK:
                this.advanceAttack(seconds);
                break;
            case FmEnvelopeStage.DECAY:
                this.attenuation +=
                    FmSynthesizerOperator.SILENCE *
                    this.speedOf(this.decayRate, FmSynthesizerOperator.DECAY_SECONDS) *
                    seconds;
                if (this.attenuation >= this.sustainLevel) {
                    this.attenuation = this.sustainLevel;
                    this.stage = FmEnvelopeStage.SUSTAIN;
                }
                break;
            case FmEnvelopeStage.SUSTAIN:
                if (this.stays) {
                    break;
                }
                this.fade(seconds);
                break;
            case FmEnvelopeStage.RELEASE:
                this.fade(seconds);
                break;
            default:
                break;
        }
    }

    private advanceAttack(seconds: number): void {
        if (this.effectiveRate(this.attackRate) >= FmSynthesizerOperator.INSTANT_RATE) {
            this.attenuation = 0.0;
        } else {
            this.attenuation *= Math.exp(
                -FmSynthesizerOperator.ATTACK_SHAPE *
                    this.speedOf(this.attackRate, FmSynthesizerOperator.ATTACK_SECONDS) *
                    seconds,
            );
        }
        if (this.attenuation < FmSynthesizerOperator.ATTACK_END) {
            this.attenuation = 0.0;
            this.stage = FmEnvelopeStage.DECAY;
        }
    }

    private fade(seconds: number): void {
        this.attenuation +=
            FmSynthesizerOperator.SILENCE *
            this.speedOf(this.releaseRate, FmSynthesizerOperator.DECAY_SECONDS) *
            seconds;
        if (this.attenuation >= FmSynthesizerOperator.SILENCE) {
            this.attenuation = FmSynthesizerOperator.SILENCE;
            this.stage = FmEnvelopeStage.OFF;
        }
    }

    private effectiveRate(rate: number): number {
        return Math.min(63, 4 * rate + this.rateOffset);
    }

    /**
    The part of the whole way that a rate goes in a second: twice for each four
    rates; nothing for the rate 0
    */
    private speedOf(rate: number, secondsOfTheLowest: number): number {
        return rate === 0 ? 0.0 : Math.pow(2.0, (this.effectiveRate(rate) - 4) / 4.0) / secondsOfTheLowest;
    }

    /**
    The next sample, from -1 to 1
    @param modulation what another wave adds to the phase, in turns
    @param vibrato from -1 to 1, the moment of the vibrato of all the voices
    */
    public nextSample(modulation: number, vibrato: number): number {
        const turns = this.phase + modulation;
        const sample = FmSynthesizerOperator.waveOf(this.waveform, turns) * this.gain;
        this.phase += this.vibrates
            ? this.phaseStep * (1.0 + vibrato * FmSynthesizerOperator.VIBRATO_DEPTH)
            : this.phaseStep;
        if (this.phase >= 1.0) {
            this.phase -= Math.floor(this.phase);
        }
        this.gain += this.gainStep;
        return sample;
    }

    /**
    A wave at a moment, from -1 to 1
    @param turns the periods from its start
    */
    public static waveOf(waveform: FmWaveform, turns: number): number {
        const turn = turns - Math.floor(turns);
        const sine = Math.sin(2.0 * Math.PI * turn);
        switch (waveform) {
            case FmWaveform.HALF_SINE:
                return Math.max(0.0, sine);
            case FmWaveform.ABSOLUTE_SINE:
                return Math.abs(sine);
            case FmWaveform.QUARTER_SINE:
                return turn < 0.25 || (turn >= 0.5 && turn < 0.75) ? Math.abs(sine) : 0.0;
            case FmWaveform.DOUBLE_SINE:
                return turn < 0.5 ? Math.sin(4.0 * Math.PI * turn) : 0.0;
            case FmWaveform.DOUBLE_ABSOLUTE_SINE:
                return turn < 0.5 ? Math.abs(Math.sin(4.0 * Math.PI * turn)) : 0.0;
            case FmWaveform.SQUARE:
                return turn < 0.5 ? 1.0 : -1.0;
            case FmWaveform.LOGARITHMIC_SAWTOOTH:
                return turn < 0.5
                    ? Math.pow(2.0, -FmSynthesizerOperator.SAWTOOTH_OCTAVES * turn)
                    : -Math.pow(2.0, -FmSynthesizerOperator.SAWTOOTH_OCTAVES * (1.0 - turn));
            default:
                return sine;
        }
    }
}
