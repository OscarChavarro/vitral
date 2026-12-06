package vsdk.toolkit.io;

/** The byte order of the data of a `PersistenceEvent`. */
public enum PersistenceByteOrder
{
    LITTLE_ENDIAN,
    BIG_ENDIAN,
    /** Single bytes, texts and events without data. */
    NOT_APPLICABLE
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
