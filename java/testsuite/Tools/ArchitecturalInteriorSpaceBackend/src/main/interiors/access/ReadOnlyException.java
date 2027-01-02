package interiors.access;

import java.io.Serial;

/** Who can only look asked for a change */
public class ReadOnlyException extends RuntimeException
{
    @Serial private static final long serialVersionUID = 1L;

    ReadOnlyException()
    {
        super("You cannot change the environments");
    }
}
