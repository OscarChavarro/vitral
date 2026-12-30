import { describe, expect, it } from "vitest";
import { BufferedOutputStream } from "java/io/BufferedOutputStream.js";
import { DataOutputStream } from "java/io/DataOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { OutputStream } from "java/io/OutputStream.js";

/** Counts the times that it is closed, and fails when it is told to. */
class ClosingOutputStream extends OutputStream {
    public closes = 0;

    public constructor(private readonly isFailing: boolean) {
        super();
    }

    public override write(): void {
        // The bytes are not kept
    }

    public override flush(): void {
        if (this.isFailing) {
            throw new IOException("Flush error");
        }
    }

    public override close(): void {
        this.closes++;
        if (this.isFailing) {
            throw new IOException("Close error");
        }
    }
}

describe("FilterStreamsTest", () => {
    for (const StreamClass of [BufferedOutputStream, DataOutputStream]) {
        it(`given_a${StreamClass.name}_when_closing_then_theInnerOneIsClosedOnce`, () => {
            const inner = new ClosingOutputStream(false);
            const output = new StreamClass(inner);

            output.close();
            output.close();

            expect(inner.closes).toBe(1);
        });

        it(`given_a${StreamClass.name}_when_itCanNotBeFlushed_then_theInnerOneIsClosed`, () => {
            const inner = new ClosingOutputStream(true);
            const output = new StreamClass(inner);

            expect(() => output.close()).toThrow("Flush error");
            output.close();

            expect(inner.closes).toBe(1);
        });
    }
});
