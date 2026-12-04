import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { System } from "java/lang/System.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ConcurrentLinkedQueue } from "java/util/concurrent/ConcurrentLinkedQueue.js";

// The tests of cpp's `cpp/base/src/test/java/lang/JavaEmulationTest.cpp` for the readers and the values returned by some members
describe("JavaEmulationTest", () => {
    it("MembersReturnTheValuesOfJava", () => {
        // 1. Arrange
        const list = new ArrayList<number>();
        const other = new ArrayList<number>();

        const queue = new ConcurrentLinkedQueue<number>();

        const sb = new StringBuilder();

        // Action
        const isFirstChanged = list.addAll(other);
        other.add(1);
        const isSecondChanged = list.addAll(other);
        const isThirdChanged = list.addAll(list);
        const isAdded = queue.add(1);
        const firstPreviousProperty = System.setProperty("vitral.test.previous", "a");
        const secondPreviousProperty = System.setProperty("vitral.test.previous", "b");
        const builder = sb.append([..."abcdef"], 2, 2);

        // Assert
        expect(isFirstChanged).toBe(false);
        expect(isSecondChanged).toBe(true);
        expect(isThirdChanged).toBe(true);
        expect(list.size()).toBe(2);
        expect(isAdded).toBe(true);

        expect(firstPreviousProperty).toBeNull();
        expect(secondPreviousProperty).toBe("a");
        expect(System.getProperty("vitral.test.previous")).toBe("b");
        expect(builder.toString()).toBe("cd");
    });
});
