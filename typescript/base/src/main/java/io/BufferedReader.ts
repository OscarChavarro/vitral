import { Objects } from "../util/Objects.js";
import { Reader } from "./Reader.js";

/** TypeScript port of `java.io.BufferedReader`. */
export class BufferedReader extends Reader {
    private readonly buffer: string[] = new Array<string>(8192).fill("");
    private position = 0;
    private count = 0;
    /** A line ended by "\r": a "\n" following it is not a new line. */
    private skipLF = false;

    /// BORROW: `readerRef`: reader of the caller; must outlive this one, which closes it but does not own it
    public constructor(private readonly readerRef: Reader) {
        super();
    }

    /**
    Leaves at least one character in the buffer, without the "\n" of a "\r\n"
    whose "\r" ended the last line.
    @return false at the end of the stream
    */
    private fill(): boolean {
        for (;;) {
            if (this.position >= this.count) {
                this.count = this.readerRef.readChars(this.buffer, 0, this.buffer.length);
                this.position = 0;
                if (this.count <= 0) {
                    this.count = 0;
                    return false;
                }
            }
            if (!this.skipLF) {
                return true;
            }
            this.skipLF = false;
            if (this.buffer[this.position] !== "\n") {
                return true;
            }
            this.position++;
        }
    }

    public override read(): number {
        return this.fill() ? this.buffer[this.position++]!.charCodeAt(0) : -1;
    }

    public override readChars(destination: string[], offset = 0, length = destination.length - offset): number {
        Objects.checkFromIndexSize(offset, length, destination.length);
        if (length === 0) {
            return 0;
        }
        if (!this.fill()) {
            return -1;
        }
        const copied = globalThis.Math.min(length, this.count - this.position);
        for (let i = 0; i < copied; i++) {
            destination[offset + i] = this.buffer[this.position++]!;
        }
        return copied;
    }

    /**
    Reads a line, ended by "\n", "\r" or "\r\n" (not included in it).
    @return the line, or null at the end of the stream
    */
    public readLine(): string | null {
        if (!this.fill()) {
            return null;
        }
        let line = "";
        do {
            while (this.position < this.count) {
                const character = this.buffer[this.position++]!;
                if (character === "\n" || character === "\r") {
                    // As Java, the "\n" of a "\r\n" is skipped in the next
                    // read, so this one does not block waiting for it
                    this.skipLF = character === "\r";
                    return line;
                }
                line += character;
            }
        } while (this.fill());
        return line;
    }

    /** Closes the wrapped reader. */
    public override close(): void {
        this.readerRef.close();
    }
}
