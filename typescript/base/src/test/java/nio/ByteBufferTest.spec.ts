import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "../../../main/java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../main/java/lang/IllegalStateException.js";
import { IndexOutOfBoundsException } from "../../../main/java/lang/IndexOutOfBoundsException.js";
import { BufferUnderflowException } from "../../../main/java/nio/BufferUnderflowException.js";
import { ByteBuffer } from "../../../main/java/nio/ByteBuffer.js";

describe("ByteBufferTest", () => {
    it("flipLeavesWhatWasWritten", () => {
        // 1. Arrange
        const bytes: Uint8Array = Uint8Array.of(1, 2, 3, 4, 5);
        const copy: Uint8Array = new Uint8Array(4);
        const buffer: ByteBuffer = ByteBuffer.wrap(bytes);

        // Action
        buffer.position(3);
        buffer.flip();
        buffer.get(copy, 1, 2);

        // Assert
        expect(buffer.capacity()).toBe(5);
        expect(buffer.limit()).toBe(3);
        expect(buffer.position()).toBe(2);
        expect(buffer.remaining()).toBe(1);
        expect(buffer.hasRemaining()).toBe(true);
        expect([...copy]).toEqual([0, 1, 2, 0]);
        expect(buffer.array()).toBe(bytes);

        // Action
        buffer.clear();

        // Assert
        expect(buffer.position()).toBe(0);
        expect(buffer.limit()).toBe(5);
    });

    it("limitTakesThePositionWithIt", () => {
        // 1. Arrange
        const buffer: ByteBuffer = ByteBuffer.allocate(5);
        buffer.position(4);

        // Action
        buffer.limit(2);

        // Assert
        expect(buffer.position()).toBe(2);
        expect(buffer.hasRemaining()).toBe(false);
    });

    it("rangesAreChecked", () => {
        // 1. Arrange
        const bytes: Uint8Array = new Uint8Array(5);
        const copy: Uint8Array = new Uint8Array(8);
        const buffer: ByteBuffer = ByteBuffer.wrap(bytes);

        // Action / Assert
        expect(() => ByteBuffer.wrap(bytes, 0, -1)).toThrow(IndexOutOfBoundsException);
        expect(() => buffer.position(-1)).toThrow(IllegalArgumentException);
        expect(() => buffer.position(-1)).toThrow("newPosition < 0: (-1 < 0)");
        expect(() => buffer.position(6)).toThrow("newPosition > limit: (6 > 5)");
        expect(() => buffer.limit(-1)).toThrow("newLimit < 0: (-1 < 0)");
        expect(() => buffer.limit(6)).toThrow("newLimit > capacity: (6 > 5)");
        expect(() => buffer.get(copy, -1, 1)).toThrow(IndexOutOfBoundsException);
        expect(() => buffer.get(copy, 0, 6)).toThrow(BufferUnderflowException);
        expect(buffer.position()).toBe(0);
    });

    it("theMarkIsKeptByDuplicateAndLostBefore", () => {
        // 1. Arrange
        const buffer: ByteBuffer = ByteBuffer.allocate(8);
        buffer.position(3).mark();
        buffer.position(5);

        // Action
        const copy: ByteBuffer = buffer.duplicate();
        copy.reset();
        buffer.position(2);

        // Assert
        expect(copy.position()).toBe(3);
        expect(() => buffer.reset()).toThrow(IllegalStateException);
    });

    it("valuesAreReadUntilTheLimit", () => {
        // 1. Arrange
        const buffer: ByteBuffer = ByteBuffer.wrap(Uint8Array.of(1, 2, 3));

        // Action / Assert
        expect(buffer.getShort()).toBe(0x0102);
        expect(() => buffer.getShort()).toThrow(BufferUnderflowException);
        expect(buffer.get()).toBe(3);
        expect(() => buffer.get()).toThrow(BufferUnderflowException);
        expect(buffer.position()).toBe(3);
    });
});
