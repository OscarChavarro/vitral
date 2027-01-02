package interiors.store;

import java.io.Serial;

/** An environment that cannot be given or saved */
public class StoreException extends RuntimeException
{
    /** Why */
    public enum Reason
    {
        WRONG_NAME, UNKNOWN, ALREADY_EXISTS, DAMAGED, NOT_SAVED, NOT_READ
    }

    @Serial private static final long serialVersionUID = 1L;

    private final Reason reason;

    public StoreException(Reason reason, String message)
    {
        super(message);
        this.reason = reason;
    }

    public StoreException(Reason reason, String message, Throwable cause)
    {
        super(message, cause);
        this.reason = reason;
    }

    public Reason getReason()
    {
        return reason;
    }
}
