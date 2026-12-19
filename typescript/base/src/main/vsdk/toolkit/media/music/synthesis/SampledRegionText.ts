import { GeneralMidi } from "../GeneralMidi.js";
import { SampledEnvelope } from "./SampledEnvelope.js";
import type { SampledOscillation } from "./SampledOscillation.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledRegionText`.

Says in words what the numbers of a `SampledRegion` are
*/
export class SampledRegionText {
    private static readonly REFERENCE_PITCH = 69.0;
    private static readonly REFERENCE_FREQUENCY = 440.0;
    private static readonly KEYS_OF_OCTAVE = 12.0;
    private static readonly CENTS = 100.0;

    private constructor() {}

    /**
    A number with some decimals, as 0.05
    */
    public static describeNumber(value: number, decimals: number): string {
        let unit = 1;
        for (let i = 0; i < decimals; i++) {
            unit *= 10;
        }
        const steps = Math.round(Math.abs(value) * unit);
        let text = "" + (steps % unit);
        while (text.length < decimals) {
            text = "0" + text;
        }
        return (value < 0.0 && steps > 0 ? "-" : "") + Math.trunc(steps / unit) + (decimals > 0 ? "." + text : "");
    }

    /**
    A time in milliseconds, or in seconds when it is longer than one
    */
    public static describeTime(seconds: number): string {
        return seconds < 1.0
            ? Math.round(1000.0 * seconds) + " ms"
            : SampledRegionText.describeNumber(seconds, 2) + " s";
    }

    /**
    The hertz of a pitch in semitones from the key 0
    */
    public static describeFrequency(pitch: number): string {
        return (
            SampledRegionText.describeNumber(
                SampledRegionText.REFERENCE_FREQUENCY *
                    Math.pow(2.0, (pitch - SampledRegionText.REFERENCE_PITCH) / SampledRegionText.KEYS_OF_OCTAVE),
                1,
            ) + " Hz"
        );
    }

    /**
    The nearest note to a pitch, and the cents from it when they are not zero
    */
    public static describePitch(pitch: number): string {
        const key = Math.max(0, Math.round(pitch));
        const cents = Math.round(SampledRegionText.CENTS * (pitch - key));
        return GeneralMidi.getNoteName(key) + (cents === 0 ? "" : (cents > 0 ? " +" : " ") + cents + " cents");
    }

    /**
    A loudness, from the decibels that are lost
    */
    public static describeLoss(loss: number): string {
        return loss >= SampledEnvelope.UNHEARD ? "silence" : SampledRegionText.describeNumber(-loss, 1) + " dB";
    }

    /**
    @param balance from -1 (left) to 1 (right)
    */
    public static describeBalance(balance: number): string {
        const part = Math.round(100.0 * Math.abs(balance));
        return part === 0 ? "center" : part + " % to the " + (balance < 0.0 ? "left" : "right");
    }

    /**
    @param scale the semitones from a key to the next one
    */
    public static describeScale(scale: number): string {
        return scale === 0.0
            ? "every key has the same pitch"
            : Math.round(SampledRegionText.CENTS * scale) + " cents from key to key";
    }

    /**
    @param vibrato false for a tremolo
    */
    public static describeOscillation(oscillation: SampledOscillation, vibrato: boolean): string {
        if (oscillation.isStill()) {
            return "none";
        }
        return (
            SampledRegionText.describeNumber(oscillation.getFrequency(), 1) +
            " Hz, " +
            (vibrato
                ? Math.round(SampledRegionText.CENTS * oscillation.getDepth()) + " cents"
                : Math.round(100.0 * oscillation.getDepth()) + " % of the loudness") +
            (oscillation.getSweep() > 0.0 ? ", whole in " + SampledRegionText.describeTime(oscillation.getSweep()) : "")
        );
    }
}
