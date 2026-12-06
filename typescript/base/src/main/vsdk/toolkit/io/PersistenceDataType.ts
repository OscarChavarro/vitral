/** Port of `vsdk.toolkit.io.PersistenceDataType`: the encoding of the data of a `PersistenceEvent`. */
export enum PersistenceDataType {
    INT8 = "INT8",
    UINT8 = "UINT8",
    INT16 = "INT16",
    UINT16 = "UINT16",
    INT32 = "INT32",
    UINT32 = "UINT32",
    INT64 = "INT64",
    FLOAT32 = "FLOAT32",
    FLOAT64 = "FLOAT64",
    BOOLEAN = "BOOLEAN",
    BYTES = "BYTES",
    FIXED_ASCII_STRING = "FIXED_ASCII_STRING",
    ASCII_STRING = "ASCII_STRING",
    UTF8_STRING = "UTF8_STRING",
    ASCII_LINE = "ASCII_LINE",
    UTF8_LINE = "UTF8_LINE",
    ASCII_TOKEN = "ASCII_TOKEN",
    /** Events that read or write no data, such as `SEEK`. */
    NONE = "NONE",
}
