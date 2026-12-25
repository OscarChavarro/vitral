package vsdk.toolkit.media.music.synthesis;

/**
How loud a `SampledRegion` is along a note: the decibels that it loses, which go from silence to six levels, one after
the other, each one at its own speed. While the key of the note is pressed, a held envelope stays at its third level;
when the key is released, every envelope goes on to the fourth one. After the last level, the note ends if its key is
released or if the level is silence.
*/
public final class SampledEnvelope
{
    public static final int LEVELS = 6;
    /// The level where a held envelope waits for the release of the key
    public static final int HELD_LEVEL = 2;
    /// The level where the release of the key goes
    public static final int RELEASED_LEVEL = 3;
    /// The decibels of the silence
    public static final double SILENCE = 96.0;
    /// The decibels where a note that goes on by itself is not heard any more
    public static final double UNHEARD = 72.0;

    /// The decibels of a second of an envelope that is not heard as one
    private static final double AT_ONCE = 60000.0;
    /// A release without a click
    private static final double RELEASE_SPEED = 1000.0;

    private final double[] levels;
    private final double[] speeds;
    private final boolean held;

    /**
    @param inLevelsRef the decibels that are lost in each level, from 0 to SILENCE
    @param inSpeedsRef the decibels of a second in the way to each level
    */
    /// BORROW: `inLevelsRef`, `inSpeedsRef`: valid during the call.
    public SampledEnvelope(double[] inLevelsRef, double[] inSpeedsRef, boolean inHeld)
    {
        levels = new double[LEVELS];
        speeds = new double[LEVELS];
        held = inHeld;
        for ( int i = 0; i < LEVELS; i++ ) {
            levels[i] = inLevelsRef[i];
            speeds[i] = inSpeedsRef[i];
        }
    }

    /**
    The envelope of a sound without one: as loud as its samples until the key is released
    */
    public static SampledEnvelope flat()
    {
        final double[] flatLevels = {0.0, 0.0, 0.0, SILENCE, SILENCE, SILENCE};
        final double[] flatSpeeds = {AT_ONCE, AT_ONCE, AT_ONCE, RELEASE_SPEED, RELEASE_SPEED, RELEASE_SPEED};
        return new SampledEnvelope(flatLevels, flatSpeeds, true);
    }

    /**
    The same levels and speeds, held or not
    */
    public SampledEnvelope withHold(boolean inHeld)
    {
        return new SampledEnvelope(levels, speeds, inHeld);
    }

    public double getLevel(int index)
    {
        return levels[index];
    }

    public double getSpeed(int index)
    {
        return speeds[index];
    }

    public boolean isHeld()
    {
        return held;
    }
}
