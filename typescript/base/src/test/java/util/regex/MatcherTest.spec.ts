import { describe, expect, it } from "vitest";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Pattern } from "java/util/regex/Pattern.js";

describe("MatcherTest", () => {
    it("reports capture counts and UTF-16 offsets, including absent groups", () => {
        // Action
        const matcher = Pattern.compile("([a-z]+)([0-9]+)?").matcher("!abc de12");

        // Assert
        expect(matcher.groupCount()).toBe(2);

        // Action / Assert
        expect(() => matcher.group()).toThrow(IllegalStateException);

        // Assert
        expect(matcher.find()).toBe(true);

        // Action
        const firstGroup = matcher.group(1);
        const firstStart = matcher.start(1);
        const firstEnd = matcher.end(1);
        const secondGroup = matcher.group(2);
        const secondStart = matcher.start(2);
        const secondEnd = matcher.end(2);
        const isFound = matcher.find(5);
        const thirdGroup = matcher.group(2);
        const thirdStart = matcher.start(2);
        const thirdEnd = matcher.end(2);

        // Assert
        expect([firstGroup, firstStart, firstEnd]).toEqual(["abc", 1, 4]);
        expect([secondGroup, secondStart, secondEnd]).toEqual([null, -1, -1]);
        expect(isFound).toBe(true);
        expect([thirdGroup, thirdStart, thirdEnd]).toEqual(["12", 7, 9]);
        expect(matcher.find()).toBe(false);

        // Action
        const matches = matcher.reset("xy12").matches();

        // Assert
        expect(matches).toBe(true);
        expect(matcher.find()).toBe(false);
    });

    it("requires the full input even for a multiline pattern", () => {
        // 1. Arrange
        const matcher = Pattern.compile("^abc$", Pattern.MULTILINE).matcher("abc\nxyz");

        // Action
        const matches = matcher.matches();

        // Assert
        expect(matches).toBe(false);
        expect(matcher.find()).toBe(true);
        expect(matcher.group()).toBe("abc");
    });
});
