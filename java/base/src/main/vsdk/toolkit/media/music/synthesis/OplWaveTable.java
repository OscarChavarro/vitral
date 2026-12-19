package vsdk.toolkit.media.music.synthesis;

/**
The waves of the operators of an `OplChip`, as the chips of the OPL family compute them: they have no multiplier, so
they add logarithms. A table has the logarithm of a quarter of a sine, and another one turns the sum of it and of the
attenuation back into a sample.

Both tables are the ones of the chip, which are these functions rounded.
*/
final class OplWaveTable
{
    /// The steps of the phase in a period
    static final int PERIOD = 1024;
    private static final int HALF = 512;
    private static final int QUARTER = 256;
    /// The steps of the logarithm for each time that the sample halves
    private static final int OCTAVE = 256;
    /// A logarithm so great that its sample is 0
    private static final int SILENCE = 0x1000;
    private static final int LAST_LOGARITHM = 0x1FFF;
    private static final int[] SINES = new int[QUARTER];
    private static final int[] POWERS = new int[OCTAVE];

    static {
        for ( int i = 0; i < QUARTER; i++ ) {
            SINES[i] = (int)Math.round(-OCTAVE * Math.log(Math.sin((i + 0.5) * Math.PI / HALF)) / Math.log(2.0));
        }
        for ( int i = 0; i < OCTAVE; i++ ) {
            POWERS[i] = 2 * (int)Math.round(1024.0 * Math.pow(2.0, (OCTAVE - 1.0 - i) / OCTAVE));
        }
    }

    private OplWaveTable()
    {
    }

    /**
    A sample of a wave, from -4085 to 4084
    @param waveform the 3 bits of the register 0xE0
    @param phase in steps of a period, of which the whole periods are left out
    @param attenuation in steps of 0.1875 dB
    */
    static int sampleOf(int waveform, int phase, int attenuation)
    {
        final int step = phase & (PERIOD - 1);
        final boolean secondHalf = step >= HALF;
        int logarithm;
        boolean negative = secondHalf;
        switch ( waveform ) {
          case 1:
            logarithm = secondHalf ? SILENCE : sineOf(step);
            negative = false;
            break;
          case 2:
            logarithm = sineOf(step);
            negative = false;
            break;
          case 3:
            logarithm = (step & QUARTER) != 0 ? SILENCE : sineOf(step);
            negative = false;
            break;
          case 4:
            logarithm = secondHalf ? SILENCE : doubleSineOf(step);
            negative = !secondHalf && step >= QUARTER;
            break;
          case 5:
            logarithm = secondHalf ? SILENCE : doubleSineOf(step);
            negative = false;
            break;
          case 6:
            logarithm = 0;
            break;
          case 7:
            logarithm = (secondHalf ? PERIOD - 1 - step : step) << 3;
            break;
          default:
            logarithm = sineOf(step);
            break;
        }
        logarithm = Math.min(LAST_LOGARITHM, logarithm + (attenuation << 3));
        final int sample = POWERS[logarithm & (OCTAVE - 1)] >> (logarithm >> 8);
        // The chip changes the sign by turning its bits over
        return negative ? ~sample : sample;
    }

    /**
    The logarithm of the sine, without its sign
    */
    private static int sineOf(int step)
    {
        return SINES[(step & QUARTER) != 0 ? QUARTER - 1 - (step & (QUARTER - 1)) : step & (QUARTER - 1)];
    }

    /**
    The same at twice the speed, where the chip has one of each two steps of the table, the same ones up and down
    */
    private static int doubleSineOf(int step)
    {
        final int part = step & (QUARTER / 2 - 1);
        return SINES[2 * ((step & (QUARTER / 2)) != 0 ? QUARTER / 2 - 1 - part : part)];
    }
}
