package vsdk.toolkit.io;

/** The encoding of the data read or written by a `PersistenceEvent`. */
public enum PersistenceDataType
{
    INT8,
    UINT8,
    INT16,
    UINT16,
    INT32,
    UINT32,
    INT64,
    FLOAT32,
    FLOAT64,
    BOOLEAN,
    BYTES,
    FIXED_ASCII_STRING,
    ASCII_STRING,
    UTF8_STRING,
    ASCII_LINE,
    UTF8_LINE,
    ASCII_TOKEN,
    /** Events that read or write no data, such as `SEEK`. */
    NONE
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
