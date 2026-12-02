import { CLOSEABLE, type Closeable } from "./Closeable.js";

/** TypeScript port of `java.io.Reader`: a synchronous source of characters (UTF-16 code units). */
export abstract class Reader implements Closeable {
    // Java `implements Closeable`, as a run-time marker
    public static readonly [CLOSEABLE] = true;

    /** @return the next character, or -1 at the end of the stream */
    public read(): number {
        const character: string[] = [""];
        return this.readChars(character, 0, 1) === -1 ? -1 : character[0]!.charCodeAt(0);
    }

    /**
    Java's `read(char[], int, int)`: reads up to `length` characters, waiting
    only for the first one.
    @return the characters read, or -1 at the end of the stream
    */
    public abstract readChars(destination: string[], offset?: number, length?: number): number;

    public abstract close(): void;
}
