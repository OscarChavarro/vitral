import { describe, expect, it } from "vitest";
import { Float } from "java/lang/Float.js";

/**
Texts of `Float.toString` as JDK 19 and later write them: the shortest
digits that `parseFloat` reads back as the same float, the closest of them,
and the one with an even last digit when two are equally close.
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

    it("writes two digits for the smallest float and breaks ties to even", () => {
        // Action
        const smallest = Float.toString(Float.intBitsToFloat(1));
        const tie = Float.toString(2417552.25);
        const negativeZero = Float.toString(-0);

        // Assert
        expect(smallest).toBe("1.4E-45");
        expect(tie).toBe("2417552.2");
        expect(negativeZero).toBe("-0.0");
    });
});
