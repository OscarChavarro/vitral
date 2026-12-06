package vsdk.toolkit.io;

/** What a `PersistenceEvent` reports. */
public enum PersistenceOperation
{
    READ,
    WRITE,
    /**
    A move to another position. A position query, when reported, is a
    `SEEK` to the current position.
    */
    SEEK,
    /** Bytes jumped over without interpreting them. */
    SKIP,
    LABEL_START,
    LABEL_END,
    CLOSE,
    /** An operation that failed; its error is still thrown. */
    ERROR
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
