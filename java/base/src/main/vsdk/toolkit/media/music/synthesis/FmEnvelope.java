package vsdk.toolkit.media.music.synthesis;

/**
How the sound of an `FmOperator` starts and ends: it grows at the attack rate
to its maximum, falls at the decay rate to the sustain level, and, when the key
is released, falls to silence at the release rate. The rates go from 0, which
does not move, to 15, the fastest one, as the ones of the chips of the OPL
family: each one is twice as fast as the one before.
*/
public final class FmEnvelope
{
    private final int attackRate;
    private final int decayRate;
    private final double sustainLevel;
    private final int releaseRate;
    private final boolean held;
    private final boolean scaledByPitch;

    /**
    @param inSustainLevel in decibels under the maximum
    @param inHeld whether it stays at the sustain level while the key is pressed; if not, it goes on with the release
    @param inScaledByPitch whether the rates grow much with the pitch, as the ones of a string; they grow a little in
    any case
    */
    public FmEnvelope(int inAttackRate, int inDecayRate, double inSustainLevel, int inReleaseRate, boolean inHeld,
                      boolean inScaledByPitch)
    {
        attackRate = inAttackRate;
        decayRate = inDecayRate;
        sustainLevel = inSustainLevel;
        releaseRate = inReleaseRate;
        held = inHeld;
        scaledByPitch = inScaledByPitch;
    }

    public int getAttackRate()
    {
        return attackRate;
    }

    public int getDecayRate()
    {
        return decayRate;
    }

    public double getSustainLevel()
    {
        return sustainLevel;
    }

    public int getReleaseRate()
    {
        return releaseRate;
    }

    public boolean isHeld()
    {
        return held;
    }

    public boolean isScaledByPitch()
    {
        return scaledByPitch;
    }
}
