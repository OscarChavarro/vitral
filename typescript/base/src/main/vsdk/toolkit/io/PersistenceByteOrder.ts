/** Port of `vsdk.toolkit.io.PersistenceByteOrder`: the byte order of the data of a `PersistenceEvent`. */
export enum PersistenceByteOrder {
    LITTLE_ENDIAN = "LITTLE_ENDIAN",
    BIG_ENDIAN = "BIG_ENDIAN",
    /** Single bytes, texts and events without data. */
    NOT_APPLICABLE = "NOT_APPLICABLE",
}
