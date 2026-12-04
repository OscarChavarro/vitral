import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";

describe("ByteArrayStreamsTest", () => {
    it("inputReadsWithoutCopying", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(10, 20, 30, 40, 50);

        // Action
        const is = new ByteArrayInputStream(bytes, 1, 3);

        // Assert
        expect(is.available()).toBe(3);

        // Action
        const firstReadValue = is.read();
        bytes[2] = 31;
        const secondReadValue = is.read();
        is.mark(0);
        const thirdReadValue = is.read();
        const fourthReadValue = is.read();
        is.reset();
        const fifthReadValue = is.read();
        const skipped = is.skip(5);

        // Assert
        expect(firstReadValue).toBe(20);
        expect(secondReadValue).toBe(31);
        expect(thirdReadValue).toBe(40);
        expect(fourthReadValue).toBe(-1);
        expect(fifthReadValue).toBe(40);
        expect(skipped).toBe(0);
    });

    it("inputBlockReads", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(Uint8Array.of(1, 2, 3));
        const buffer = new Uint8Array(4);

        // Action
        const firstByteCount = is.readBytes(buffer, 1, 2);

        // Assert
        expect(firstByteCount).toBe(2);
        expect(buffer[1]).toBe(1);

        // Action
        const secondByteCount = is.readBytes(buffer, 0, 4);

        // Assert
        expect(secondByteCount).toBe(1);
        expect(buffer[0]).toBe(3);

        // Action
        const thirdByteCount = is.readBytes(buffer, 0, 4);
        // As in Java, closing has no effect
        is.close();
        const readValue = is.read();

        // Assert
        expect(thirdByteCount).toBe(-1);
        expect(readValue).toBe(-1);
    });

    it("outputGrows", () => {
        // 1. Arrange
        const os = new ByteArrayOutputStream(1);
        const block = new Uint8Array(100);
        for (let i = 0; i < 100; i++) {
            block[i] = i;
        }
        os.write(7);

        // Action
        os.writeBytes(block, 10, 90);

        // Assert
        expect(os.size()).toBe(91);
        expect(os.toByteArray()[0]).toBe(7);
        expect(os.toByteArray()[1]).toBe(10);
        expect(os.toByteArray()[90]).toBe(99);

        // Action
        os.reset();

        // Assert
        expect(os.size()).toBe(0);
    });
});
