package vsdk.toolkit.render.jogl;

import java.util.Random;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.media.image.ZBuffer;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.AutoStereogramGenerator;
import vsdk.toolkit.render.stereo.AutoStereogramParameters;

public class Jogl2StereoStrategyAutostereogramRenderer extends Jogl2StereoStrategyRenderer
{
    /// Use for positioning tile pattern on SIRD
    private Random randomNumberGenerator;

    /// Resulting image of the autostereogram generation to be displayed
    private RGBImageUncompressed stereogramTilePattern;

    /// Resulting image of the autostereogram generation to be displayed
    private RGBImageUncompressed stereogramResult;

    /// Parameters for AutoStereogramGenerator
    private final AutoStereogramParameters parameters;

    public Jogl2StereoStrategyAutostereogramRenderer(RGBImageUncompressed stereogramTilePattern)
    {
        super();
        this.stereogramTilePattern = stereogramTilePattern;

        randomNumberGenerator = null;
        stereogramResult = null;
        parameters = new AutoStereogramParameters();
    }

    public Jogl2StereoStrategyAutostereogramRenderer(
        RGBImageUncompressed stereogramTilePattern,
        double observationDistanceSIRD,
        double eyeSeparationDistanceSIRD,
        double maxDistanceSIRD,
        double minDistanceSIRD,
        int horizontalPPISIRD,
        int verticalPPISIRD
    )
    {
        super();
        this.stereogramTilePattern = stereogramTilePattern;

        randomNumberGenerator = null;
        stereogramResult = null;
        parameters = new AutoStereogramParameters(observationDistanceSIRD,
            eyeSeparationDistanceSIRD, maxDistanceSIRD, minDistanceSIRD,
            horizontalPPISIRD, verticalPPISIRD);
    }

    public AutoStereogramParameters getParameters()
    {
        return parameters;
    }

    public void
    setObservationDistanceSIRD(double observationDistanceSIRD)
    {
        parameters.setObservationDistance(observationDistanceSIRD);
    }

    public double
    getEyeSeparationDistanceSIRD()
    {
        return parameters.getEyeSeparationDistance();
    }

    public void
    setEyeSeparationDistanceSIRD(double eyeSeparationDistanceSIRD)
    {
        parameters.setEyeSeparationDistance(eyeSeparationDistanceSIRD);
    }

    public double
    getMaxDistanceSIRD()
    {
        return parameters.getMaxDistance();
    }

    public void
    setMaxDistanceSIRD(double maxDistanceSIRD)
    {
        parameters.setMaxDistance(maxDistanceSIRD);
    }

    public double
    getMinDistanceSIRD()
    {
        return parameters.getMinDistance();
    }

    public void
    setMinDistanceSIRD(double minDistanceSIRD)
    {
        parameters.setMinDistance(minDistanceSIRD);
    }

    public int
    getHorizontalPPISIRD()
    {
        return parameters.getHorizontalPPI();
    }

    public void
    setHorizontalPPISIRD(int horizontalPPISIRD)
    {
        parameters.setHorizontalPPI(horizontalPPISIRD);
    }

    public int
    getVerticalPPISIRD()
    {
        return parameters.getVerticalPPI();
    }

    public void
    setVerticalPPISIRD(int verticalPPISIRD)
    {
        parameters.setVerticalPPI(verticalPPISIRD);
    }

    @Override
    public boolean configureDefaultLeftChannel(GL2 gl)
    {
        return false;
    }

    @Override
    public boolean configureDefaultRightChannel(GL2 gl)
    {
        return true;
    }

    @Override
    public void activateStereoMode(GL2 gl)
    {
    }

    @Override
    public void deactivateStereoMode(GL2 gl)
    {
        ZBuffer zbuffer;

        zbuffer = Jogl2ZBufferRenderer.importJOGLZBuffer(gl);

        if ( randomNumberGenerator == null ) {
            randomNumberGenerator = new Random();
        }

        if ( stereogramResult == null ) {
            stereogramResult = new RGBImageUncompressed();
        }

        if ( zbuffer.getXSize() != stereogramResult.getXSize() ||
             zbuffer.getYSize() != stereogramResult.getYSize() ) {
            stereogramResult.initNoFill(zbuffer.getXSize(), zbuffer.getYSize());
        }

        if ( stereogramTilePattern == null ) {
            stereogramTilePattern = new RGBImageUncompressed();
            stereogramTilePattern.initNoFill(
                AutoStereogramParameters.DEFAULT_TILE_PATTERN_SIZE,
                AutoStereogramParameters.DEFAULT_TILE_PATTERN_SIZE);
            stereogramTilePattern.createTestPattern();
        }

        stereogramResult.createTestPattern();

        AutoStereogramGenerator.generate(
            stereogramResult, stereogramTilePattern, zbuffer,
            parameters.getObservationDistance(),
            parameters.getEyeSeparationDistance(),
            parameters.getMaxDistance(), parameters.getMinDistance(),
            parameters.getHorizontalPPI(), parameters.getVerticalPPI(),
            randomNumberGenerator.nextInt(),
            randomNumberGenerator.nextInt());

        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glClear(GL.GL_COLOR_BUFFER_BIT);
        gl.glClear(GL.GL_DEPTH_BUFFER_BIT);

        Jogl2ImageRenderer.draw(gl, stereogramResult);
    }
}
