package interiors.radiosity;

/** A calculation of light that cannot begin, or an image that was not made */
public final class RadiosityException extends RuntimeException
{
    public enum Reason
    {
        NO_LIGHTS,
        NO_SOLVER,
        TOO_MANY_JOBS,
        NO_IMAGE
    }

    private static final long serialVersionUID = 1L;

    private final Reason reason;

    public RadiosityException(Reason reason, String message)
    {
        super(message);
        this.reason = reason;
    }

    public Reason getReason()
    {
        return reason;
    }
}
