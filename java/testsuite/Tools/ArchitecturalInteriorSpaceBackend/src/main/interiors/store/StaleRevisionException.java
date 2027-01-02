package interiors.store;

import java.io.Serial;

/** A command over a revision that is not the last one. Who sends it has to read the environment again */
public class StaleRevisionException extends RuntimeException
{
    @Serial private static final long serialVersionUID = 1L;

    private final long revision;

    /** @param revision the last one */
    public StaleRevisionException(long revision)
    {
        super("The environment has changed: its revision is " + revision);
        this.revision = revision;
    }

    public long getRevision()
    {
        return revision;
    }
}
