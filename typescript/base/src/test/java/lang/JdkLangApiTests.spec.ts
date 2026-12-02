import { describe, expect, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { String as JavaString } from "java/lang/String.js";
import { StringBuilder } from "java/lang/StringBuilder.js";

describe("JdkStringApiTest", () => {
    it("CompareToAndLastIndexOf", () => {
        expect(new JavaString("apple").compareTo(new JavaString("pear"))).toBeLessThan(0);
        expect(new JavaString("pear").compareTo(new JavaString("apple"))).toBeGreaterThan(0);
        expect(new JavaString("fig").compareTo(new JavaString("fig"))).toBe(0);
        expect(new JavaString("ab").compareTo(new JavaString("abc"))).toBeLessThan(0);
        const path = new JavaString("a/b/c.txt");
        expect(path.lastIndexOf("/")).toBe(3);
        expect(path.lastIndexOf("/", 2)).toBe(1);
        expect(path.lastIndexOf("/", -1)).toBe(-1);
        expect(path.lastIndexOf(new JavaString(".txt"))).toBe(5);
        expect(path.lastIndexOf(new JavaString(".txt"), 4)).toBe(-1);
    });
});

describe("JdkStringBuilderApiTest", () => {
    it("SetLengthTruncatesAndEmpties", () => {
        const builder = new StringBuilder();
        builder.append("hello");
        builder.setLength(2);
        expect(builder.length()).toBe(2);
        expect(builder.toString()).toBe("he");
        builder.setLength(0);
        expect(builder.length()).toBe(0);
        builder.append("x");
        expect(builder.toString()).toBe("x");
        builder.setLength(3);
        expect(builder.length()).toBe(3);
        expect(() => builder.setLength(-1)).toThrow(IndexOutOfBoundsException);
    });

    // The null characters added by `setLength` are part of the text: what
    // follows them is kept when the builder grows or is copied
    it("GrowingKeepsTheTextAfterNullCharacters", () => {
        const builder = new StringBuilder();
        builder.append("ab");
        builder.setLength(4);
        builder.append("cd");
        for (let i = 0; i < 100; i++) {
            builder.appendChar("x");
        }
        expect(builder.length()).toBe(106);
        expect(builder.charAt(0)).toBe("a");
        expect(builder.charAt(1)).toBe("b");
        expect(builder.charAt(2)).toBe("\0");
        expect(builder.charAt(3)).toBe("\0");
        expect(builder.charAt(4)).toBe("c");
        expect(builder.charAt(5)).toBe("d");
        for (let i = 6; i < 106; i++) {
            expect(builder.charAt(i)).toBe("x");
        }
    });

    it("CopiesKeepTheTextAfterNullCharacters", () => {
        const builder = new StringBuilder();
        builder.append("ab");
        builder.setLength(3);
        builder.append("cd");

        const copy = new StringBuilder(builder);
        expect(copy.length()).toBe(5);
        expect(copy.charAt(2)).toBe("\0");
        expect(copy.charAt(4)).toBe("d");

        const assigned = new StringBuilder();
        assigned.append("a longer text than the one assigned");
        assigned.assign(builder);
        expect(assigned.length()).toBe(5);
        expect(assigned.charAt(1)).toBe("b");
        expect(assigned.charAt(3)).toBe("c");
        assigned.appendChar("e");
        expect(assigned.charAt(5)).toBe("e");
        expect(builder.length()).toBe(5);
    });
});
