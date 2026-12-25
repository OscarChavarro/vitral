import { FmEnvelope } from "./FmEnvelope.js";
import { FmOperator } from "./FmOperator.js";
import { FmVoice } from "./FmVoice.js";
import { FmWaveform } from "./FmWaveform.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.OplRegisters`.

Converts the registers of the chips of the OPL family (YM3812 and YMF262) to the
operators and the voices of FM synthesis, and back. The formats of instruments of
many games keep these bytes as they are, and an emulator of the chip takes them.
*/
export class OplRegisters {
    // The bits of the register 0x20
    private static readonly TREMOLO = 0x80;
    private static readonly VIBRATO = 0x40;
    private static readonly HELD = 0x20;
    private static readonly SCALED_BY_PITCH = 0x10;

    // The bit of the register 0xC0
    private static readonly ADDITIVE = 0x01;

    /// The decibels of a step of the level and of the sustain level
    private static readonly LEVEL_STEP = 0.75;
    private static readonly SUSTAIN_STEP = 3.0;

    /// The last sustain level is much lower than the one before
    private static readonly LAST_SUSTAIN = 93.0;

    // The decibels lost in each octave, and the times of the frequency, for each value of their bits
    private static readonly SCALINGS: Float64Array = new Float64Array([0.0, 3.0, 1.5, 6.0]);

    private static readonly FACTORS: Float64Array = new Float64Array([
        0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0,
    ]);

    private static readonly WAVEFORMS: readonly FmWaveform[] = [
        FmWaveform.SINE,
        FmWaveform.HALF_SINE,
        FmWaveform.ABSOLUTE_SINE,
        FmWaveform.QUARTER_SINE,
        FmWaveform.DOUBLE_SINE,
        FmWaveform.DOUBLE_ABSOLUTE_SINE,
        FmWaveform.SQUARE,
        FmWaveform.LOGARITHMIC_SAWTOOTH,
    ];

    private constructor() {}

    /**
    An operator from its five registers
    @param flags the one at 0x20: tremolo, vibrato, whether it is held, whether the pitch scales its rates, its factor
    @param levels the one at 0x40: the scaling of the level and the level
    @param attackAndDecay the one at 0x60
    @param sustainAndRelease the one at 0x80
    @param waveform the one at 0xE0: 3 bits, of which the YM3812 has only the low 2 ones
    */
    public static operatorOf(
        flags: number,
        levels: number,
        attackAndDecay: number,
        sustainAndRelease: number,
        waveform: number,
    ): FmOperator {
        const sustain = (sustainAndRelease >> 4) & 0x0f;
        const envelope = new FmEnvelope(
            (attackAndDecay >> 4) & 0x0f,
            attackAndDecay & 0x0f,
            sustain === 0x0f ? OplRegisters.LAST_SUSTAIN : sustain * OplRegisters.SUSTAIN_STEP,
            sustainAndRelease & 0x0f,
            (flags & OplRegisters.HELD) !== 0,
            (flags & OplRegisters.SCALED_BY_PITCH) !== 0,
        );
        return new FmOperator(
            envelope,
            OplRegisters.WAVEFORMS[waveform & 0x07]!,
            OplRegisters.FACTORS[flags & 0x0f]!,
            (levels & 0x3f) * OplRegisters.LEVEL_STEP,
            OplRegisters.SCALINGS[(levels >> 6) & 0x03]!,
            (flags & OplRegisters.TREMOLO) !== 0,
            (flags & OplRegisters.VIBRATO) !== 0,
        );
    }

    /**
    A voice from its operators and its register at 0xC0: the feedback and whether it is additive
    */
    public static voiceOf(modulator: FmOperator, carrier: FmOperator, connection: number, keyOffset: number): FmVoice {
        return new FmVoice(
            modulator,
            carrier,
            (connection >> 1) & 0x07,
            (connection & OplRegisters.ADDITIVE) !== 0,
            keyOffset,
        );
    }

    /**
    The register at 0x20 of an operator
    */
    public static flagsOf(operator: FmOperator): number {
        const envelope = operator.getEnvelope();
        return (
            (operator.hasTremolo() ? OplRegisters.TREMOLO : 0) |
            (operator.hasVibrato() ? OplRegisters.VIBRATO : 0) |
            (envelope.isHeld() ? OplRegisters.HELD : 0) |
            (envelope.isScaledByPitch() ? OplRegisters.SCALED_BY_PITCH : 0) |
            OplRegisters.indexOf(OplRegisters.FACTORS, operator.getFrequencyFactor())
        );
    }

    /**
    The register at 0x40 of an operator
    */
    public static levelsOf(operator: FmOperator): number {
        const level = Math.trunc(Math.round(operator.getLevel() / OplRegisters.LEVEL_STEP));
        return (OplRegisters.indexOf(OplRegisters.SCALINGS, operator.getLevelScaling()) << 6) | Math.min(0x3f, level);
    }

    /**
    The register at 0x60 of an operator
    */
    public static attackAndDecayOf(operator: FmOperator): number {
        return (operator.getEnvelope().getAttackRate() << 4) | operator.getEnvelope().getDecayRate();
    }

    /**
    The register at 0x80 of an operator
    */
    public static sustainAndReleaseOf(operator: FmOperator): number {
        const sustain = Math.trunc(Math.round(operator.getEnvelope().getSustainLevel() / OplRegisters.SUSTAIN_STEP));
        return (Math.min(0x0f, sustain) << 4) | operator.getEnvelope().getReleaseRate();
    }

    /**
    The register at 0xE0 of an operator
    */
    public static waveformOf(operator: FmOperator): number {
        let index = 0;
        for (let i = 0; i < OplRegisters.WAVEFORMS.length; i++) {
            if (OplRegisters.WAVEFORMS[i]! === operator.getWaveform()) {
                index = i;
            }
        }
        return index;
    }

    /**
    The register at 0xC0 of a voice
    */
    public static connectionOf(voice: FmVoice): number {
        return (voice.getFeedback() << 1) | (voice.isAdditive() ? OplRegisters.ADDITIVE : 0);
    }

    /**
    The first place of a table with the value nearest to one
    */
    /// BORROW: `tableRef`: valid during the call
    private static indexOf(tableRef: Float64Array, value: number): number {
        let nearest = 0;
        for (let i = 1; i < tableRef.length; i++) {
            if (Math.abs(tableRef[i]! - value) < Math.abs(tableRef[nearest]! - value)) {
                nearest = i;
            }
        }
        return nearest;
    }
}
