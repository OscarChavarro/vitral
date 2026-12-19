package vsdk.toolkit.media.music.synthesis;

/**
Where a note is in its `SampledEnvelope`
*/
public final class SampledEnvelopeState
{
    private SampledEnvelope envelope;
    /// The decibels that the note loses, and the level where it goes
    private double loss;
    private int level;
    private boolean released;
    private boolean ended;

    /**
    Of a note that ended
    */
    public SampledEnvelopeState()
    {
        start(SampledEnvelope.flat());
        ended = true;
    }

    /**
    A note starts, instead of the one that it had
    */
    public final void start(SampledEnvelope inEnvelope)
    {
        envelope = inEnvelope;
        loss = SampledEnvelope.SILENCE;
        level = 0;
        released = false;
        ended = false;
    }

    /**
    The key is released, once
    */
    public void release()
    {
        if ( !released ) {
            released = true;
            level = Math.max(level, (int)SampledEnvelope.RELEASED_LEVEL);
        }
    }

    public void advance(double seconds)
    {
        double left = seconds;
        while ( level < SampledEnvelope.LEVELS && left > 0.0 ) {
            if ( envelope.isHeld() && !released && level > SampledEnvelope.HELD_LEVEL ) {
                return;
            }
            final double way = envelope.getLevel(level) - loss;
            final double reach = envelope.getSpeed(level) * left;
            if ( Math.abs(way) > reach ) {
                loss += way > 0.0 ? reach : -reach;
                // A release that does not move would never end
                ended = ended || released && reach == 0.0;
                return;
            }
            left -= way == 0.0 ? 0.0 : Math.abs(way) / envelope.getSpeed(level);
            loss = envelope.getLevel(level);
            level++;
        }
        if ( level >= SampledEnvelope.LEVELS && (released || loss >= SampledEnvelope.UNHEARD) ) {
            ended = true;
        }
    }

    /**
    The decibels that the note loses now, up to SampledEnvelope.SILENCE
    */
    public double getLoss()
    {
        return loss;
    }

    public boolean isReleased()
    {
        return released;
    }

    /**
    Whether the note is not heard any more
    */
    public boolean isEnded()
    {
        return ended;
    }
}
