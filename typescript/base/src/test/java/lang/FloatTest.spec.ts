import { describe, expect, it } from "vitest";
import { Double } from "java/lang/Double.js";
import { Float } from "java/lang/Float.js";

/**
Texts of `Float.toString` and `Double.toString` as a program of the JDK 17
writes them. Some of them are not the shortest ones, as the JDK 19 writes
them.
*/
describe("FloatTest", () => {
    it("writes the digits of the float, not those of its binary64 value", () => {
        // Action
        const texts = [0.1, 0.25, 0.3, 1, -2.5, 1e10, 0.001, 16777216].map((value) =>
            Float.toString(Float.parseFloat(String(value))),
        );

        // Assert
        expect(texts).toEqual(["0.1", "0.25", "0.3", "1.0", "-2.5", "1.0E10", "0.001", "1.6777216E7"]);
    });

    it("writes two digits for the smallest float", () => {
        // Action
        const smallest = Float.toString(Float.intBitsToFloat(1));
        const tie = Float.toString(2417552.25);
        const negativeZero = Float.toString(-0);

        // Assert
        expect(smallest).toBe("1.4E-45");
        expect(tie).toBe("2417552.2");
        expect(negativeZero).toBe("-0.0");
    });

    it("writes the digits of the JDK 17", () => {
        const doubles = [4.9e-324, 1.7976931348623157e308, 2.2250738585072014e-308, 2.0e23, 8.41e21];
        expect(doubles.map((value) => Double.toString(value))).toEqual([
            "4.9E-324",
            "1.7976931348623157E308",
            "2.2250738585072014E-308",
            "1.9999999999999998E23",
            "8.409999999999999E21",
        ]);
        expect(Double.toString(0.0057742005369096905)).toBe("0.0057742005369096905");
        expect(Double.toString(-1.67471306020733e14)).toBe("-1.67471306020733E14");
        expect(Double.toString(2 ** 63)).toBe("9.223372036854776E18");
        expect(Float.toString(Float.MAX_VALUE)).toBe("3.4028235E38");
        expect(Float.toString(8589934592)).toBe("8.5899346E9");
        expect(Float.toString(7.0098632e25)).toBe("7.0098632E25");
        expect(Float.toString(0.35)).toBe("0.35");
    });

    it("gives the bits of a float", () => {
        expect(Float.floatToIntBits(1)).toBe(0x3f800000);
        expect(Float.floatToRawIntBits(-0)).toBe(0x80000000 | 0);
        expect(Float.intBitsToFloat(0x40490fdb)).toBe(Math.fround(3.14159274));
        expect(Float.intBitsToFloat(0x7f800000)).toBe(Infinity);
        expect(Float.floatToIntBits(Float.intBitsToFloat(0x7fc01234))).toBe(0x7fc00000);
    });

    it("gives the bits of a double", () => {
        expect(Double.doubleToLongBits(1)).toBe(0x3ff0000000000000n);
        expect(Double.longBitsToDouble(0x400921fb54442d18n)).toBe(3.141592653589793);
        expect(Double.doubleToLongBits(Double.longBitsToDouble(0x7ff8000000001234n))).toBe(0x7ff8000000000000n);
    });
});
