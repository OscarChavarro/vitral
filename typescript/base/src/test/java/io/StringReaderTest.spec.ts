import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { IOException } from "java/io/IOException.js";
import { PushbackInputStream } from "java/io/PushbackInputStream.js";
import { StringReader } from "java/io/StringReader.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { PatternSyntaxException } from "java/util/regex/PatternSyntaxException.js";

// The expected values are those of the JDK 17
describe("StringReaderTest", () => {
    it("SkipGoesBackToo", () => {
        const reader = new StringReader("abcdef");
        expect(reader.skip(3)).toBe(3);
        expect(reader.skip(-2)).toBe(-2);
        expect(String.fromCharCode(reader.read())).toBe("b");
        expect(reader.skip(-9)).toBe(-2);
        expect(reader.skip(99)).toBe(6);
        expect(reader.skip(-1)).toBe(0);
        expect(() => reader.mark(-1)).toThrow(IllegalArgumentException);
    });
});

describe("PushbackInputStreamTest", () => {
    it("ClosedStreamsAndSizesAreChecked", () => {
        const source = new ByteArrayInputStream(new Uint8Array(3));
        expect(() => new PushbackInputStream(source, 0)).toThrow(new IllegalArgumentException("size <= 0"));
        const stream = new PushbackInputStream(source, 2);
        stream.unread(Uint8Array.of(7));
        expect(stream.read()).toBe(7);
        stream.close();
        stream.close();
        expect(() => stream.read()).toThrow(new IOException("Stream closed"));
        expect(() => stream.readBytes(new Uint8Array(0))).toThrow(IOException);
        expect(() => stream.available()).toThrow(IOException);
        expect(() => stream.unread(Uint8Array.of(1))).toThrow(IOException);
    });
});

describe("PatternSyntaxExceptionTest", () => {
    it("TheMarkKeepsTheTabs", () => {
        expect(new PatternSyntaxException("d", "a\tb**c", 4).getMessage()).toBe("d near index 4\na\tb**c\n \t  ^");
    });
});
