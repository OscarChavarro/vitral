package vsdk.toolkit.media.music.synthesis;

/**
How loud a note with a `SampledEnvelope` is while its key is pressed for a while and then released, to draw it
*/
public final class SampledEnvelopeCurve
{
    private final double[] losses;

    /**
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    @param endsWithKey whether the release of the key is heard
    */
    public SampledEnvelopeCurve(SampledEnvelope envelope, double pressed, double released, boolean endsWithKey,
                                int points)
    {
        losses = new double[points];
        final SampledEnvelopeState state = new SampledEnvelopeState();
        state.start(envelope);
        double second = 0.0;
        for ( int i = 0; i < points; i++ ) {
            final double next = (pressed + released) * i / Math.max(1, points - 1);
            if ( endsWithKey && !state.isReleased() && next >= pressed ) {
                state.advance(pressed - second);
                state.release();
                second = pressed;
            }
            state.advance(next - second);
            second = next;
            losses[i] = state.isEnded() ? SampledEnvelope.SILENCE : state.getLoss();
        }
    }

    public int getPointCount()
    {
        return losses.length;
    }

    /**
    The decibels that are lost, up to SampledEnvelope.SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    public double getLoss(int point)
    {
        return losses[point];
    }
}
