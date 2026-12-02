import { describe, expect, it } from "vitest";
import { BufferedReader } from "java/io/BufferedReader.js";
import { InputStream } from "java/io/InputStream.js";
import { InputStreamReader } from "java/io/InputStreamReader.js";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { System } from "java/lang/System.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ConcurrentLinkedQueue } from "java/util/concurrent/ConcurrentLinkedQueue.js";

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

// The tests of cpp's `java_emulation_tests.cpp` for the readers and the values returned by some members
describe("JavaEmulationTest", () => {
    it("BufferedReaderReadsLinesOverChunks", () => {
        const input = new ChunkedInputStream("first line\r\nsecond\n\nlast\rafter", 3);
        const reader = new BufferedReader(new InputStreamReader(input));

        expect(reader.readLine()).toBe("first line");
        expect(reader.readLine()).toBe("second");
        expect(reader.readLine()).toBe("");
        expect(reader.readLine()).toBe("last");
        expect(reader.readLine()).toBe("after");
        expect(reader.readLine()).toBeNull();
    });

    it("BufferedReaderReadsCharacters", () => {
        const input = new ChunkedInputStream("one\r\ntwo\r\nthree", 4);
        const reader = new BufferedReader(new InputStreamReader(input));
        const text = new Array<string>(8).fill("");

        expect(reader.readLine()).toBe("one");
        expect(reader.read()).toBe("t".charCodeAt(0));
        expect(reader.readLine()).toBe("wo");
        expect(reader.readChars(text, 0, 0)).toBe(0);
        let count = 0;
        let n: number;
        while ((n = reader.readChars(text, count, text.length - count)) > 0) {
            count += n;
        }
        expect(text.slice(0, count).join("")).toBe("three");
        expect(reader.read()).toBe(-1);
    });

    it("MembersReturnTheValuesOfJava", () => {
        const list = new ArrayList<number>();
        const other = new ArrayList<number>();
        expect(list.addAll(other)).toBe(false);
        other.add(1);
        expect(list.addAll(other)).toBe(true);
        expect(list.addAll(list)).toBe(true);
        expect(list.size()).toBe(2);

        const queue = new ConcurrentLinkedQueue<number>();
        expect(queue.add(1)).toBe(true);

        expect(System.setProperty("vitral.test.previous", "a")).toBeNull();
        expect(System.setProperty("vitral.test.previous", "b")).toBe("a");
        expect(System.getProperty("vitral.test.previous")).toBe("b");

        const sb = new StringBuilder();
        expect(sb.append([..."abcdef"], 2, 2).toString()).toBe("cd");
    });
});
