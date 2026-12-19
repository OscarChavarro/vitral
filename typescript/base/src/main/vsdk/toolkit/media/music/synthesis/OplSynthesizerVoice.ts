import type { FmOperator } from "./FmOperator.js";
import { FmPlayedVoice } from "./FmPlayedVoice.js";
import { FmSynthesizer } from "./FmSynthesizer.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import type { FmVoice } from "./FmVoice.js";
import { OplChip } from "./OplChip.js";
import { OplRegisters } from "./OplRegisters.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.OplSynthesizerVoice`.

A note of `OplSynthesizer`: one of the channels of its chip, which it plays by writing its registers
*/
export class OplSynthesizerVoice extends FmPlayedVoice {
    /// The decibels of each step of the level of an operator, and its last step
    private static readonly LEVEL_STEP = 0.75;
    private static readonly LAST_LEVEL = 0x3f;
    private static readonly SCALING = 0xc0;
    private static readonly FASTEST_RELEASE = 0x0f;
    private static readonly LAST_FREQUENCY = 1023;
    private static readonly LAST_BLOCK = 7;
    /// The bits of the phase of the chip, with the ones that a block moves
    private static readonly PHASE = 1 << 20;
    /// A channel of the chip is at one side or at both: the pans from which the driver of Doom leaves one
    private static readonly LAST_LEFT_PAN = 48;
    private static readonly FIRST_RIGHT_PAN = 96;

    private readonly chip: OplChip;
    private readonly place: number;
    private data: FmVoice | null;
    private pitch: number;
    /// The register of the key without the key, and the one of the connection without the sides
    private blockAndFrequency: number;
    private connection: number;
    private sides: number;
    /// The steps of the level that the note loses
    private loss: number;
    private heard: boolean;

    /**
    @param inPlace the channel of the chip
    */
    public constructor(inChip: OplChip, inPlace: number) {
        super();
        this.chip = inChip;
        this.place = inPlace;
        this.data = null;
        this.pitch = 0.0;
        this.blockAndFrequency = 0;
        this.connection = 0;
        this.sides = 0;
        this.loss = 0;
        this.heard = true;
    }

    public start(inData: FmVoice, inPitch: number, bend: number): void {
        this.data = inData;
        this.pitch = inPitch;
        // The chip starts a note only when its key goes down
        this.writeToChannel(OplChip.KEY_AND_BLOCK, this.blockAndFrequency);
        this.writeOperator(inData.getModulator(), false);
        this.writeOperator(inData.getCarrier(), true);
        this.connection = OplRegisters.connectionOf(inData);
        this.writePitch(bend, OplChip.PRESSED);
    }

    private writeOperator(operator: FmOperator, carrier: boolean): void {
        this.writeToOperator(OplChip.FLAGS, carrier, OplRegisters.flagsOf(operator));
        this.writeToOperator(OplChip.LEVELS, carrier, OplRegisters.levelsOf(operator));
        this.writeToOperator(OplChip.ATTACK_AND_DECAY, carrier, OplRegisters.attackAndDecayOf(operator));
        this.writeToOperator(OplChip.SUSTAIN_AND_RELEASE, carrier, OplRegisters.sustainAndReleaseOf(operator));
        this.writeToOperator(OplChip.WAVEFORM, carrier, OplRegisters.waveformOf(operator));
    }

    public override releaseSound(): void {
        this.writeToChannel(OplChip.KEY_AND_BLOCK, this.blockAndFrequency);
    }

    /**
    It ends in some milliseconds, without a click
    */
    public silence(): void {
        this.writeToOperator(OplChip.SUSTAIN_AND_RELEASE, false, OplSynthesizerVoice.FASTEST_RELEASE);
        this.writeToOperator(OplChip.SUSTAIN_AND_RELEASE, true, OplSynthesizerVoice.FASTEST_RELEASE);
        this.releaseSound();
    }

    public isActive(): boolean {
        return !this.chip.isSilent(this.place);
    }

    public setBend(bend: number): void {
        this.writePitch(bend, this.isReleased() ? 0 : OplChip.PRESSED);
    }

    /**
    The frequency of 10 bits in the lowest octave where it fits, which is the one with more precision
    */
    private writePitch(bend: number, key: number): void {
        const steps = (FmSynthesizer.frequencyOf(this.pitch + bend) * OplSynthesizerVoice.PHASE) / OplChip.SAMPLE_RATE;
        let block = 0;
        while (
            block < OplSynthesizerVoice.LAST_BLOCK &&
            Math.round(steps / (1 << block)) > OplSynthesizerVoice.LAST_FREQUENCY
        ) {
            block++;
        }
        const frequency = Math.min(OplSynthesizerVoice.LAST_FREQUENCY, Math.round(steps / (1 << block)));
        this.blockAndFrequency = (block << 2) | (frequency >> 8);
        this.writeToChannel(OplChip.FREQUENCY, frequency & 0xff);
        this.writeToChannel(OplChip.KEY_AND_BLOCK, this.blockAndFrequency | key);
    }

    public setLoss(decibels: number): void {
        this.loss = Math.min(OplSynthesizerVoice.LAST_LEVEL, Math.round(decibels / OplSynthesizerVoice.LEVEL_STEP));
        this.writeLevels();
        // The last level of the chip is not the silence
        this.heard = decibels < FmSynthesizerOperator.SILENCE;
        this.writeSides();
    }

    /**
    The OPL2 has one side, which is always heard: there a note without sides has the last level
    */
    private writeLevels(): void {
        const steps = this.sides !== 0 || this.chip.isOpl3() ? this.loss : OplSynthesizerVoice.LAST_LEVEL;
        const carrierLevels = OplRegisters.levelsOf(this.data!.getCarrier());
        this.writeToOperator(
            OplChip.LEVELS,
            true,
            (carrierLevels & OplSynthesizerVoice.SCALING) |
                Math.min(OplSynthesizerVoice.LAST_LEVEL, (carrierLevels & OplSynthesizerVoice.LAST_LEVEL) + steps),
        );
        if (this.data!.isAdditive()) {
            const modulatorLevels = OplRegisters.levelsOf(this.data!.getModulator());
            this.writeToOperator(
                OplChip.LEVELS,
                false,
                (modulatorLevels & OplSynthesizerVoice.SCALING) |
                    Math.max(modulatorLevels & OplSynthesizerVoice.LAST_LEVEL, steps),
            );
        }
    }

    public setPlace(pan: number, audible: boolean): void {
        this.sides = 0;
        if (audible) {
            this.sides |= pan < OplSynthesizerVoice.FIRST_RIGHT_PAN ? OplChip.LEFT : 0;
            this.sides |= pan > OplSynthesizerVoice.LAST_LEFT_PAN ? OplChip.RIGHT : 0;
        }
        if (!this.chip.isOpl3()) {
            this.writeLevels();
        }
        this.writeSides();
    }

    private writeSides(): void {
        this.writeToChannel(OplChip.CONNECTION, this.connection | (this.heard ? this.sides : 0));
    }

    private writeToChannel(first: number, value: number): void {
        this.chip.write(OplChip.channelRegisterOf(first, this.place), value);
    }

    private writeToOperator(first: number, carrier: boolean, value: number): void {
        this.chip.write(OplChip.operatorRegisterOf(first, this.place, carrier), value);
    }
}
