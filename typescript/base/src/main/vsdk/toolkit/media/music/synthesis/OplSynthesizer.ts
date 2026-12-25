import type { FmInstrumentBank } from "./FmInstrumentBank.js";
import { FmNotes } from "./FmNotes.js";
import type { MidiEvent } from "../MidiEvent.js";
import type { MidiSynthesizer } from "../MidiSynthesizer.js";
import { OplChip } from "./OplChip.js";
import { OplSynthesizerVoice } from "./OplSynthesizerVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.OplSynthesizer`.

A `MidiSynthesizer` that plays the instruments of an `FmInstrumentBank` in an `OplChip`, as the sound driver of a game
does with the chip of a sound card: each note takes one or two of its 18 channels, and the notes, the volumes and the
bends are registers. So it has the sound of the chip, with its steps and its noise, and the limits of it: a channel is
at the left, at the right or at both sides, and the notes that do not fit take the channels of other ones. The chip is
an OPL3, or an OPL2, with 9 channels, 4 waves and one side.

The chip gives its samples at its own rate, and they are interpolated to the one of the device. `FmSynthesizer` plays
the same instruments with the waves and the envelopes of the mathematics, with more voices and any pan.
*/
export class OplSynthesizer implements MidiSynthesizer {
    /// The gain of the sum of the channels, which makes the music as loud as the one of `FmSynthesizer`
    private static readonly GAIN = 1.35;
    /// The samples of the chip around a moment that its interpolation takes
    private static readonly POINTS = 4;

    private readonly chip: OplChip;
    private readonly opl3: boolean;
    private readonly notes: FmNotes;
    /// The last samples of the chip, the oldest one first
    private readonly leftSide: number[];
    private readonly rightSide: number[];
    /// The samples of the chip in each one of the device, and the part of one since the second of the last ones
    private step: number;
    private part: number;

    /**
    @param inOpl3 whether the chip is an OPL3 and not an OPL2
    */
    public constructor(bank: FmInstrumentBank, inOpl3 = true) {
        this.chip = new OplChip();
        this.opl3 = inOpl3;
        const voices: OplSynthesizerVoice[] = [];
        for (let i = 0; i < (this.opl3 ? OplChip.CHANNELS : OplChip.CHANNELS_OF_HALF); i++) {
            voices[i] = new OplSynthesizerVoice(this.chip, i);
        }
        this.notes = new FmNotes(bank, voices);
        this.leftSide = new Array<number>(OplSynthesizer.POINTS).fill(0);
        this.rightSide = new Array<number>(OplSynthesizer.POINTS).fill(0);
        this.step = 1.0;
        this.part = 0.0;
        this.reset(OplChip.SAMPLE_RATE);
    }

    public reset(sampleRate: number): void {
        this.notes.reset();
        this.chip.reset();
        this.chip.write(OplChip.NEW_MODE, this.opl3 ? 1 : 0);
        this.chip.write(OplChip.TEST, OplChip.CHOOSES_WAVEFORMS);
        this.chip.write(OplChip.KEYBOARD_SPLIT, OplChip.SPLITS_BY_SECOND_BIT);
        for (let i = 0; i < OplSynthesizer.POINTS; i++) {
            this.leftSide[i] = 0.0;
            this.rightSide[i] = 0.0;
        }
        this.step = OplChip.SAMPLE_RATE / sampleRate;
        this.part = 0.0;
    }

    public processEvent(event: MidiEvent): void {
        this.notes.processEvent(event);
    }

    public setChannelAudible(channel: number, audible: boolean): void {
        this.notes.setChannelAudible(channel, audible);
    }

    /// BORROW: `samplesRef`: valid during the call
    public render(samplesRef: Int16Array, firstFrame: number, frames: number): void {
        for (let i = firstFrame; i < firstFrame + frames; i++) {
            this.part += this.step;
            while (this.part >= 1.0) {
                this.advanceChip();
                this.part -= 1.0;
            }
            samplesRef[2 * i] = OplSynthesizer.toSample(OplSynthesizer.interpolate(this.leftSide, this.part));
            samplesRef[2 * i + 1] = OplSynthesizer.toSample(OplSynthesizer.interpolate(this.rightSide, this.part));
        }
    }

    private advanceChip(): void {
        for (let i = 1; i < OplSynthesizer.POINTS; i++) {
            this.leftSide[i - 1] = this.leftSide[i]!;
            this.rightSide[i - 1] = this.rightSide[i]!;
        }
        this.chip.advance();
        this.leftSide[OplSynthesizer.POINTS - 1] = this.chip.getLeft();
        this.rightSide[OplSynthesizer.POINTS - 1] = this.chip.getRight();
    }

    /**
    The curve of Catmull and Rom between the two points in the middle
    */
    /// BORROW: `pointsRef`: valid during the call
    private static interpolate(pointsRef: number[], t: number): number {
        const slope = 0.5 * (pointsRef[2]! - pointsRef[0]!);
        const nextSlope = 0.5 * (pointsRef[3]! - pointsRef[1]!);
        const difference = pointsRef[1]! - pointsRef[2]!;
        return (
            (((2.0 * difference + slope + nextSlope) * t - 3.0 * difference - 2.0 * slope - nextSlope) * t + slope) *
                t +
            pointsRef[1]!
        );
    }

    private static toSample(value: number): number {
        return Math.max(-32768, Math.min(32767, Math.round(OplSynthesizer.GAIN * value)));
    }
}
