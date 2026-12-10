// Translation of cpp/base/src/test/vsdk/toolkit/common/memoryManagement/HeapArrayAllocatorTest.cpp
import { describe, expect, it } from "vitest";
import { HeapArrayAllocator } from "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.js";

/**
The tests of HeapArrayAllocator. Each call returns a new typed array, where
C++ fills the list it is given. A negative length throws RangeError here, as
Java's `new double[length]` throws, so the negative length of the C++ test,
that gives an empty list there, is not tested.
*/
describe("HeapArrayAllocatorTest", () => {
    it("TheArraysComeFilledWithZeros", () => {
        // 1. Arrange
        const allocator = HeapArrayAllocator.getInstance();

        // Action
        const bytes = allocator.allocateUint8(5);
        const doubles = allocator.allocateFloat64(3);
        const ints = allocator.allocateInt32(4);
        const unsignedInts = allocator.allocateUint32(2);
        const floats = allocator.allocateFloat32(6);
        const buffer = allocator.allocateUint8Buffer(256 * 256 * 4 + 3);

        // Assert
        expect(bytes.length).toBe(5);
        for (let i = 0; i < bytes.length; i++) {
            expect(bytes[i]).toBe(0);
        }
        expect(doubles.length).toBe(3);
        expect(doubles[0]).toBe(0.0);
        expect(doubles[2]).toBe(0.0);
        expect(ints.length).toBe(4);
        expect(ints[3]).toBe(0);
        expect(unsignedInts.length).toBe(2);
        expect(unsignedInts[1]).toBe(0);
        expect(floats.length).toBe(6);
        expect(floats[5]).toBe(0.0);
        expect(buffer.length).toBe(256 * 256 * 4 + 3);
        let nonZero = 0;
        for (let i = 0; i < buffer.length; i++) {
            if (buffer[i] !== 0) {
                nonZero++;
            }
        }
        expect(nonZero).toBe(0);
    });

    it("AZeroLengthGivesAnEmptyArray", () => {
        // 1. Arrange
        const allocator = HeapArrayAllocator.getInstance();

        // Action
        const bytes = allocator.allocateUint8Buffer(0);
        const ints = allocator.allocateInt32(0);

        // Assert
        expect(bytes.length).toBe(0);
        expect(ints.length).toBe(0);
    });
});
