import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { Objects } from "../util/Objects.js";
import { IOException } from "./IOException.js";
import { Reader } from "./Reader.js";
export class StringReader extends Reader {
    private offset = 0;
    private markOffset = 0;
    private closed = false;
    public constructor(private readonly text: string) {
        super();
    }
    public override read(): number {
        this.requireOpen();
        if (this.offset >= this.text.length) return -1;
        return this.text.charCodeAt(this.offset++);
    }
    public override readChars(destination: string[], offset = 0, length = destination.length - offset): number {
        this.requireOpen();
        Objects.checkFromIndexSize(offset, length, destination.length);
        if (length === 0) return 0;
        if (this.offset >= this.text.length) return -1;
        const count = globalThis.Math.min(length, this.text.length - this.offset);
        for (let i = 0; i < count; i++) destination[offset + i] = this.text.charAt(this.offset++);
        return count;
    }
    /**
    @param count characters to skip; a negative one goes back
    @return the characters skipped, negative when it went back; 0 at the end of the text, as in Java
    */
    public skip(count: number): number {
        this.requireOpen();
        if (this.offset >= this.text.length) return 0;
        const moved = globalThis.Math.max(-this.offset, globalThis.Math.min(count, this.text.length - this.offset));
        this.offset += moved;
        return moved;
    }
    /** @param readAheadLimit only checked: the whole text is in memory */
    public mark(readAheadLimit = 0): void {
        if (readAheadLimit < 0) throw new IllegalArgumentException("Read-ahead limit < 0");
        this.requireOpen();
        this.markOffset = this.offset;
    }
    public reset(): void {
        this.requireOpen();
        this.offset = this.markOffset;
    }
    public override close(): void {
        this.closed = true;
    }
    private requireOpen(): void {
        if (this.closed) throw new IOException("Stream closed");
    }
}
