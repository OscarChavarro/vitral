package vsdk.toolkit.common.color.toneMapping;

import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;

public class ToneMappingContext
{
    // Gamma correction table
    public static final int GAMMA_TABLE_BITS = 12;
    public static final int GAMMA_TABLE_SIZE = (1 << GAMMA_TABLE_BITS) + 1;

    // Fixed radiance rescaling before tone mapping
    private double brightnessAdjust; // Brightness adjustment factor
    private double powBrightnessAdjust; // pow(2, brightnessAdjust)

    // Variable / non-linear radiance rescaling parameters
    private ToneMapAdaptationMethod staticAdaptationMethod;
    private double realWorldAdaptionLuminance;
    private double referenceLuminance; // Of the lightness operator (cd/m^2), estimated when the scene is built
    private double maximumDisplayLuminance;
    private double maximumDisplayContrast;

    // Display RGB mapping (corrects display non-linear response)
    private ColorRgb gamma; // Gamma factors for red, green, blue
    private double[][] gammaTab; // Gamma correction tables for red, green and blue

    private Cie colorSpace;

    private static final double DEFAULT_GAMMA = 1.7;
    private static final double DEFAULT_TM_LWA = 10.0;
    private static final double DEFAULT_TM_LD_MAXIMUM = 100.0;
    private static final double DEFAULT_TM_C_MAXIMUM = 50.0;

    public ToneMappingContext(double epsilon)
    {
        brightnessAdjust = 0.0;
        powBrightnessAdjust = 0.0;
        staticAdaptationMethod = ToneMapAdaptationMethod.TMA_NONE;
        realWorldAdaptionLuminance = 0.0;
        referenceLuminance = 0.0;
        maximumDisplayLuminance = 0.0;
        maximumDisplayContrast = 0.0;
        gamma = new ColorRgb();
        gammaTab = new double[3][GAMMA_TABLE_SIZE];
        // Monitor primaries and white point
        colorSpace = new Cie(
            0.640, 0.330,
            0.290, 0.600,
            0.150, 0.060,
            0.333333333333, 0.333333333333);

        brightnessAdjust = 0.0;
        powBrightnessAdjust = Math.pow(2.0, brightnessAdjust);

        staticAdaptationMethod = ToneMapAdaptationMethod.TMA_MEDIAN;
        realWorldAdaptionLuminance = DEFAULT_TM_LWA;
        maximumDisplayLuminance = DEFAULT_TM_LD_MAXIMUM;
        maximumDisplayContrast = DEFAULT_TM_C_MAXIMUM;

        gamma = new ColorRgb(DEFAULT_GAMMA, DEFAULT_GAMMA, DEFAULT_GAMMA);
        ToneMap.recomputeGammaTables(this, gamma, epsilon);
    }

    // Conversion from radiance (COLOR type) to display RGB: monitor primary
    // colors and white point
    public Cie getColorSpace() { return colorSpace; }
    public void setColorSpace(Cie inColorSpace) { colorSpace = inColorSpace; }

    public double getBrightnessAdjust() { return brightnessAdjust; }
    public void setBrightnessAdjust(double value) { brightnessAdjust = value; }
    public double getPowBrightnessAdjust() { return powBrightnessAdjust; }
    public void setPowBrightnessAdjust(double value) { powBrightnessAdjust = value; }
    public ToneMapAdaptationMethod getStaticAdaptationMethod() { return staticAdaptationMethod; }
    public void setStaticAdaptationMethod(ToneMapAdaptationMethod value) { staticAdaptationMethod = value; }
    public double getRealWorldAdaptionLuminance() { return realWorldAdaptionLuminance; }
    public void setRealWorldAdaptionLuminance(double value) { realWorldAdaptionLuminance = value; }
    public double getReferenceLuminance() { return referenceLuminance; }
    public void setReferenceLuminance(double value) { referenceLuminance = value; }
    public double getMaximumDisplayLuminance() { return maximumDisplayLuminance; }
    public void setMaximumDisplayLuminance(double value) { maximumDisplayLuminance = value; }
    public double getMaximumDisplayContrast() { return maximumDisplayContrast; }
    public void setMaximumDisplayContrast(double value) { maximumDisplayContrast = value; }
    public ColorRgb getGamma() { return gamma; }
    public void setGamma(ColorRgb value) { gamma = value; }
    public double getGammaTab(int channel, int index) { return gammaTab[channel][index]; }
    public void setGammaTab(int channel, int index, double value) { gammaTab[channel][index] = value; }
}
