package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2ES2;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.render.stereo.StereoAnaglyphModel;
import vsdk.toolkit.render.stereo.StereoChannel;

/**
Jogl2StereoStrategyAnaglyphRenderer supports two methods for color blending
of anaglyph stereo layers: basic colormask and general blending color
controlled. The later method requires GL_ARG_imaging extension. The colors
and the method are kept by a `StereoAnaglyphModel`.
*/
public class Jogl2StereoStrategyAnaglyphRenderer extends Jogl2StereoStrategyRenderer
{
    private final StereoAnaglyphModel model;

    public Jogl2StereoStrategyAnaglyphRenderer()
    {
        super();
        model = new StereoAnaglyphModel();
    }

    /**
    @return the colors and method of the anaglyph
    */
    public StereoAnaglyphModel getModel()
    {
        return model;
    }

    /**
    If `blendColor` is true, the color blending method is activated,
    otherwise, the color masking method is activated.

    Left channel anaglyph image will be combined with color <leftRed, leftGreen, leftBlue>,
    while right channel anaglyph image will be combined with color <rightRed, rightGreen, rightBlue>.

    Note that given combined colors will be exact on the blend color method,
    but approximated when using color mask method (see
    `StereoAnaglyphModel.calculateColorMask`).
    */
    public void
    setBlendingMethod(boolean blendColorMethod,
                      double leftRed, double leftGreen, double leftBlue,
                      double rightRed, double rightGreen, double rightBlue)
    {
        model.setBlendingMethod(blendColorMethod,
            new ColorRgb(leftRed, leftGreen, leftBlue),
            new ColorRgb(rightRed, rightGreen, rightBlue));
    }

    private void configureEye(GL2 gl, boolean leftEye)
    {
        if ( model.isColorBlendMethod() ) {
            ColorRgb c = model.calculateBlendColor(leftEye);
            gl.glBlendFunc(GL2ES2.GL_ONE_MINUS_CONSTANT_COLOR, GL2.GL_CONSTANT_COLOR);
            gl.glBlendColor((float)c.r(), (float)c.g(), (float)c.b(), 1);
        }
        else {
            boolean[] mask = model.calculateColorMask(leftEye);
            gl.glColorMask(mask[0], mask[1], mask[2], true);
        }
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
        if ( model.isColorBlendMethod() ) {
            gl.glEnable(GL.GL_BLEND);
            gl.glEnable(GL2ES2.GL_BLEND_COLOR);
        }
        else {
            gl.glEnable(GL.GL_COLOR_WRITEMASK);
        }
    }

    @Override
    public void deactivateStereoMode(GL2 gl)
    {
        if ( model.isColorBlendMethod() ) {
            gl.glDisable(GL.GL_BLEND);
            gl.glDisable(GL2ES2.GL_BLEND_COLOR);
        }
        else {
            gl.glColorMask(true, true, true, true);
            gl.glDisable(GL.GL_COLOR_WRITEMASK);
        }
    }
}
