package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import java.util.Arrays;

import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;

/**
 * Weights of the poles of a curve or a surface that is not rational: all of them are 1.
 *
 * The arrays are views of a constant one that all the curves and surfaces share, so they take no memory; only one that
 * is larger than getMaximumSize has its own memory. Do not modify their elements.
 */
public class UnitWeights
{
    private static final int MAXIMUM_SIZE = 2049;
    private static final double[] SHARED_WEIGHTS = createSharedWeights();

    /** Number of elements of the shared array. */
    public static int getMaximumSize()
    {
        return MAXIMUM_SIZE;
    }

    /** Weights with indices from 1 to numberOfPoles. */
    public static RangedArrayOfDoubles forCurve(int numberOfPoles)
    {
        if (numberOfPoles <= getMaximumSize()) {
            return new RangedArrayOfDoubles(SHARED_WEIGHTS, 0, 1, numberOfPoles);
        }
        RangedArrayOfDoubles result = new RangedArrayOfDoubles(1, numberOfPoles);
        result.init(1.0);
        return result;
    }

    /** Weights with indices from 1 to numberOfUPoles and from 1 to numberOfVPoles. */
    public static RangedArray2DOfDoubles forSurface(int numberOfUPoles, int numberOfVPoles)
    {
        if (numberOfUPoles * numberOfVPoles <= getMaximumSize()) {
            return new RangedArray2DOfDoubles(SHARED_WEIGHTS, 0, 1, numberOfUPoles, 1, numberOfVPoles);
        }
        RangedArray2DOfDoubles result = new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles);
        result.init(1.0);
        return result;
    }

    private static double[] createSharedWeights()
    {
        double[] weights = new double[MAXIMUM_SIZE];
        Arrays.fill(weights, 1.0);
        return weights;
    }
}
