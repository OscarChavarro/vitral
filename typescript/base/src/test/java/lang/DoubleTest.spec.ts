import { describe, expect, it } from "vitest";
import { Double } from "java/lang/Double.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";

describe("DoubleTest", () => {
    it("accepts Java literals and rounds hexadecimal significands once", () => {
        // Action
        const firstParsed = Double.parseDouble(" -0x1.8p1f ");
        const secondParsed = Double.parseDouble("0x.8p1");
        const thirdParsed = Double.parseDouble("0x1.00000000000008p0");
        const fourthParsed = Double.parseDouble("0x1.00000000000008001p0");
        const fifthParsed = Double.parseDouble("0x1p-1074");
        const sixthParsed = Double.parseDouble("-0x1p-1075");
        const seventhParsed = Double.parseDouble("0x1.fffffffffffffp1023");
        const eighthParsed = Double.parseDouble("0x1.fffffffffffff8p1023");
        const ninthParsed = Double.parseDouble("+NaN");
        const tenthParsed = Double.parseDouble("-1.2e3D");

        // Assert
        expect(firstParsed).toBe(-3);
        expect(secondParsed).toBe(1);
        expect(thirdParsed).toBe(1);
        expect(fourthParsed).toBe(1 + Number.EPSILON);
        expect(fifthParsed).toBe(Number.MIN_VALUE);
        expect(sixthParsed).toBe(-0);
        expect(seventhParsed).toBe(Number.MAX_VALUE);
        expect(eighthParsed).toBe(Infinity);
        expect(ninthParsed).toBeNaN();
        expect(tenthParsed).toBe(-1200);

        // Action / Assert
        for (const text of ["f", "0x12", "0b11", "0o7", "1_000", "\u00a01"]) {
            expect(() => Double.parseDouble(text)).toThrow(IllegalArgumentException);
        }
    });

    it("writes the shortest digits, two when one would do", () => {
        // Action
        const texts = [0.1, 2, 1e-5, 1e23, 1234567.5, -0.0, Number.MIN_VALUE].map((value) => Double.toString(value));

        // Assert
        expect(texts).toEqual(["0.1", "2.0", "1.0E-5", "1.0E23", "1234567.5", "-0.0", "4.9E-324"]);
    });
});
