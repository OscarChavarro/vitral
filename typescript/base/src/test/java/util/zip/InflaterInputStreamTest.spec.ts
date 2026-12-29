import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "../../../../main/java/io/ByteArrayInputStream.js";
import { EOFException } from "../../../../main/java/io/EOFException.js";
import type { InputStream } from "../../../../main/java/io/InputStream.js";
import { IOException } from "../../../../main/java/io/IOException.js";
import { IllegalArgumentException } from "../../../../main/java/lang/IllegalArgumentException.js";
import { GZIPInputStream } from "../../../../main/java/util/zip/GZIPInputStream.js";
import { Inflater } from "../../../../main/java/util/zip/Inflater.js";
import { InflaterInputStream } from "../../../../main/java/util/zip/InflaterInputStream.js";
import { ZipException } from "../../../../main/java/util/zip/ZipException.js";

/*
Ports of the C++ tests of `InflaterInputStream` and `GZIPInputStream`. The
expected values are the ones that JDK 17 gives.
*/

const TEXT = "hello world hello world";
// The text as Java's Deflater writes it, with the format of zlib, and as its GZIPOutputStream does
const HELLO = Uint8Array.of(
    ...[120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 105, 231, 8, 217],
);
const GZIP = Uint8Array.of(
    ...[31, 139, 8, 0, 0, 0, 0, 0, 0, 255, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1],
    ...[59, 206, 226, 234, 23, 0, 0, 0],
);

function textOf(input: InputStream): string {
    let text = "";
    const block = new Uint8Array(5);
    for (let count = input.readBytes(block); count >= 0; count = input.readBytes(block)) {
        text += new TextDecoder().decode(block.subarray(0, count));
    }
    expect(input.available()).toBe(0);
    return text;
}

function messageOf(action: () => unknown): string | undefined {
    try {
        action();
    } catch (caught) {
        expect(caught).toBeInstanceOf(ZipException);
        return (caught as ZipException).getMessage();
    }
    return "no problem";
}

function damaged(bytes: Uint8Array, place: number): ByteArrayInputStream {
    const copy = bytes.slice();
    copy[place] = copy[place]! ^ 0x55;
    return new ByteArrayInputStream(copy);
}

describe("InflaterInputStreamTest", () => {
    it("given_compressedData_when_reading_then_itsText", () => {
        expect(textOf(new InflaterInputStream(new ByteArrayInputStream(HELLO)))).toBe(TEXT);
    });

    it("given_theInflaterOfTheCaller_when_closing_then_itGoesOn", () => {
        // 1. Arrange
        const inflater = new Inflater(true);
        const source = new ByteArrayInputStream(HELLO, 2);
        const input = new InflaterInputStream(source, inflater, 4);

        // Action
        const text = textOf(input);
        input.close();

        // Assert
        expect(text).toBe(TEXT);
        expect(inflater.getTotalIn()).toBe(16);
        expect(source.available()).toBe(4);
    });

    it("given_aTruncatedStream_when_reading_then_eofException", () => {
        for (const length of [0, 1, 2, 10, HELLO.length - 1]) {
            const input = new InflaterInputStream(new ByteArrayInputStream(HELLO, 0, length));
            expect(() => textOf(input)).toThrow(EOFException);
        }
    });

    it("given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava", () => {
        const messages = [0, 2, 8, 21].map((place) =>
            messageOf(() => textOf(new InflaterInputStream(damaged(HELLO, place)))),
        );
        expect(messages).toEqual([
            "incorrect header check",
            "invalid block type",
            "invalid distance too far back",
            "incorrect data check",
        ]);
    });

    it("given_aStream_when_skipping_then_theNextByteAndTheEnd", () => {
        const input = new InflaterInputStream(new ByteArrayInputStream(HELLO));
        expect(() => input.skip(-1)).toThrow(IllegalArgumentException);
        expect(input.skip(6)).toBe(6);
        expect(input.read()).toBe("w".charCodeAt(0));
        expect(input.available()).toBe(1);
        expect(input.skip(1000)).toBe(16);
        expect(input.available()).toBe(0);
        expect(input.read()).toBe(-1);
    });

    it("given_aClosedStreamOrAMark_when_using_then_ioException", () => {
        const input = new InflaterInputStream(new ByteArrayInputStream(HELLO));
        expect(input.markSupported()).toBe(false);
        expect(() => input.reset()).toThrow(IOException);
        expect(input.read()).toBe("h".charCodeAt(0));
        input.close();
        input.close();
        expect(() => input.read()).toThrow(IOException);
        expect(() => input.available()).toThrow(IOException);
        expect(() => input.skip(1)).toThrow(IOException);
    });

    it("given_aWrongSize_when_constructing_then_illegalArgumentException", () => {
        const source = new ByteArrayInputStream(HELLO);
        expect(() => new InflaterInputStream(source, new Inflater(), 0)).toThrow(IllegalArgumentException);
    });
});

describe("GZIPInputStreamTest", () => {
    it("given_oneOrTwoMembers_when_reading_then_theirText", () => {
        // 1. Arrange: the second member is followed by other bytes
        const two = new Uint8Array(2 * GZIP.length + 3);
        two.set(GZIP);
        two.set(GZIP, GZIP.length);

        // Action, Assert
        expect(textOf(new GZIPInputStream(new ByteArrayInputStream(GZIP)))).toBe(TEXT);
        for (const size of [1, 7, 512]) {
            expect(textOf(new GZIPInputStream(new ByteArrayInputStream(two), size))).toBe(TEXT + TEXT);
        }
    });

    it("given_aTruncatedStream_when_reading_then_eofException", () => {
        for (const length of [0, 1, 2, 3, 9, 10, 15, GZIP.length - 8, GZIP.length - 1]) {
            const source = new ByteArrayInputStream(GZIP, 0, length);
            expect(() => textOf(new GZIPInputStream(source))).toThrow(EOFException);
        }
    });

    it("given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava", () => {
        const messages = [0, 2, 12, GZIP.length - 8, GZIP.length - 1].map((place) =>
            messageOf(() => textOf(new GZIPInputStream(damaged(GZIP, place)))),
        );
        expect(messages).toEqual([
            "Not in GZIP format",
            "Unsupported compression method",
            "invalid distance too far back",
            "Corrupt GZIP trailer",
            "Corrupt GZIP trailer",
        ]);
    });

    it("given_aClosedStream_when_reading_then_ioException", () => {
        const input = new GZIPInputStream(new ByteArrayInputStream(GZIP));
        expect(input.available()).toBe(1);
        input.close();
        expect(() => input.read()).toThrow(IOException);
        expect(() => input.available()).toThrow(IOException);
    });
});
