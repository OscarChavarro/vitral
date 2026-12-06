package vsdk.toolkit.render.stereo;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;

/**
Parameters of the anaglyph stereo strategy: the image of each eye is
combined with a color (red for the left eye and blue for the right eye by
default), either by blending with a constant color (exact colors, the
blending factor is one minus the color) or by masking color channels
(approximated colors: a channel is written if its value is above
`COLOR_MASK_THRESHOLD`).
*/
public class StereoAnaglyphModel
{
    public static final double COLOR_MASK_THRESHOLD = 0.5;
    public static final ColorRgb DEFAULT_LEFT_COLOR = new ColorRgb(1, 0, 0);
    public static final ColorRgb DEFAULT_RIGHT_COLOR = new ColorRgb(0, 0, 1);

    private boolean colorBlendMethod;
    private ColorRgb leftColor;
    private ColorRgb rightColor;

    /**
    Color blending method, left eye red and right eye blue.
    */
    public StereoAnaglyphModel()
    {
        colorBlendMethod = true;
        leftColor = DEFAULT_LEFT_COLOR;
        rightColor = DEFAULT_RIGHT_COLOR;
    }

    /**
    @param blendColorMethod true for the color blending method, false for
    the color masking method
    @param leftColor color combined with the left eye image
    @param rightColor color combined with the right eye image
    */
    public void setBlendingMethod(boolean blendColorMethod, ColorRgb leftColor,
                                  ColorRgb rightColor)
    {
        this.colorBlendMethod = blendColorMethod;
        this.leftColor = leftColor;
        this.rightColor = rightColor;
    }

    public boolean isColorBlendMethod()
    {
        return colorBlendMethod;
    }

    public ColorRgb getLeftColor()
    {
        return leftColor;
    }

    public ColorRgb getRightColor()
    {
        return rightColor;
    }

    /**
    @param leftEye true for the left eye
    @return the color combined with the image of the eye
    */
    public ColorRgb getEyeColor(boolean leftEye)
    {
        return leftEye ? leftColor : rightColor;
    }

    /**
    @param leftEye true for the left eye
    @return the constant blending color for the eye: one minus its color
    */
    public ColorRgb calculateBlendColor(boolean leftEye)
    {
        ColorRgb c = getEyeColor(leftEye);
        return new ColorRgb(1 - c.r(), 1 - c.g(), 1 - c.b());
    }

    /**
    @param leftEye true for the left eye
    @return red, green and blue write flags of the color mask for the eye
    */
    public boolean[] calculateColorMask(boolean leftEye)
    {
        ColorRgb c = getEyeColor(leftEye);
        return new boolean[] {
            c.r() > COLOR_MASK_THRESHOLD,
            c.g() > COLOR_MASK_THRESHOLD,
            c.b() > COLOR_MASK_THRESHOLD
        };
    }
}
