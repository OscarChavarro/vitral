package vsdk.toolkit.media.music.synthesis;

/**
Follows the envelope of a note of a `SampledRegion`, and the place of its samples that is heard, without its sound, so
that a view shows them while a synthesizer plays the note in another thread
*/
public final class SampledVoiceMonitor
{
    private static final double KEYS_OF_OCTAVE = 12.0;
    private static final double LONGEST_ADVANCE = 0.25;

    /// BORROW: region of an instrument of the caller, or null; must live while the note is
    /// followed.
    private SampledRegion regionRef;
    private final SampledEnvelopeState state;
    private boolean endsWithKey;
    private boolean active;
    private boolean released;
    /// The frames of the region that are heard in a second, and the ones that were heard, as if the loops were not
    /// there
    private double speed;
    private double position;
    /// The seconds since the key was pressed, and since it was released
    private double pressedSeconds;
    private double releasedSeconds;

    public SampledVoiceMonitor()
    {
        regionRef = null;
        state = new SampledEnvelopeState();
        endsWithKey = true;
        active = false;
        released = false;
        speed = 0.0;
        position = 0.0;
        pressedSeconds = 0.0;
        releasedSeconds = 0.0;
    }

    /**
    Whether the release of a key is heard in a region: a percussion without a loop sounds until its end
    */
    public static boolean endsWithKey(SampledRegion region, boolean percussion)
    {
        return !percussion || region.hasLoop();
    }

    /**
    The frames of a region that a key plays in a second
    */
    public static double speedOf(SampledRegion region, int key)
    {
        return region.getSampleRate() * Math.pow(2.0, (region.pitchOf(key) - region.getRootPitch()) / KEYS_OF_OCTAVE);
    }

    public void start(SampledRegion inRegion, int key, boolean percussion)
    {
        regionRef = inRegion;
        state.start(inRegion.getEnvelope());
        endsWithKey = endsWithKey(inRegion, percussion);
        active = true;
        released = false;
        speed = speedOf(inRegion, key);
        position = 0.0;
        pressedSeconds = 0.0;
        releasedSeconds = 0.0;
    }

    public void release()
    {
        released = true;
        if ( active && endsWithKey ) {
            state.release();
        }
    }

    public void stop()
    {
        active = false;
    }

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    public void advance(double seconds)
    {
        final double advanced = Math.min(seconds, LONGEST_ADVANCE);
        if ( released ) {
            releasedSeconds += advanced;
        }
        else {
            pressedSeconds += advanced;
        }
        if ( !active ) {
            return;
        }
        state.advance(advanced);
        position += speed * advanced;
        active = !state.isEnded() && (regionRef.hasLoop() || position < regionRef.getSamples().length);
    }

    /**
    Whether the note is heard still
    */
    public boolean isActive()
    {
        return active;
    }

    public boolean isReleased()
    {
        return released;
    }

    public double getPressedSeconds()
    {
        return pressedSeconds;
    }

    public double getReleasedSeconds()
    {
        return releasedSeconds;
    }

    /**
    The decibels that the envelope takes from the note, up to SampledEnvelope.SILENCE
    */
    public double getLoss()
    {
        return state.getLoss();
    }

    /**
    The frames heard since the start, as the ones of `SampledRegion.getPlayedSample`
    */
    public double getPosition()
    {
        return position;
    }
}
