package vsdk.toolkit.render.jogl;

import com.jogamp.opengl.GL2;

import vsdk.toolkit.render.stereo.StereoWiggleSchedule;

/**
Wiggle stereo: the frames alternate between the channels, as scheduled by a
`StereoWiggleSchedule`.
*/
public class Jogl2StereoStrategyWiggleRenderer extends Jogl2StereoStrategyRenderer
{
    private final StereoWiggleSchedule schedule;

    public Jogl2StereoStrategyWiggleRenderer(double timeLimit)
    {
        swapChannels = false;
        schedule = new StereoWiggleSchedule(timeLimit);
    }

    @Override
    public boolean configureDefaultLeftChannel(GL2 gl)
    {
        return schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);
    }

    @Override
    public boolean configureDefaultRightChannel(GL2 gl)
    {
        return schedule.showChannel(StereoWiggleSchedule.RIGHT_CHANNEL);
    }

    @Override
    public void activateStereoMode(GL2 gl)
    {
        schedule.beginFrame();
    }

    @Override
    public void deactivateStereoMode(GL2 gl)
    {
        schedule.endFrame();
    }
}
