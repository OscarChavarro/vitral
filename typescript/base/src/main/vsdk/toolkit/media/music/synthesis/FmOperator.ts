import type { FmEnvelope } from "./FmEnvelope.js";
import type { FmWaveform } from "./FmWaveform.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmOperator`.

An operator of an `FmVoice`: a wave of a frequency that depends on the one of
the note, under an envelope
*/
export class FmOperator {
    private readonly envelope: FmEnvelope;
    private readonly waveform: FmWaveform;
    private readonly frequencyFactor: number;
    private readonly level: number;
    private readonly levelScaling: number;
    private readonly tremolo: boolean;
    private readonly vibrato: boolean;

    /**
    @param inFrequencyFactor the times of the frequency of the note
    @param inLevel in decibels under the maximum
    @param inLevelScaling the decibels lost in each octave, so that the high notes are softer
    @param inTremolo whether its level trembles
    @param inVibrato whether its pitch does
    */
    public constructor(
        inEnvelope: FmEnvelope,
        inWaveform: FmWaveform,
        inFrequencyFactor: number,
        inLevel: number,
        inLevelScaling: number,
        inTremolo: boolean,
        inVibrato: boolean,
    ) {
        this.envelope = inEnvelope;
        this.waveform = inWaveform;
        this.frequencyFactor = inFrequencyFactor;
        this.level = inLevel;
        this.levelScaling = inLevelScaling;
        this.tremolo = inTremolo;
        this.vibrato = inVibrato;
    }

    public getEnvelope(): FmEnvelope {
        return this.envelope;
    }

    public getWaveform(): FmWaveform {
        return this.waveform;
    }

    public getFrequencyFactor(): number {
        return this.frequencyFactor;
    }

    public getLevel(): number {
        return this.level;
    }

    public getLevelScaling(): number {
        return this.levelScaling;
    }

    public hasTremolo(): boolean {
        return this.tremolo;
    }

    public hasVibrato(): boolean {
        return this.vibrato;
    }
}
