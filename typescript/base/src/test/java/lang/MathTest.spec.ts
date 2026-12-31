import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";

describe("MathTest", () => {
    it("gives as ulp the distance to the next magnitude", () => {
        expect(JavaMath.ulp(1)).toBe(2 ** -52);
        expect(JavaMath.ulp(-1)).toBe(2 ** -52);
        expect(JavaMath.ulp(JavaMath.nextAfter(1, 0))).toBe(2 ** -53);
        expect(JavaMath.ulp(1000)).toBe(2 ** -43);
        expect(JavaMath.ulp(4503599627370496)).toBe(1);
    });

    it("gives the ulp of the extremes", () => {
        expect(JavaMath.ulp(0)).toBe(Number.MIN_VALUE);
        expect(JavaMath.ulp(-0)).toBe(Number.MIN_VALUE);
        expect(JavaMath.ulp(Number.MIN_VALUE)).toBe(Number.MIN_VALUE);
        expect(JavaMath.ulp(2 ** -1022)).toBe(Number.MIN_VALUE);
        expect(JavaMath.ulp(Number.MAX_VALUE)).toBe(2 ** 971);
        expect(JavaMath.ulp(-Number.MAX_VALUE)).toBe(2 ** 971);
        expect(JavaMath.ulp(Infinity)).toBe(Infinity);
        expect(JavaMath.ulp(-Infinity)).toBe(Infinity);
        expect(JavaMath.ulp(NaN)).toBeNaN();
    });
});
