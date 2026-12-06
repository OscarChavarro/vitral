package vsdk.toolkit.render.stereo;

// VSDK classes
import vsdk.toolkit.processing.StopWatch;

/**
Schedule of the wiggle stereo strategy: each frame shows only one channel,
and the channel shown alternates (1, 2, 1...) once more than `timeLimit`
seconds have passed since the last change.
*/
public class StereoWiggleSchedule
{
    public static final int LEFT_CHANNEL = 1;
    public static final int RIGHT_CHANNEL = 2;

    private final StopWatch clock;
    private final double timeLimit;
    private int channelToShow;
    private boolean inFrame;

    /**
    @param timeLimit seconds each channel is shown
    */
    public StereoWiggleSchedule(double timeLimit)
    {
        this.timeLimit = timeLimit;
        clock = new StopWatch();
        clock.start();
        channelToShow = LEFT_CHANNEL;
        inFrame = false;
    }

    public double getTimeLimit()
    {
        return timeLimit;
    }

    public int getChannelToShow()
    {
        return channelToShow;
    }

    public boolean isInFrame()
    {
        return inFrame;
    }

    /** Starts a frame: one channel may be shown */
    public void beginFrame()
    {
        inFrame = true;
    }

    /** Ends a frame */
    public void endFrame()
    {
        inFrame = false;
    }

    /**
    @param channel `LEFT_CHANNEL` or `RIGHT_CHANNEL`
    @return true if the channel is drawn in the current frame; then the frame
    shows no other channel, and the channel to show alternates if its time is
    over
    */
    public boolean showChannel(int channel)
    {
        if ( !inFrame || channelToShow != channel ) {
            return false;
        }
        inFrame = false;
        checkTime();
        return true;
    }

    private void checkTime()
    {
        clock.stop();
        if ( clock.getElapsedRealTime() > timeLimit ) {
            clock.start();
            channelToShow = channelToShow == LEFT_CHANNEL ? RIGHT_CHANNEL :
                LEFT_CHANNEL;
        }
    }
}
