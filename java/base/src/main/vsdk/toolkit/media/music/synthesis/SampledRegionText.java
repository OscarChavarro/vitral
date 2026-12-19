package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
Says in words what the numbers of a `SampledRegion` are
*/
public final class SampledRegionText
{
    private static final double REFERENCE_PITCH = 69.0;
    private static final double REFERENCE_FREQUENCY = 440.0;
    private static final double KEYS_OF_OCTAVE = 12.0;
    private static final double CENTS = 100.0;

    private SampledRegionText()
    {
    }

    /**
    A number with some decimals, as 0.05
    */
    public static String describeNumber(double value, int decimals)
    {
        long unit = 1;
        for ( int i = 0; i < decimals; i++ ) {
            unit *= 10;
        }
        final long steps = Math.round(Math.abs(value) * unit);
        String text = "" + steps % unit;
        while ( text.length() < decimals ) {
            text = "0" + text;
        }
        return (value < 0.0 && steps > 0 ? "-" : "") + steps / unit + (decimals > 0 ? "." + text : "");
    }

    /**
    A time in milliseconds, or in seconds when it is longer than one
    */
    public static String describeTime(double seconds)
    {
        return seconds < 1.0 ? Math.round(1000.0 * seconds) + " ms" : describeNumber(seconds, 2) + " s";
    }

    /**
    The hertz of a pitch in semitones from the key 0
    */
    public static String describeFrequency(double pitch)
    {
        return describeNumber(
            REFERENCE_FREQUENCY * Math.pow(2.0, (pitch - REFERENCE_PITCH) / KEYS_OF_OCTAVE), 1) + " Hz";
    }

    /**
    The nearest note to a pitch, and the cents from it when they are not zero
    */
    public static String describePitch(double pitch)
    {
        final int key = Math.max(0, (int)Math.round(pitch));
        final long cents = Math.round(CENTS * (pitch - key));
        return GeneralMidi.getNoteName(key) + (cents == 0 ? "" : (cents > 0 ? " +" : " ") + cents + " cents");
    }

    /**
    A loudness, from the decibels that are lost
    */
    public static String describeLoss(double loss)
    {
        return loss >= SampledEnvelope.UNHEARD ? "silence" : describeNumber(-loss, 1) + " dB";
    }

    /**
    @param balance from -1 (left) to 1 (right)
    */
    public static String describeBalance(double balance)
    {
        final long part = Math.round(100.0 * Math.abs(balance));
        return part == 0 ? "center" : part + " % to the " + (balance < 0.0 ? "left" : "right");
    }

    /**
    @param scale the semitones from a key to the next one
    */
    public static String describeScale(double scale)
    {
        return scale == 0.0 ? "every key has the same pitch" : Math.round(CENTS * scale) + " cents from key to key";
    }

    /**
    @param vibrato false for a tremolo
    */
    public static String describeOscillation(SampledOscillation oscillation, boolean vibrato)
    {
        if ( oscillation.isStill() ) {
            return "none";
        }
        return describeNumber(oscillation.getFrequency(), 1) + " Hz, " +
            (vibrato ? Math.round(CENTS * oscillation.getDepth()) + " cents" :
                Math.round(100.0 * oscillation.getDepth()) + " % of the loudness") +
            (oscillation.getSweep() > 0.0 ? ", whole in " + describeTime(oscillation.getSweep()) : "");
    }
}
