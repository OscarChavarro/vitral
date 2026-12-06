package vsdk.toolkit.render.stereo;

/**
Parameters of the single image random dot stereograms (SIRD) built by
`AutoStereogramGenerator` for the autostereogram stereo strategy. Distances
are in inches, resolutions in points per inch.
*/
public class AutoStereogramParameters
{
    public static final double DEFAULT_OBSERVATION_DISTANCE = 14.0;
    public static final double DEFAULT_EYE_SEPARATION_DISTANCE = 2.3228;
    public static final double DEFAULT_MAX_DISTANCE = 12;
    public static final double DEFAULT_MIN_DISTANCE = 6;
    public static final int DEFAULT_HORIZONTAL_PPI = 112;
    public static final int DEFAULT_VERTICAL_PPI = 112;
    /// Side of the test pattern used when there is no tile pattern
    public static final int DEFAULT_TILE_PATTERN_SIZE = 64;

    private double observationDistance;
    private double eyeSeparationDistance;
    private double maxDistance;
    private double minDistance;
    private int horizontalPPI;
    private int verticalPPI;

    /** The default parameters */
    public AutoStereogramParameters()
    {
        this(DEFAULT_OBSERVATION_DISTANCE, DEFAULT_EYE_SEPARATION_DISTANCE,
            DEFAULT_MAX_DISTANCE, DEFAULT_MIN_DISTANCE, DEFAULT_HORIZONTAL_PPI,
            DEFAULT_VERTICAL_PPI);
    }

    public AutoStereogramParameters(double observationDistance,
        double eyeSeparationDistance, double maxDistance, double minDistance,
        int horizontalPPI, int verticalPPI)
    {
        this.observationDistance = observationDistance;
        this.eyeSeparationDistance = eyeSeparationDistance;
        this.maxDistance = maxDistance;
        this.minDistance = minDistance;
        this.horizontalPPI = horizontalPPI;
        this.verticalPPI = verticalPPI;
    }

    public double getObservationDistance()
    {
        return observationDistance;
    }

    public void setObservationDistance(double observationDistance)
    {
        this.observationDistance = observationDistance;
    }

    public double getEyeSeparationDistance()
    {
        return eyeSeparationDistance;
    }

    public void setEyeSeparationDistance(double eyeSeparationDistance)
    {
        this.eyeSeparationDistance = eyeSeparationDistance;
    }

    public double getMaxDistance()
    {
        return maxDistance;
    }

    public void setMaxDistance(double maxDistance)
    {
        this.maxDistance = maxDistance;
    }

    public double getMinDistance()
    {
        return minDistance;
    }

    public void setMinDistance(double minDistance)
    {
        this.minDistance = minDistance;
    }

    public int getHorizontalPPI()
    {
        return horizontalPPI;
    }

    public void setHorizontalPPI(int horizontalPPI)
    {
        this.horizontalPPI = horizontalPPI;
    }

    public int getVerticalPPI()
    {
        return verticalPPI;
    }

    public void setVerticalPPI(int verticalPPI)
    {
        this.verticalPPI = verticalPPI;
    }
}
