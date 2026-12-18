package vsdk.toolkit.media.sound;

/**
A `PcmSoundOutput` of the tests, silent, with a clock that the test moves.
*/
public class FakePcmSoundOutput implements PcmSoundOutput
{
    private final double duration;
    private double position;
    private boolean started;
    private boolean broken;
    private boolean disposed;
    private int stopCount;

    public FakePcmSoundOutput(double inDuration)
    {
        duration = inDuration;
    }

    public void advance(double seconds)
    {
        position += seconds;
    }

    public void setBroken(boolean inBroken)
    {
        broken = inBroken;
    }

    public boolean isDisposed()
    {
        return disposed;
    }

    /**
    The times it was stopped while it was started
    */
    public int getStopCount()
    {
        return stopCount;
    }

    @Override
    public boolean start(double seconds)
    {
        position = seconds;
        started = !broken;
        return started;
    }

    @Override
    public void stop()
    {
        if ( started ) {
            stopCount++;
        }
        started = false;
    }

    @Override
    public boolean isPlaying()
    {
        return started && position < duration;
    }

    @Override
    public double getPosition()
    {
        return position;
    }

    @Override
    public void dispose()
    {
        disposed = true;
    }
}
