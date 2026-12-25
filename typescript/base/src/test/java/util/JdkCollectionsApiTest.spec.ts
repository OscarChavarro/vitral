import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { String as JavaString } from "java/lang/String.js";
import { UnsupportedOperationException } from "java/lang/UnsupportedOperationException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Collections } from "java/util/Collections.js";
import { EmptyStackException } from "java/util/EmptyStackException.js";
import { Stack } from "java/util/Stack.js";

describe("JdkCollectionsApiTest", () => {
    it("NCopiesGivesNEqualElements", () => {
        // 1. Arrange: lengths around the powers of two, where the C++ list is
        // added to itself, and between them; the chars of C++ as strings of
        // one character
        const lengths = [0, 1, 2, 3, 7, 8, 9, 1000, 1024, 1025];

        for (let l = 0; l < 10; l++) {
            // Action
            const chars = Collections.nCopies(lengths[l]!, "z");
            const texts = Collections.nCopies(lengths[l]!, new JavaString("sky"));

            // Assert
            expect(chars.size()).toBe(lengths[l]);
            expect(texts.size()).toBe(lengths[l]);
            for (let i = 0; i < lengths[l]!; i++) {
                expect(chars.get(i)).toBe("z");
                expect(texts.get(i).equals("sky")).toBe(true);
            }
        }
    });

    it("NCopiesGivesAListThatCanBeModified", () => {
        // 1. Arrange: as Java, the list of nCopies is immutable, and a copy
        // of it can be modified
        const copies = Collections.nCopies(3, new JavaString("a"));
        const list = new ArrayList<JavaString>(copies);

        // Action
        list.set(1, new JavaString("b"));
        list.add(new JavaString("c"));

        // Assert
        expect(list.size()).toBe(4);
        expect(list.get(0).equals("a")).toBe(true);
        expect(list.get(1).equals("b")).toBe(true);
        expect(list.get(2).equals("a")).toBe(true);
        expect(() => copies.set(1, new JavaString("b"))).toThrow(UnsupportedOperationException);
        expect(() => copies.add(new JavaString("c"))).toThrow(UnsupportedOperationException);
        expect(copies.size()).toBe(3);
    });

    it("NCopiesOfANegativeLengthThrows", () => {
        // Action and assert: as Java, IllegalArgumentException
        expect(() => Collections.nCopies(-1, 0)).toThrow(IllegalArgumentException);
    });

    it("SwapExchangesTwoPositions", () => {
        // 1. Arrange
        const list = new ArrayList<number>();
        list.add(1);
        list.add(2);
        list.add(3);

        // Action
        Collections.swap(list, 0, 2);

        // Assert
        expect(list.get(0)).toBe(3);
        expect(list.get(2)).toBe(1);
    });

    it("PopAndPeekOfAnEmptyStackThrow", () => {
        // 1. Arrange
        const stack = new Stack<number>();
        stack.push(1);

        // Action
        const popped = stack.pop();

        // Assert
        expect(popped).toBe(1);
        expect(() => stack.pop()).toThrow(EmptyStackException);
        expect(() => stack.peek()).toThrow(EmptyStackException);
    });
});
