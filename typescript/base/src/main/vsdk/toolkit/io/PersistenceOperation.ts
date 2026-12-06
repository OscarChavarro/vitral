/**
Port of `vsdk.toolkit.io.PersistenceOperation`: what a `PersistenceEvent`
reports. A string enum, so that events keep their meaning across a
structured clone (`postMessage`) and in JSON.
*/
export enum PersistenceOperation {
    READ = "READ",
    WRITE = "WRITE",
    /** A move to another position; a reported position query is a `SEEK` to the current position. */
    SEEK = "SEEK",
    /** Bytes jumped over without interpreting them. */
    SKIP = "SKIP",
    LABEL_START = "LABEL_START",
    LABEL_END = "LABEL_END",
    CLOSE = "CLOSE",
    /** An operation that failed; its error is still thrown. */
    ERROR = "ERROR",
}
