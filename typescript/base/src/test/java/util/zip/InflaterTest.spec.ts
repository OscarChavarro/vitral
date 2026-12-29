import { describe, expect, it } from "vitest";
import { ArrayIndexOutOfBoundsException } from "../../../../main/java/lang/ArrayIndexOutOfBoundsException.js";
import { IllegalArgumentException } from "../../../../main/java/lang/IllegalArgumentException.js";
import { NullPointerException } from "../../../../main/java/lang/NullPointerException.js";
import { ByteBuffer } from "../../../../main/java/nio/ByteBuffer.js";
import { DataFormatException } from "../../../../main/java/util/zip/DataFormatException.js";
import { Inflater } from "../../../../main/java/util/zip/Inflater.js";

/* Ports of the C++ tests of `Inflater`. The expected values are the ones that JDK 17 gives. */

const TEXT = "hello world hello world";
const TEXT_ADLER = 1776748761;
const DICTIONARY = new TextEncoder().encode("world hello");

// The text as Java's Deflater writes it: with the format of zlib, alone, and with a dictionary
const ZLIB = Uint8Array.of(
    ...[120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 105, 231, 8, 217],
);
const RAW = ZLIB.subarray(2, 18);
const WITH_DICTIONARY = Uint8Array.of(...[120, 187, 26, 131, 4, 93, 3, 19, 10, 229, 8, 1, 8, 27, 0, 105, 231, 8, 217]);

function withThreeMore(bytes: Uint8Array): Uint8Array {
    const longer = new Uint8Array(bytes.length + 3);
    longer.set(bytes);
    return longer;
}

function textOf(bytes: Uint8Array, count: number): string {
    return new TextDecoder().decode(bytes.subarray(0, count));
}

/** The message of `DataFormatException` with a byte changed, and the counts */
function problemOf(bytes: Uint8Array, nowrap: boolean, place: number): unknown[] {
    const damaged = bytes.slice();
    damaged[place] = damaged[place]! ^ 0x55;
    const inflater = new Inflater(nowrap);
    inflater.setInput(damaged);
    try {
        inflater.inflate(new Uint8Array(64));
    } catch (caught) {
        expect(caught).toBeInstanceOf(DataFormatException);
        return [(caught as DataFormatException).getMessage(), inflater.getTotalIn(), inflater.getTotalOut()];
    }
    return [];
}

describe("InflaterTest", () => {
    it.each([false, true])("given_zlibOrRawData_when_inflating_then_theTextAndTheCounts", (nowrap) => {
        // 1. Arrange
        const data = nowrap ? RAW : ZLIB;
        const result = new Uint8Array(100);
        const inflater = new Inflater(nowrap);
        expect(inflater.needsInput()).toBe(true);
        expect(inflater.getAdler()).toBe(nowrap ? 0 : 1);

        // Action
        inflater.setInput(withThreeMore(data));
        const count = inflater.inflate(result);

        // Assert
        expect(textOf(result, count)).toBe(TEXT);
        expect(inflater.finished()).toBe(true);
        expect(inflater.needsDictionary()).toBe(false);
        expect(inflater.needsInput()).toBe(false);
        expect(inflater.getRemaining()).toBe(3);
        expect(inflater.getTotalIn()).toBe(data.length);
        expect(inflater.getBytesRead()).toBe(data.length);
        expect(inflater.getTotalOut()).toBe(TEXT.length);
        expect(inflater.getBytesWritten()).toBe(TEXT.length);
        expect(inflater.getAdler()).toBe(nowrap ? 0 : TEXT_ADLER);
        expect(inflater.inflate(result)).toBe(0);
    });

    it("given_oneByteEachTime_when_inflating_then_theSameText", () => {
        // 1. Arrange
        const result = new Uint8Array(TEXT.length);
        const inflater = new Inflater();
        let count = 0;
        let used = 0;

        // Action
        while (!inflater.finished() && used <= ZLIB.length) {
            if (inflater.needsInput() && used < ZLIB.length) {
                inflater.setInput(ZLIB, used, 1);
                used++;
            }
            count += inflater.inflate(result, count, count < TEXT.length ? 1 : 0);
        }

        // Assert
        expect(inflater.finished()).toBe(true);
        expect(textOf(result, count)).toBe(TEXT);
        expect(inflater.getTotalIn()).toBe(ZLIB.length);
    });

    it("given_dataWithADictionary_when_inflating_then_asksForIt", () => {
        // 1. Arrange
        const result = new Uint8Array(100);
        const inflater = new Inflater();
        inflater.setInput(withThreeMore(WITH_DICTIONARY));

        // Action, Assert
        expect(() => inflater.setDictionary(DICTIONARY)).toThrow(IllegalArgumentException);
        expect(inflater.inflate(result)).toBe(0);
        expect(inflater.needsDictionary()).toBe(true);
        expect(inflater.finished()).toBe(false);
        expect(inflater.getAdler()).toBe(444793949);
        expect(inflater.getRemaining()).toBe(16);
        expect(inflater.getTotalIn()).toBe(6);
        expect(() => inflater.setDictionary(DICTIONARY, 0, 5)).toThrow(IllegalArgumentException);
        inflater.setDictionary(DICTIONARY);
        expect(inflater.needsDictionary()).toBe(false);
        expect(textOf(result, inflater.inflate(result))).toBe(TEXT);
        expect(inflater.getAdler()).toBe(TEXT_ADLER);
        expect(inflater.finished()).toBe(true);
    });

    it("given_buffers_when_inflating_then_theirPositionsAdvance", () => {
        // 1. Arrange
        const input = ByteBuffer.allocate(WITH_DICTIONARY.length + 1);
        input.put(0).put(WITH_DICTIONARY).position(1);
        const dictionary = ByteBuffer.wrap(DICTIONARY);
        const output = ByteBuffer.allocate(40);
        output.position(2);
        const inflater = new Inflater();
        inflater.setInput(input);

        // Action
        expect(inflater.inflate(output)).toBe(0);
        expect(input.position()).toBe(7);
        inflater.setDictionary(dictionary);
        const count = inflater.inflate(output);

        // Assert
        expect(count).toBe(TEXT.length);
        expect(dictionary.position()).toBe(DICTIONARY.length);
        expect(input.hasRemaining()).toBe(false);
        expect(inflater.needsInput()).toBe(true);
        expect(output.position()).toBe(TEXT.length + 2);
        expect(textOf(output.array().subarray(2), count)).toBe(TEXT);
    });

    it("given_damagedBytes_when_inflating_then_theMessageAndTheCountsOfJava", () => {
        expect(problemOf(ZLIB, false, 0)).toEqual(["incorrect header check", 2, 0]);
        expect(problemOf(ZLIB, false, 2)).toEqual(["invalid block type", 3, 0]);
        expect(problemOf(ZLIB, false, 21)).toEqual(["incorrect data check", 22, 23]);
        expect(problemOf(RAW, true, 0)).toEqual(["invalid block type", 1, 0]);
        expect(problemOf(RAW, true, 1)).toEqual(["invalid distance too far back", 4, 1]);
    });

    it("given_aWrongDistanceAfterTheOutputIsFull_when_inflating_then_onlyTheNextCallThrows", () => {
        // 1. Arrange
        const damaged = RAW.slice();
        damaged[1] = damaged[1]! ^ 0x55;
        const result = new Uint8Array(1);
        const inflater = new Inflater(true);
        inflater.setInput(damaged);

        // Action, Assert
        expect(inflater.inflate(result)).toBe(1);
        expect(() => inflater.inflate(result)).toThrow(DataFormatException);
        expect(inflater.getTotalOut()).toBe(1);
    });

    it("given_aReset_when_inflatingOtherData_then_itsText", () => {
        const result = new Uint8Array(100);
        const inflater = new Inflater();
        for (let i = 0; i < 2; i++) {
            inflater.setInput(withThreeMore(ZLIB));
            expect(inflater.inflate(result)).toBe(TEXT.length);
            inflater.reset();
            expect(inflater.finished()).toBe(false);
            expect(inflater.needsInput()).toBe(true);
            expect(inflater.getTotalIn()).toBe(0);
            expect(inflater.getTotalOut()).toBe(0);
            expect(inflater.getAdler()).toBe(1);
        }
    });

    it("given_aWrongRangeOrAnEndedObject_when_using_then_theExceptionsOfJava", () => {
        const result = new Uint8Array(10);
        const inflater = new Inflater();
        expect(() => inflater.setInput(ZLIB, -1, 2)).toThrow(ArrayIndexOutOfBoundsException);
        expect(() => inflater.inflate(result, 5, 6)).toThrow(ArrayIndexOutOfBoundsException);
        expect(inflater.inflate(result)).toBe(0);
        inflater.end();
        inflater.end();
        expect(inflater.needsInput()).toBe(true);
        expect(() => inflater.inflate(result)).toThrow(NullPointerException);
        expect(() => inflater.getTotalIn()).toThrow(NullPointerException);
        expect(() => inflater.reset()).toThrow(NullPointerException);
    });
});
