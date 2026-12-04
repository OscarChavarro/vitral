import { describe, expect, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { StringBuilder } from "java/lang/StringBuilder.js";

describe("StringBuilderTest", () => {
    it("SetLengthTruncatesAndEmpties", () => {
        // Action
        const builder = new StringBuilder();
        builder.append("hello");
        builder.setLength(2);

        // Assert
        expect(builder.length()).toBe(2);
        expect(builder.toString()).toBe("he");

        // Action
        builder.setLength(0);

        // Assert
        expect(builder.length()).toBe(0);

        // Action
        builder.append("x");

        // Assert
        expect(builder.toString()).toBe("x");

        // Action
        builder.setLength(3);

        // Assert
        expect(builder.length()).toBe(3);

        // Action / Assert
        expect(() => builder.setLength(-1)).toThrow(IndexOutOfBoundsException);
    });

    // The null characters added by `setLength` are part of the text: what
    // follows them is kept when the builder grows or is copied
    it("GrowingKeepsTheTextAfterNullCharacters", () => {
        // 1. Arrange
        const builder = new StringBuilder();
        builder.append("ab");
        builder.setLength(4);
        builder.append("cd");
        for (let i = 0; i < 100; i++) {
            builder.appendChar("x");
        }

        // Action
        const firstCharacter = builder.charAt(0);
        const secondCharacter = builder.charAt(1);
        const thirdCharacter = builder.charAt(2);
        const fourthCharacter = builder.charAt(3);
        const fifthCharacter = builder.charAt(4);
        const sixthCharacter = builder.charAt(5);

        // Assert
        expect(builder.length()).toBe(106);
        expect(firstCharacter).toBe("a");
        expect(secondCharacter).toBe("b");
        expect(thirdCharacter).toBe("\0");
        expect(fourthCharacter).toBe("\0");
        expect(fifthCharacter).toBe("c");
        expect(sixthCharacter).toBe("d");

        for (let i = 6; i < 106; i++) {
            // Action
            const character = builder.charAt(i);

            // Assert
            expect(character).toBe("x");
        }
    });

    it("CopiesKeepTheTextAfterNullCharacters", () => {
        // 1. Arrange
        const builder = new StringBuilder();
        builder.append("ab");
        builder.setLength(3);
        builder.append("cd");

        const copy = new StringBuilder(builder);

        // Action
        const firstCharacter = copy.charAt(2);
        const secondCharacter = copy.charAt(4);

        const assigned = new StringBuilder();
        assigned.append("a longer text than the one assigned");

        // Assert
        expect(copy.length()).toBe(5);
        expect(firstCharacter).toBe("\0");
        expect(secondCharacter).toBe("d");

        // Action
        assigned.assign(builder);
        const thirdCharacter = assigned.charAt(1);
        const fourthCharacter = assigned.charAt(3);

        // Assert
        expect(assigned.length()).toBe(5);
        expect(thirdCharacter).toBe("b");
        expect(fourthCharacter).toBe("c");

        // Action
        assigned.appendChar("e");
        const fifthCharacter = assigned.charAt(5);

        // Assert
        expect(fifthCharacter).toBe("e");
        expect(builder.length()).toBe(5);
    });
});
