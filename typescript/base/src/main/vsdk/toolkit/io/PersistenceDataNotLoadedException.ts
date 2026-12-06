import { IOException } from "../../../java/io/IOException.js";

/**
Thrown by `WebPersistenceElement` when a read needs bytes that its source
has not loaded yet: the caller loads them and starts the read again.
*/
export class PersistenceDataNotLoadedException extends IOException {
    /**
    @param start the first byte needed
    @param end the byte after the last one needed
    */
    public constructor(
        private readonly start: number,
        private readonly end: number,
    ) {
        super("The bytes " + String(start) + " to " + String(end) + " are not loaded");
    }

    public getStart(): number {
        return this.start;
    }

    public getEnd(): number {
        return this.end;
    }
}
