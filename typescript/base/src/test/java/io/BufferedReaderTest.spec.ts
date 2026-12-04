import { describe, expect, it } from "vitest";
import { BufferedReader } from "java/io/BufferedReader.js";
import { InputStream } from "java/io/InputStream.js";
import { InputStreamReader } from "java/io/InputStreamReader.js";

/** Gives its text in chunks of a fixed size, as a socket may do. */
class ChunkedInputStream extends InputStream {
    private readonly text: Uint8Array;
    private position = 0;

    public constructor(
        text: string,
        private readonly chunk: number,
    ) {
        super();
        this.text = new TextEncoder().encode(text);
    }

    public override read(): number {
        return this.position < this.text.length ? this.text[this.position++]! : -1;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        if (this.position >= this.text.length) {
            return -1;
        }
        const n = Math.min(this.text.length - this.position, length, this.chunk);
        buffer.set(this.text.subarray(this.position, this.position + n), offset);
        this.position += n;
        return n;
    }
}

describe("BufferedReaderTest", () => {
    it("BufferedReaderReadsLinesOverChunks", () => {
        // 1. Arrange
        const input = new ChunkedInputStream("first line\r\nsecond\n\nlast\rafter", 3);
        const reader = new BufferedReader(new InputStreamReader(input));

        // Action
        const firstLine = reader.readLine();
        const secondLine = reader.readLine();
        const thirdLine = reader.readLine();
        const fourthLine = reader.readLine();
        const fifthLine = reader.readLine();
        const sixthLine = reader.readLine();

        // Assert
        expect(firstLine).toBe("first line");
        expect(secondLine).toBe("second");
        expect(thirdLine).toBe("");
        expect(fourthLine).toBe("last");
        expect(fifthLine).toBe("after");
        expect(sixthLine).toBeNull();
    });

    it("BufferedReaderReadsCharacters", () => {
        // 1. Arrange
        const input = new ChunkedInputStream("one\r\ntwo\r\nthree", 4);
        const reader = new BufferedReader(new InputStreamReader(input));
        const text = new Array<string>(8).fill("");
        let count = 0;
        let n: number;

        // Action
        const firstLine = reader.readLine();
        const firstReadValue = reader.read();
        const secondLine = reader.readLine();
        const characterCount = reader.readChars(text, 0, 0);
        while ((n = reader.readChars(text, count, text.length - count)) > 0) {
            count += n;
        }
        const secondReadValue = reader.read();

        // Assert
        expect(firstLine).toBe("one");
        expect(firstReadValue).toBe("t".charCodeAt(0));
        expect(secondLine).toBe("wo");
        expect(characterCount).toBe(0);
        expect(text.slice(0, count).join("")).toBe("three");
        expect(secondReadValue).toBe(-1);
    });
});
