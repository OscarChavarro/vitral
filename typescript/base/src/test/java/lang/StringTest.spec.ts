import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";

describe("StringTest", () => {
    it("CompareToAndLastIndexOf", () => {
        // 1. Arrange
        const path = new JavaString("a/b/c.txt");

        // Action
        const firstComparison = new JavaString("apple").compareTo(new JavaString("pear"));
        const secondComparison = new JavaString("pear").compareTo(new JavaString("apple"));
        const thirdComparison = new JavaString("fig").compareTo(new JavaString("fig"));
        const fourthComparison = new JavaString("ab").compareTo(new JavaString("abc"));
        const firstLastIndex = path.lastIndexOf("/");
        const secondLastIndex = path.lastIndexOf("/", 2);
        const thirdLastIndex = path.lastIndexOf("/", -1);
        const fourthLastIndex = path.lastIndexOf(new JavaString(".txt"));
        const fifthLastIndex = path.lastIndexOf(new JavaString(".txt"), 4);

        // Assert
        expect(firstComparison).toBeLessThan(0);
        expect(secondComparison).toBeGreaterThan(0);
        expect(thirdComparison).toBe(0);
        expect(fourthComparison).toBeLessThan(0);
        expect(firstLastIndex).toBe(3);
        expect(secondLastIndex).toBe(1);
        expect(thirdLastIndex).toBe(-1);
        expect(fourthLastIndex).toBe(5);
        expect(fifthLastIndex).toBe(-1);
    });

    it("EqualsIgnoreCaseComparesTheLettersWithoutCase", () => {
        // Arrange
        const name = new JavaString("F_SKY1");

        // Act
        const sameLetters = name.equalsIgnoreCase("f_sky1");
        const longer = name.equalsIgnoreCase("F_SKY12");
        const shorter = name.equalsIgnoreCase("F_SKY");
        const otherSymbol = new JavaString("[").equalsIgnoreCase("{");
        const empty = new JavaString().equalsIgnoreCase("");
        const emptyAndText = new JavaString("").equalsIgnoreCase("A");

        // Assert
        expect(sameLetters).toBe(true);
        expect(longer).toBe(false);
        expect(shorter).toBe(false);
        expect(otherSymbol).toBe(false);
        expect(empty).toBe(true);
        expect(emptyAndText).toBe(false);
        expect(new JavaString("MiXeD_CaSe9").toLowerCase().toString()).toBe("mixed_case9");
        expect(new JavaString("MiXeD_CaSe9").toUpperCase().toString()).toBe("MIXED_CASE9");
    });
});
