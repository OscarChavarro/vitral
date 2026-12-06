/**
Port of `vsdk.toolkit.io.PersistenceCallSite`: the place in the code of a
persistence class that asked for the operation of a `PersistenceEvent`.
Only the Java port captures it; TypeScript events carry the ones received
from Java, for example in NDJSON.
*/
export interface PersistenceCallSite {
    readonly className: string;
    readonly method: string;
    /** The source file name, or null when it is not known. */
    readonly file: string | null;
    /** The line number, or -1 when it is not known. */
    readonly line: number;
}
