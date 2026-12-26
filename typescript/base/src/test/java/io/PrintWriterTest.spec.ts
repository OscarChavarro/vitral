import { describe, expect, it } from "vitest";
import { isCloseable } from "java/io/Closeable.js";
import { IOException } from "java/io/IOException.js";
import { OutputStream } from "java/io/OutputStream.js";
import { PrintWriter } from "java/io/PrintWriter.js";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { StringIndexOutOfBoundsException } from "java/lang/StringIndexOutOfBoundsException.js";

class RecordingStream extends OutputStream {
    private readonly bytes: number[] = [];
    private broken = false;
    private closed = false;

    public breakDown(): void {
        this.broken = true;
    }
    public override write(value: number): void {
        if (this.broken) throw new IOException("x");
        this.bytes.push(value);
    }
    public override close(): void {
        this.closed = true;
    }
    public isClosed(): boolean {
        return this.closed;
    }
    public getText(): string {
        return new TextDecoder().decode(Uint8Array.from(this.bytes));
    }
}

// The expected texts are those of the JDK 17
describe("PrintWriterTest", () => {
    it("TheTextWaitsForTheFlush", () => {
        const stream = new RecordingStream();
        const writer = new PrintWriter(stream);
        writer.print("héa");
        writer.print(null);
        writer.println("z");
        expect(stream.getText()).toBe("");
        writer.flush();
        expect(stream.getText()).toBe("héanullz\n");
        writer.println();
        writer.close();
        expect(stream.getText()).toBe("héanullz\n\n");
        expect(stream.isClosed()).toBe(true);
        expect(isCloseable(writer)).toBe(true);
    });

    it("AutoFlushIsForLinesAndFormats", () => {
        const stream = new RecordingStream();
        const writer = new PrintWriter(stream, true);
        writer.print("a\n");
        expect(stream.getText()).toBe("");
        writer.println("a");
        expect(stream.getText()).toBe("a\na\n");
        expect(writer.printf("%d", 3).append("abc", 1, 2)).toBe(writer);
        expect(stream.getText()).toBe("a\na\n3");
        writer.append("d").flush();
        expect(stream.getText()).toBe("a\na\n3bd");
    });

    it("CheckErrorTellsTheFailures", () => {
        const stream = new RecordingStream();
        const writer = new PrintWriter(stream);
        expect(writer.checkError()).toBe(false);
        stream.breakDown();
        writer.print("a");
        expect(writer.checkError()).toBe(true);
    });

    it("WritingAfterCloseIsAFailure", () => {
        const writer = new PrintWriter(new RecordingStream());
        writer.close();
        writer.close();
        expect(writer.checkError()).toBe(false);
        writer.print("k");
        expect(writer.checkError()).toBe(true);
    });

    it("ArgumentsAreChecked", () => {
        expect(() => new PrintWriter(null as never)).toThrow(NullPointerException);
        const writer = new PrintWriter(new RecordingStream());
        expect(() => writer.append("abc", 2, 1)).toThrow(
            new StringIndexOutOfBoundsException("begin 2, end 1, length 3"),
        );
    });
});
