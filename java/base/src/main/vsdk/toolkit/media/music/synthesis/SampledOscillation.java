package vsdk.toolkit.media.music.synthesis;

/**
A slow sine that moves the loudness (tremolo) or the pitch (vibrato) of a `SampledRegion`.
*/
public final class SampledOscillation
{
    private final double frequency;
    private final double depth;
    private final double sweep;

    /**
    @param inFrequency in hertz
    @param inDepth how far it goes from the middle: in semitones for a vibrato, and as a part of the loudness for a
    tremolo, which only takes from it
    @param inSweep the seconds from the start of the note until the whole depth
    */
    public SampledOscillation(double inFrequency, double inDepth, double inSweep)
    {
        frequency = inFrequency;
        depth = inDepth;
        sweep = inSweep;
    }

    /**
    The one that moves nothing
    */
    public static SampledOscillation still()
    {
        return new SampledOscillation(0.0, 0.0, 0.0);
    }

    public boolean isStill()
    {
        return depth == 0.0 || frequency == 0.0;
    }

    public double getFrequency()
    {
        return frequency;
    }

    public double getDepth()
    {
        return depth;
    }

    public double getSweep()
    {
        return sweep;
    }

    /**
    The part of the whole depth, from -1 to 1, at a second of the note
    */
    public double valueAt(double second)
    {
        final double part = second < sweep ? second / sweep : 1.0;
        return part * Math.sin(2.0 * Math.PI * frequency * second);
    }
}
