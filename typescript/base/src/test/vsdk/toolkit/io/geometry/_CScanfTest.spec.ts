// Port of java/base/src/test/vsdk/toolkit/io/geometry/_CScanfTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { _CScanf } from "vsdk/toolkit/io/geometry/_CScanf.js";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

describe("_CScanfTest", () => {
    it("given_numberTexts_when_takingTheirFloatPrefix_then_followsTheCGrammar", () => {
        // 1. Arrange
        const texts = [
            "+1.5x",
            "-infinityX",
            "INF",
            "-inf",
            "nan(abc_1)",
            "nan(abc",
            "0x1.8p1",
            "-0x.8",
            "0x1p",
            "0x1p-2",
            "0xg",
            ".5",
            "5.",
            "2E-3",
            "1e5",
            "1e",
            "1e+",
        ];
        const lengths = [4, 9, 3, 4, 10, 3, 7, 5, 3, 6, 1, 2, 2, 4, 3, 1, 1];
        const values = [
            1.5,
            Number.NEGATIVE_INFINITY,
            Number.POSITIVE_INFINITY,
            Number.NEGATIVE_INFINITY,
            Number.NaN,
            Number.NaN,
            3.0,
            -0.5,
            1.0,
            0.25,
            0.0,
            0.5,
            5.0,
            0.002,
            1e5,
            1.0,
            1.0,
        ];

        texts.forEach((text, i) => {
            const value = [-7];

            // Action
            const length = _CScanf.floatPrefix(text, 0, value);

            // Assert
            expect(length, "length of " + text).toBe(lengths[i]);
            expect(value[0], "value of " + text).toBe(values[i]);
        });
    });

    it("given_textsWithoutNumber_when_takingTheirFloatPrefix_then_isEmpty", () => {
        for (const text of [".", "abc", "-", "", "+.e1"]) {
            // 1. Arrange
            const value = [-7];

            // Action
            const length = _CScanf.floatPrefix(text, 0, value);

            // Assert
            expect(length, text).toBe(0);
            expect(value[0], text).toBe(-7);
        }
    });

    it("given_exponentWithoutDigits_when_scanning_then_consumesTheMarker", () => {
        // 1. Arrange
        const value = [0];
        const signed = [0];

        // Action
        const length = _CScanf.floatPrefix("1e", 0, value, true);
        const signedLength = _CScanf.floatPrefix("x2.5E-", 1, signed, true);

        // Assert
        expect(length).toBe(2);
        expect(value[0]).toBe(1.0);
        expect(signedLength).toBe(5);
        expect(signed[0]).toBe(2.5);
    });

    it("given_integerTexts_when_takingTheirPrefix_then_readsSignAndDigits", () => {
        // 1. Arrange
        const texts = ["-42z", "+7", "x", "99999999999999999999"];
        const lengths = [3, 2, 0, 20];

        texts.forEach((text, i) => {
            const value = [-1];

            // Action
            const length = _CScanf.integerPrefix(text, 0, value);

            // Assert
            expect(length, text).toBe(lengths[i]);
        });
        const value = [0];
        _CScanf.integerPrefix("-42z", 0, value);
        expect(value[0]).toBe(-42);
    });

    it("given_textsWithLeadingSpace_when_callingStrtod_then_returnsTheEnd", () => {
        // 1. Arrange
        const value = [0];
        const none = [9];

        // Action
        const end = _CScanf.strtod(" \t\n\u000b\f\r3.5rest", 0, value);
        const noEnd = _CScanf.strtod("  abc", 0, none);

        // Assert
        expect(end).toBe(9);
        expect(value[0]).toBe(3.5);
        expect(noEnd).toBe(0);
        expect(none[0]).toBe(0);
        expect(_CScanf.strtodWhole(" 2.5")).toBe(2.5);
        expect(_CScanf.strtodWhole("2.5x")).toBeNull();
        expect(_CScanf.strtodWhole("")).toBeNull();
    });

    it("given_formatsAndInputs_when_scanning_then_assignsAsC", () => {
        // 1. Arrange
        const n = [0];
        const real = [0];
        const word: string[] = [""];
        const high = [0];
        const low = [0];

        // Action
        const all = _CScanf.sscanf("  12 -3.5e2 word", "%d %lf %s", n, real, word);
        const split = _CScanf.sscanf("123456", "%2d%d", high, low);
        const second: string[] = [""];
        const skipped = _CScanf.sscanf("hello world", "%*s %s", second);
        const prefix: string[] = [""];
        const width = _CScanf.sscanf("abcdef", "%3s", prefix);

        // Assert
        expect(all).toBe(3);
        expect(n[0]).toBe(12);
        expect(real[0]).toBe(-350.0);
        expect(word[0]).toBe("word");
        expect(split).toBe(2);
        expect(high[0]).toBe(12);
        expect(low[0]).toBe(3456);
        expect(skipped).toBe(1);
        expect(second[0]).toBe("world");
        expect(width).toBe(1);
        expect(prefix[0]).toBe("abc");
    });

    it("given_inputsThatStopEarly_when_scanning_then_countsTheAssigned", () => {
        // 1. Arrange
        const cases = [
            ["abc", "%d"],
            ["", "%d"],
            ["7", "%d %d"],
            ["x=5", "x=%d"],
            ["y=5", "x=%d"],
            ["", "x"],
            ["1 abc", "%lf %lf"],
            ["1e", "%lf"],
            ["1.5", "%*f"],
            ["1 x", "%*d %d"],
            ["5", "%d x"],
        ];
        const expected = [0, -1, 1, 1, 0, -1, 1, 1, 0, 0, 1];

        cases.forEach(([input, format], i) => {
            // Action
            const assigned = _CScanf.sscanf(input!, format!, [0], [0]);

            // Assert
            expect(assigned, input + " with " + format).toBe(expected[i]);
        });
    });

    it("given_unsupportedConversions_when_scanning_then_throws", () => {
        // Action
        const onlyLong = thrown(() => _CScanf.sscanf("1.5", "%f", [0]));
        const unsupported = thrown(() => _CScanf.sscanf("1", "%x", [0]));

        // Assert
        expect(onlyLong).toBeInstanceOf(IllegalArgumentException);
        expect(onlyLong.message).toContain("%lf");
        expect(unsupported).toBeInstanceOf(IllegalArgumentException);
        expect(unsupported.message).toContain("%x");
    });
});
