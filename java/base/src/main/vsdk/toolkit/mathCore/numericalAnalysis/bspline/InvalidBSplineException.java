package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

/** The degree, the knots, the multiplicities, the poles or the weights do not define a B-spline. */
public class InvalidBSplineException extends IllegalArgumentException
{
    public InvalidBSplineException(String message)
    {
        super(message);
    }
}
