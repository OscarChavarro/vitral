import type { Appendable } from "../lang/Appendable.js";
import type { String as JavaString } from "../lang/String.js";
import { StringIndexOutOfBoundsException } from "../lang/StringIndexOutOfBoundsException.js";
import { Objects } from "../util/Objects.js";
import { _CFormatter } from "../util/_CFormatter.js";
import { BufferedOutputStream } from "./BufferedOutputStream.js";
import { CLOSEABLE, type Closeable } from "./Closeable.js";
import { FLUSHABLE, type Flushable } from "./Flushable.js";
import { IOException } from "./IOException.js";
import type { OutputStream } from "./OutputStream.js";

/**
Emulation of `java.io.PrintWriter` writing UTF-8 text to a byte stream. As in
Java, the text waits in a buffer until `flush`, `close` or a `println` with auto
flush, and the class never throws `IOException`: `checkError` reports it.
*/
export class PrintWriter implements Appendable, Closeable, Flushable {
    // Java `implements Closeable, Flushable`, as run-time markers
    public static readonly [CLOSEABLE] = true;
    public static readonly [FLUSHABLE] = true;

    /// OWN: buffer over the stream of the caller, which `close` closes; null after it
    private out: BufferedOutputStream | null;
    private trouble = false;

    /**
    @param outRef stream that receives the text
    @param autoFlush when true, `println` and `printf` flush the stream
    @throws NullPointerException when the stream is null
    */
    /// BORROW: `outRef`: stream of the caller; must outlive this writer; `close` closes it
    public constructor(
        outRef: OutputStream,
        private readonly autoFlush: boolean = false,
    ) {
        this.out = new BufferedOutputStream(Objects.requireNonNull(outRef));
    }

    /** Runs an operation over the stream, recording its `IOException`. A closed writer is one of them. */
    private attempt(operation: (stream: BufferedOutputStream) => void): void {
        try {
            if (this.out === null) {
                throw new IOException("Stream closed");
            }
            operation(this.out);
        } catch (error) {
            if (!(error instanceof IOException)) {
                throw error;
            }
            this.trouble = true;
        }
    }

    public print(text: JavaString | string | null): void {
        this.attempt((stream) => stream.writeBytes(new TextEncoder().encode(text === null ? "null" : text.toString())));
    }

    /** Writes the text, if any, and a line separator ("\n"). */
    public println(text: JavaString | string | null = ""): void {
        this.print((text === null ? "null" : text.toString()) + "\n");
        this.flushIfAutomatic();
    }

    /** @throws IllegalFormatException (or one of its kind) when the format is not valid */
    public printf(formatText: string, ...args: unknown[]): this {
        this.print(_CFormatter.toString(formatText, args));
        this.flushIfAutomatic();
        return this;
    }

    private flushIfAutomatic(): void {
        if (this.autoFlush) {
            this.flush();
        }
    }

    /**
    Java's `append(CharSequence)`, `append(char)` and
    `append(CharSequence, int, int)`, with the characters from `start` to `end`
    (not included).
    @throws StringIndexOutOfBoundsException when they are not in the text
    */
    public append(text: JavaString | string | null, start?: number, end?: number): this {
        const raw = text === null ? "null" : text.toString();
        if (start === undefined || end === undefined) {
            this.print(raw);
            return this;
        }
        if (start < 0 || start > end || end > raw.length) {
            throw new StringIndexOutOfBoundsException(`begin ${start}, end ${end}, length ${raw.length}`);
        }
        this.print(raw.substring(start, end));
        return this;
    }

    public flush(): void {
        this.attempt((stream) => stream.flush());
    }

    /** Flushes and closes the stream. */
    public close(): void {
        if (this.out === null) {
            return;
        }
        this.attempt((stream) => stream.close());
        this.out = null;
    }

    /** Flushes the stream when it is open. @return true if an operation failed */
    public checkError(): boolean {
        if (this.out !== null) {
            this.flush();
        }
        return this.trouble;
    }
}
