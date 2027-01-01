package vsdk.toolkit.environment.geometry.curve.nurbs;

/** The part of a curve or a surface between two parameters does not exist: it is empty, or longer than the period. */
public class InvalidNurbsSegmentException extends IllegalArgumentException
{
    public InvalidNurbsSegmentException(String message)
    {
        super(message);
    }
}
