import { OutputStream } from "../../../../java/io/OutputStream.js";

/**
Port of Java's `vsdk.toolkit.common.logging.LogFile`: a text that a program
writes piece by piece while it runs (a trace, a debug log), in a file or in
any other output stream. A log never stops the program: when a write fails
the log closes itself and writes nothing more. Logger writes its reports into
one when it is given one with Logger.setOutput; by default they go to
`console.error`.

TypeScript port note: this runtime has no file system, so `open` with a file
name returns false; the application gives the log an `OutputStream` instead.
*/
export class LogFile {
    /// BORROW: stream of the caller, null when the log is not open; closed in `close`
    private streamRef: OutputStream | null = null;
    private static readonly encoder = new TextEncoder();

    /**
    With a file name: creates (or truncates) the file, which this runtime can
    not do (false). With a stream: writes into it from now on, and closes it
    when the log is closed (false for null). Either way, closes what the log
    had open before.
    */
    /// BORROW: `targetRef`: stream of the caller; must outlive its use by this log, which closes it but does not own it
    public open(targetRef: string | OutputStream | null): boolean {
        this.close();
        this.streamRef = targetRef instanceof OutputStream ? targetRef : null;
        return this.streamRef !== null;
    }

    public isOpen(): boolean {
        return this.streamRef !== null;
    }

    /** Appends the text, in UTF-8 (nothing when the log is not open). */
    public write(text: string | null): void {
        if (this.streamRef === null || text === null || text.length === 0) return;
        try {
            this.streamRef.writeBytes(LogFile.encoder.encode(text));
            this.streamRef.flush();
        } catch {
            this.close();
        }
    }

    public close(): void {
        if (this.streamRef === null) return;
        /// BORROW: the stream that this log leaves; closed here
        const closingRef = this.streamRef;
        this.streamRef = null;
        try {
            closingRef.close();
        } catch {
            // The log is closed anyway: nothing more is written to it
        }
    }
}
