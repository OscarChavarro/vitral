import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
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

    it("Atan2GivesTheAngleInTheFourQuadrants", () => {
        // Action
        const up = JavaMath.atan2(1.0, 0.0);
        const left = JavaMath.atan2(0.0, -1.0);
        const leftFromBelow = JavaMath.atan2(-0.0, -1.0);
        const down = JavaMath.atan2(-1.0, 0.0);
        const origin = JavaMath.atan2(0.0, 0.0);

        // Assert
        expect(up).toBe(JavaMath.PI / 2);
        expect(left).toBe(JavaMath.PI);
        expect(leftFromBelow).toBe(-JavaMath.PI);
        expect(down).toBe(-JavaMath.PI / 2);
        expect(origin).toBe(0.0);
    });

    it("SystemGetenvReturnsTheValueOfTheVariable", () => {
        // 1. Arrange
        process.env.VITRAL_TEST_GETENV = "blue";
        process.env.VITRAL_TEST_GETENV_EMPTY = "";

        // Action and assert
        expect(System.getenv("VITRAL_TEST_GETENV")).toBe("blue");
        expect(System.getenv("VITRAL_TEST_GETENV_EMPTY")).toBe("");
        expect(System.getenv("VITRAL_TEST_GETENV_MISSING")).toBeNull();
        expect(System.getenv("toString")).toBeNull();
    });
});
