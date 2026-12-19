package vsdk.toolkit.media.music.synthesis;

/**
How loud an `FmOperator` is in a note whose key is pressed for a while and then released, to draw its envelope
*/
public final class FmEnvelopeCurve
{
    /// The steps of a second: the envelopes of the chips change in milliseconds
    private static final int STEPS_PER_SECOND = 1000;

    private final double[] losses;

    /**
    @param frequency the one of the note, in hertz: the high notes have shorter envelopes
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    */
    public FmEnvelopeCurve(FmOperator data, double frequency, double pressed, double released, int points)
    {
        losses = new double[points];
        final FmSynthesizerOperator operator = new FmSynthesizerOperator();
        operator.start(data, STEPS_PER_SECOND, frequency);
        final int release = (int)Math.round(pressed * STEPS_PER_SECOND);
        final int steps = (int)Math.round((pressed + released) * STEPS_PER_SECOND);
        int point = 0;
        for ( int i = 0; i <= steps && point < points; i++ ) {
            if ( i == release ) {
                operator.release();
            }
            while ( point < points && (long)point * steps <= (long)i * (points - 1) ) {
                losses[point] = operator.getLoss();
                point++;
            }
            operator.startBlock(1, 0.0);
        }
    }

    public int getPointCount()
    {
        return losses.length;
    }

    /**
    The decibels under the maximum, up to FmSynthesizerOperator.SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    public double getLoss(int point)
    {
        return losses[point];
    }
}
