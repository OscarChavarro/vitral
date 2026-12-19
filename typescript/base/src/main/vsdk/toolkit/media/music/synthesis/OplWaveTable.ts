/**
Port of `vsdk.toolkit.media.music.synthesis.OplWaveTable`.

The waves of the operators of an `OplChip`, as the chips of the OPL family compute them: they have no multiplier, so
they add logarithms. A table has the logarithm of a quarter of a sine, and another one turns the sum of it and of the
attenuation back into a sample.

Both tables are the ones of the chip, which are these functions rounded.
*/
export class OplWaveTable {
    /// The steps of the phase in a period
    public static readonly PERIOD = 1024;
    private static readonly HALF = 512;
    private static readonly QUARTER = 256;
    /// The steps of the logarithm for each time that the sample halves
    private static readonly OCTAVE = 256;
    /// A logarithm so great that its sample is 0
    private static readonly SILENCE = 0x1000;
    private static readonly LAST_LOGARITHM = 0x1fff;
    private static readonly SINES = new Array<number>(OplWaveTable.QUARTER).fill(0);
    private static readonly POWERS = new Array<number>(OplWaveTable.OCTAVE).fill(0);

    static {
        for (let i = 0; i < OplWaveTable.QUARTER; i++) {
            OplWaveTable.SINES[i] = Math.round(
                (-OplWaveTable.OCTAVE * Math.log(Math.sin(((i + 0.5) * Math.PI) / OplWaveTable.HALF))) / Math.log(2.0),
            );
        }
        for (let i = 0; i < OplWaveTable.OCTAVE; i++) {
            OplWaveTable.POWERS[i] =
                2 * Math.round(1024.0 * Math.pow(2.0, (OplWaveTable.OCTAVE - 1.0 - i) / OplWaveTable.OCTAVE));
        }
    }

    private constructor() {}

    /**
    A sample of a wave, from -4085 to 4084
    @param waveform the 3 bits of the register 0xE0
    @param phase in steps of a period, of which the whole periods are left out
    @param attenuation in steps of 0.1875 dB
    */
    public static sampleOf(waveform: number, phase: number, attenuation: number): number {
        const step = phase & (OplWaveTable.PERIOD - 1);
        const secondHalf = step >= OplWaveTable.HALF;
        let logarithm: number;
        let negative = secondHalf;
        switch (waveform) {
            case 1:
                logarithm = secondHalf ? OplWaveTable.SILENCE : OplWaveTable.sineOf(step);
                negative = false;
                break;
            case 2:
                logarithm = OplWaveTable.sineOf(step);
                negative = false;
                break;
            case 3:
                logarithm = (step & OplWaveTable.QUARTER) !== 0 ? OplWaveTable.SILENCE : OplWaveTable.sineOf(step);
                negative = false;
                break;
            case 4:
                logarithm = secondHalf ? OplWaveTable.SILENCE : OplWaveTable.doubleSineOf(step);
                negative = !secondHalf && step >= OplWaveTable.QUARTER;
                break;
            case 5:
                logarithm = secondHalf ? OplWaveTable.SILENCE : OplWaveTable.doubleSineOf(step);
                negative = false;
                break;
            case 6:
                logarithm = 0;
                break;
            case 7:
                logarithm = (secondHalf ? OplWaveTable.PERIOD - 1 - step : step) << 3;
                break;
            default:
                logarithm = OplWaveTable.sineOf(step);
                break;
        }
        logarithm = Math.min(OplWaveTable.LAST_LOGARITHM, logarithm + (attenuation << 3));
        const sample = OplWaveTable.POWERS[logarithm & (OplWaveTable.OCTAVE - 1)]! >> (logarithm >> 8);
        // The chip changes the sign by turning its bits over
        return negative ? ~sample : sample;
    }

    /**
    The logarithm of the sine, without its sign
    */
    private static sineOf(step: number): number {
        return OplWaveTable.SINES[
            (step & OplWaveTable.QUARTER) !== 0
                ? OplWaveTable.QUARTER - 1 - (step & (OplWaveTable.QUARTER - 1))
                : step & (OplWaveTable.QUARTER - 1)
        ]!;
    }

    /**
    The same at twice the speed, where the chip has one of each two steps of the table, the same ones up and down
    */
    private static doubleSineOf(step: number): number {
        const part = step & (OplWaveTable.QUARTER / 2 - 1);
        return OplWaveTable.SINES[
            2 * ((step & (OplWaveTable.QUARTER / 2)) !== 0 ? OplWaveTable.QUARTER / 2 - 1 - part : part)
        ]!;
    }
}
