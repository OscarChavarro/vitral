import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import { FmSynthesizerVoice } from "./FmSynthesizerVoice.js";
import type { FmVoice } from "./FmVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmVoiceWave`.

The waves of an `FmVoice` in some periods of its note, to see what its modulator and its feedback do to its carrier:
the one of the modulator, with its feedback, the one that the carrier would have alone, and the one that is heard
*/
export class FmVoiceWave {
    /// The turns before the ones of the wave, in which the feedback settles
    private static readonly TURNS_BEFORE = 4;

    private readonly modulator: number[];
    private readonly carrier: number[];
    private readonly sound: number[];

    /**
    @param modulatorLoss the decibels of the modulator under its maximum, as FmSynthesizerOperator.getLoss gives them
    @param carrierLoss the ones of the carrier
    @param turns the periods of the note
    */
    public constructor(
        voice: FmVoice,
        modulatorLoss: number,
        carrierLoss: number,
        turns: number,
        samplesPerTurn: number,
    ) {
        this.modulator = new Array<number>(turns * samplesPerTurn).fill(0);
        this.carrier = new Array<number>(turns * samplesPerTurn).fill(0);
        this.sound = new Array<number>(turns * samplesPerTurn).fill(0);
        const first = voice.getModulator();
        const second = voice.getCarrier();
        const modulatorGain = FmSynthesizerOperator.gainOf(modulatorLoss);
        const carrierGain = FmSynthesizerOperator.gainOf(carrierLoss);
        const feedback = FmSynthesizerVoice.feedbackOf(voice);
        const before = FmVoiceWave.TURNS_BEFORE * samplesPerTurn;
        let last = 0.0;
        let lastButOne = 0.0;
        for (let i = 0; i < before + this.sound.length; i++) {
            const turn = i / samplesPerTurn;
            const moved =
                modulatorGain *
                FmSynthesizerOperator.waveOf(
                    first.getWaveform(),
                    turn * first.getFrequencyFactor() + (last + lastButOne) * feedback,
                );
            lastButOne = last;
            last = moved;
            if (i >= before) {
                const phase = turn * second.getFrequencyFactor();
                const alone = carrierGain * FmSynthesizerOperator.waveOf(second.getWaveform(), phase);
                this.modulator[i - before] = moved;
                this.carrier[i - before] = alone;
                this.sound[i - before] = voice.isAdditive()
                    ? moved + alone
                    : carrierGain *
                      FmSynthesizerOperator.waveOf(
                          second.getWaveform(),
                          phase + moved * FmSynthesizerVoice.MODULATION_DEPTH,
                      );
            }
        }
    }

    /**
    The waves with both operators at the top of their envelopes
    */
    public static atTheTop(voice: FmVoice, turns: number, samplesPerTurn: number): FmVoiceWave {
        return new FmVoiceWave(
            voice,
            voice.getModulator().getLevel(),
            voice.getCarrier().getLevel(),
            turns,
            samplesPerTurn,
        );
    }

    public getSampleCount(): number {
        return this.sound.length;
    }

    public getModulator(index: number): number {
        return this.modulator[index]!;
    }

    public getCarrier(index: number): number {
        return this.carrier[index]!;
    }

    /**
    What is heard, from -1 to 1, or from -2 to 2 when both operators are heard
    */
    public getSound(index: number): number {
        return this.sound[index]!;
    }
}
