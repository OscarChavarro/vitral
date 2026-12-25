import { CLOSEABLE, type Closeable, isCloseable } from "../io/Closeable.js";
import { FLUSHABLE, type Flushable, isFlushable } from "../io/Flushable.js";
import { IOException } from "../io/IOException.js";
import { OutputStream } from "../io/OutputStream.js";
import { PrintStream } from "../io/PrintStream.js";
import type { Appendable } from "../lang/Appendable.js";
import { NullPointerException } from "../lang/NullPointerException.js";
import type { String as JavaString } from "../lang/String.js";
import { StringBuilder } from "../lang/StringBuilder.js";
import { _CFormatter } from "./_CFormatter.js";
import { FormatterClosedException } from "./FormatterClosedException.js";

/** Buffered text over a byte stream: the `BufferedWriter` used by the JDK. */
class StreamAppendable implements Appendable, Closeable, Flushable {
    public static readonly [CLOSEABLE] = true;
    public static readonly [FLUSHABLE] = true;
    private static readonly BUFFER_SIZE = 8192;

    /// BORROW: stream of the caller; must outlive this object, which closes it but does not own it
    private readonly streamRef: OutputStream;
    private readonly buffer = new StringBuilder();

    /// BORROW: `streamRef`: stream of the caller; must outlive this object, which closes it but does not own it
    public constructor(streamRef: OutputStream) {
        this.streamRef = streamRef;
    }

    private writeBuffer(): void {
        const text = this.buffer.toString();
        this.buffer.setLength(0);
        if (text.length > 0) {
            const bytes = new TextEncoder().encode(text);
            this.streamRef.writeBytes(bytes, 0, bytes.length);
        }
    }

    public append(text: JavaString | string | null, start?: number, end?: number): StreamAppendable {
        if (start === undefined || end === undefined) {
            this.buffer.append(text);
        } else {
            this.buffer.append(text, start, end);
        }
        if (this.buffer.length() >= StreamAppendable.BUFFER_SIZE) {
            this.writeBuffer();
        }
        return this;
    }

    public flush(): void {
        this.writeBuffer();
        this.streamRef.flush();
    }

    public close(): void {
        try {
            this.flush();
        } finally {
            this.streamRef.close();
        }
    }
}

/**
TypeScript port of `java.util.Formatter`, with the formats of C `printf`. As in
Java, all the operations but `close` and `ioException` throw
`FormatterClosedException` after `close`, and a failure of the destination is
not thrown: `ioException` gives it.
*/
export class Formatter implements Closeable, Flushable {
    public static readonly [CLOSEABLE] = true;
    public static readonly [FLUSHABLE] = true;

    /// BORROW: the destination made by this formatter, or the one of the caller, which must outlive it; null once
    /// closed
    private destinationRef: Appendable | null;
    /// OWN: part of this object; released with it
    private lastException: IOException | null = null;

    /**
    Java's constructors, chosen by the class of the destination:
    - none, or null: formats to a new `StringBuilder`.
    - a `PrintStream` or any other `Appendable`: the text goes to it directly.
    - any other `OutputStream`: the text is written to it by `flush` and
      `close`, or when there is much of it.
    */
    /// BORROW: `destinationRef`: destination of the caller, or null to make one; must outlive this formatter
    public constructor(destinationRef: Appendable | OutputStream | null = null) {
        if (destinationRef === null) {
            this.destinationRef = new StringBuilder();
        } else if (destinationRef instanceof OutputStream && !(destinationRef instanceof PrintStream)) {
            this.destinationRef = new StreamAppendable(destinationRef);
        } else {
            this.destinationRef = destinationRef;
        }
    }

    /// BORROW (return): attribute `destinationRef`
    private requireOpen(): Appendable {
        if (this.destinationRef === null) {
            throw new FormatterClosedException();
        }
        return this.destinationRef;
    }

    /** Runs an operation over the destination, recording its `IOException`. */
    private attempt(operation: () => void): void {
        try {
            operation();
        } catch (error) {
            if (!(error instanceof IOException)) {
                throw error;
            }
            this.lastException = error;
        }
    }

    public format(formatText: string, ...args: unknown[]): Formatter {
        /// BORROW: result of `requireOpen`; valid in this function
        const destinationRef = this.requireOpen();
        if (formatText === null || formatText === undefined) {
            throw new NullPointerException();
        }
        const text = _CFormatter.toString(formatText, args);
        this.attempt(() => destinationRef.append(text));
        return this;
    }

    /** @return the destination of the text */
    /// BORROW (return): destination of this formatter or of the caller; valid while the formatter is open
    public out(): Appendable {
        return this.requireOpen();
    }

    /** @return the result of `toString` on the destination: its text, when it is a `StringBuilder` */
    public toString(): string {
        return this.requireOpen().toString();
    }

    public flush(): void {
        /// BORROW: result of `requireOpen`; valid in this function
        const destinationRef = this.requireOpen();
        if (isFlushable(destinationRef)) {
            this.attempt(() => destinationRef.flush());
        }
    }

    /** Closes also the destination, when it is `Closeable`. */
    public close(): void {
        /// BORROW: attribute `destinationRef`; valid in this function
        const destinationRef = this.destinationRef;
        if (destinationRef === null) {
            return;
        }
        this.destinationRef = null;
        if (isCloseable(destinationRef)) {
            this.attempt(() => destinationRef.close());
        }
    }

    /** @return the last exception thrown by the destination, or null */
    /// BORROW (return): exception kept by this formatter, or null; valid until the next one or its end
    public ioException(): IOException | null {
        return this.lastException;
    }
}
