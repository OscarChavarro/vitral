package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.render.stereo.StereoChannel;

public class Jogl2StereoStrategyMultiviewRenderer extends Jogl2StereoStrategyRenderer
{
    private int viewport[];

    public Jogl2StereoStrategyMultiviewRenderer()
    {
        super();
        viewport = new int[4];
    }

    private void configureEye(GL2 gl, boolean leftEye)
    {
        int[] half = StereoChannel.calculateSideBySideViewport(viewport, leftEye);
        gl.glViewport(half[0], half[1], half[2], half[3]);
    }

    @Override
    public boolean configureDefaultLeftChannel(GL2 gl)
    {
        configureEye(gl, StereoChannel.isLeftEye(true, swapChannels));
        return true;
    }

    @Override
    public boolean configureDefaultRightChannel(GL2 gl)
    {
        configureEye(gl, StereoChannel.isLeftEye(false, swapChannels));
        return true;
    }

    @Override
    public void activateStereoMode(GL2 gl)
    {
        gl.glGetIntegerv(GL.GL_VIEWPORT, viewport, 0);
    }

    @Override
    public void deactivateStereoMode(GL2 gl)
    {
        gl.glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }

}
