import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Integer } from "java/lang/Integer.js";
import { Random } from "java/util/Random.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";

describe("RangedArrayTest", () => {
    it("DefaultConstructor", () => {
        const array = new RangedArrayOfInts();

        expect(array.getLength()).toBe(0);
        expect(array.isEmpty()).toBe(true);
        expect(array.getLower()).toBe(1);
        expect(array.getUpper()).toBe(0);
    });

    it("EmptyRanges", () => {
        const array = new RangedArrayOfInts();

        let count = 0;
        for (let index = array.getLower(); index <= array.getUpper(); index++) {
            count++;
        }
        expect(count).toBe(0);
    });

    it("ConstructorWithBounds", () => {
        // Test constructor with explicit bounds
        const array = new RangedArrayOfInts(1, 5);
        expect(array.size()).toBe(5);
        expect(array.getLower()).toBe(1);
        expect(array.getUpper()).toBe(5);
    });

    it("ConstructorWithSizeTUpperUsesBounds", () => {
        const upper = 3;
        const array = new RangedArrayOfInts(1, upper);

        expect(array.isDeletable()).toBe(true);
        expect(array.size()).toBe(3);
        expect(array.getLower()).toBe(1);
        expect(array.getUpper()).toBe(3);

        array.setValue(1, 10);
        array.setValue(2, 20);
        array.setValue(3, 30);

        expect(array.getValue(1)).toBe(10);
        expect(array.getValue(2)).toBe(20);
        expect(array.getValue(3)).toBe(30);
    });

    it("ReferenceSizeConstructorRequiresExplicitBufferPolicy", () => {
        const buffer = Int32Array.of(1, 2, 3);

        const view = new RangedArrayOfInts(buffer, 3);
        expect(view.isDeletable()).toBe(false);
        expect(view.getLower()).toBe(0);
        expect(view.getUpper()).toBe(2);
        expect(view.getData()).toBe(buffer);
        view.setAt(1, 20);
        expect(buffer[1]!).toBe(20);

        const owned = new RangedArrayOfInts(view);
        expect(owned.isDeletable()).toBe(true);
        expect(owned.getLower()).toBe(0);
        expect(owned.getUpper()).toBe(2);
        expect(owned.getData()).not.toBe(buffer);
    });

    it("ConstructorWithNegativeBounds", () => {
        // Test constructor with negative bounds
        const array = new RangedArrayOfInts(-3, 2);
        expect(array.size()).toBe(6);
        expect(array.getLower()).toBe(-3);
        expect(array.getUpper()).toBe(2);
    });

    it("AssignmentValue", () => {
        const array = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        // Verify values
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            expect(i * 10).toBe(array.getValue(i));
        }
    });

    it("CopyConstructor", () => {
        const array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (let i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Copy construct
        const array2 = new RangedArrayOfInts(array1);

        // Verify copy
        expect(array1.getLength()).toBe(array2.getLength());
        expect(array1.getLower()).toBe(array2.getLower());
        expect(array1.getUpper()).toBe(array2.getUpper());

        for (let i = array1.getLower(); i <= array1.getUpper(); i++) {
            expect(array1.getValue(i)).toBe(array2.getValue(i));
        }

        // Modify original to ensure deep copy
        array1.setValue(3, 999);
        expect(array1.getValue(3)).not.toBe(array2.getValue(3));
    });

    it("ValueAccess", () => {
        const array = new RangedArrayOfInts(1, 5);

        // Set values
        for (let i = 1; i <= 5; i++) {
            array.setValue(i, i * 10);
        }

        // Check values
        for (let i = 1; i <= 5; i++) {
            expect(i * 10).toBe(array.getValue(i));
            expect(i * 10).toBe(array.getValue(i));
        }
    });

    it("ChangeValueAccess", () => {
        const array = new RangedArrayOfInts(1, 5);

        // Set values using changeValue
        for (let i = 1; i <= 5; i++) {
            array.setValue(i, i * 10);
        }

        // Check values
        for (let i = 1; i <= 5; i++) {
            expect(i * 10).toBe(array.getValue(i));
        }

        // Modify values through references
        for (let i = 1; i <= 5; i++) {
            array.setValue(i, array.getValue(i) + 5);
        }

        // Check modified values
        for (let i = 1; i <= 5; i++) {
            expect(i * 10 + 5).toBe(array.getValue(i));
        }
    });

    it("AssignmentOperator", () => {
        const array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (let i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Test assignment
        const array2 = new RangedArrayOfInts(11, 15);
        array2.assign(array1);

        // Verify assignment result
        expect(array1.getLength()).toBe(array2.getLength());
        expect(array1.getLower()).toBe(array2.getLower());
        expect(array1.getUpper()).toBe(array2.getUpper());

        for (let i = array1.getLower(); i <= array1.getUpper(); i++) {
            expect(array1.getValue(i)).toBe(array2.getValue(i));
        }
    });

    it("AssignmentOperatorDifferentSize", () => {
        const array1 = new RangedArrayOfInts(5, 8);
        for (let index = array1.getLower(); index <= array1.getUpper(); index++) {
            array1.setValue(index, index * 10);
        }

        const array2 = new RangedArrayOfInts(1, 2);
        array2.assign(array1);

        expect(array2.getLength()).toBe(4);
        expect(array2.getLower()).toBe(5);
        expect(array2.getUpper()).toBe(8);
        for (let index = array1.getLower(); index <= array1.getUpper(); index++) {
            expect(array1.getValue(index)).toBe(array2.getValue(index));
        }
    });

    it("AssignmentOperatorReusesSameSizeOwnedStorage", () => {
        const array = new RangedArrayOfInts(1, 6);
        const initialData = array.getData();

        const source = new RangedArrayOfInts(20, 25);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        expect(array.getData()).toBe(initialData);
        expect(array.getLower()).toBe(20);
        expect(array.getUpper()).toBe(25);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            expect(source.getValue(index)).toBe(array.getValue(index));
        }
    });

    it("AssignmentOperatorReusesSameSizeExternalBuffer", () => {
        const buffer = Int32Array.of(0, 0, 0);

        const array = new RangedArrayOfInts(buffer, 3);
        const source = new RangedArrayOfInts(7, 9);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        expect(array.isDeletable()).toBe(false);
        expect(array.getLower()).toBe(7);
        expect(array.getUpper()).toBe(9);
        expect(buffer[0]!).toBe(70);
        expect(buffer[1]!).toBe(80);
        expect(buffer[2]!).toBe(90);
    });

    it("AssignmentOperatorDetachesDifferentSizeExternalBuffer", () => {
        const buffer = Int32Array.of(1, 2, 3);

        const array = new RangedArrayOfInts(buffer, 3);
        const source = new RangedArrayOfInts(7, 10);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        expect(array.isDeletable()).toBe(true);
        expect(array.getData()).not.toBe(buffer);
        expect(array.getLower()).toBe(7);
        expect(array.getUpper()).toBe(10);
        expect(buffer[0]!).toBe(1);
        expect(buffer[1]!).toBe(2);
        expect(buffer[2]!).toBe(3);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            expect(source.getValue(index)).toBe(array.getValue(index));
        }
    });

    it("AssignmentOperatorEmptySource", () => {
        const array = new RangedArrayOfInts(1, 5);
        const empty = new RangedArrayOfInts();

        array.assign(empty);

        expect(array.getLength()).toBe(0);
        expect(array.getLower()).toBe(1);
        expect(array.isEmpty()).toBe(true);
    });

    it("CopyValuesPreservesBounds", () => {
        const source = new RangedArrayOfInts(1, 5);
        for (let index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        const array = new RangedArrayOfInts(11, 15);
        array.copyValues(source);

        expect(array.getLower()).toBe(11);
        expect(array.getUpper()).toBe(15);
        for (let index = 0; index < array.getLength(); index++) {
            expect(source.getValue(source.getLower() + index)).toBe(array.getValue(array.getLower() + index));
        }
    });

    it("CopyValuesDifferentSize", () => {
        const array = new RangedArrayOfInts(1, 5);
        const source = new RangedArrayOfInts(1, 4);
        if (RangedArrayOfInts.CHECKED) {
            expect(() => array.copyValues(source)).toThrow(IllegalArgumentException);
        }
    });

    it("Move", () => {
        const array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (let i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Test Move method
        const array2 = new RangedArrayOfInts(11, 15);
        array2.move(array1);

        // Verify move result
        expect(array2.getLength()).toBe(5);
        expect(array2.getLower()).toBe(1);
        expect(array2.getUpper()).toBe(5);

        // Original array is not keep referencing the same data
        expect(array1.getLength()).toBe(0);
        expect(array1.getLower()).toBe(1);
    });

    it("Init", () => {
        const array = new RangedArrayOfInts(1, 5);

        // Test Init method
        array.init(42);

        // Verify all values initialized
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            expect(array.getValue(i)).toBe(42);
        }
    });

    it("SetValue", () => {
        const array = new RangedArrayOfInts(1, 5);

        // Test setValue method
        array.setValue(3, 123);

        // Verify value set
        expect(array.getValue(3)).toBe(123);
    });

    it("FirstLast", () => {
        const array = new RangedArrayOfInts(5, 10);

        array.setValue(5, 55);
        array.setValue(10, 1010);

        // Test First and Last methods
        expect(array.getFirst()).toBe(55);
        expect(array.getLast()).toBe(1010);

        // Change First and Last
        array.setFirst(555);
        array.setLast(10101);

        expect(array.getFirst()).toBe(555);
        expect(array.getLast()).toBe(10101);
    });

    it("STLIteration", () => {
        const array = new RangedArrayOfInts(1, 5);
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        const firstPosition = array.getPosition(array.getLower());
        let index = 1;
        for (const value of array.getData().subarray(firstPosition, firstPosition + array.size())) {
            expect(value).toBe(index * 10);
            index++;
        }
        expect(index).toBe(6);
    });

    it("Resize", () => {
        const array = new RangedArrayOfInts(1, 5);
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        // Test Resize method - increasing size
        array.resize(1, 10, true);

        // Check new size
        expect(array.getLength()).toBe(10);
        expect(array.getLower()).toBe(1);
        expect(array.getUpper()).toBe(10);

        // Verify original data preserved
        for (let i = 1; i <= 5; i++) {
            expect(i * 10).toBe(array.getValue(i));
        }

        // Test Resize method - decreasing size
        const array2 = new RangedArrayOfInts(1, 10);
        for (let i = array2.getLower(); i <= array2.getUpper(); i++) {
            array2.setValue(i, i * 10);
        }

        array2.resize(1, 5, true);

        // Check new size
        expect(array2.getLength()).toBe(5);
        expect(array2.getLower()).toBe(1);
        expect(array2.getUpper()).toBe(5);

        // Verify original data preserved
        for (let i = 1; i <= 5; i++) {
            expect(i * 10).toBe(array2.getValue(i));
        }
    });

    it("ChangeValue", () => {
        const array = new RangedArrayOfInts(1, 5);
        array.init(42);

        // Test changeValue method
        array.setValue(3, 123);

        // Verify value changed
        expect(array.getValue(3)).toBe(123);

        // Verify other values unchanged
        expect(array.getValue(1)).toBe(42);
        expect(array.getValue(2)).toBe(42);
        expect(array.getValue(4)).toBe(42);
        expect(array.getValue(5)).toBe(42);
    });

    it("IteratorAccess", () => {
        const array = new RangedArrayOfInts(1, 5);
        for (let i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        const firstPosition = array.getPosition(array.getLower());
        let index = 1;
        for (const value of array.getData().subarray(firstPosition, firstPosition + array.size())) {
            expect(value).toBe(index * 10);
            index++;
        }
        expect(index).toBe(6);
    });

    it("STLAlgorithmCompatibility_MinMax", () => {
        const size = 100;
        const array = new RangedArrayOfInts(1, size);
        const vector = new Int32Array(size);
        const generator = new Random(1); // Fixed seed for reproducible tests
        for (let index = 1; index <= size; index++) {
            const value = generator.nextInt(2147483647);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        const firstPosition = array.getPosition(1);
        const values = array.getData().subarray(firstPosition, firstPosition + size);

        expect(Math.min(...values)).toBe(Math.min(...vector));
        expect(Math.max(...values)).toBe(Math.max(...vector));
    });

    it("STLAlgorithmCompatibility_Replace", () => {
        const size = 100;
        const array = new RangedArrayOfInts(1, size);
        const vector = new Int32Array(size);
        const generator = new Random(1); // Fixed seed for reproducible tests
        for (let index = 1; index <= size; index++) {
            const value = generator.nextInt(2147483647);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        const firstPosition = array.getPosition(1);
        const targetValue = vector[size - 1]!;
        const newValue = -1;
        for (let offset = 0; offset < size; offset++) {
            if (array.getData()[firstPosition + offset]! === targetValue) {
                array.getData()[firstPosition + offset] = newValue;
            }
            if (vector[offset]! === targetValue) {
                vector[offset] = newValue;
            }
        }

        for (let index = 1; index <= size; index++) {
            expect(array.getValue(index)).toBe(vector[index - 1]!);
        }
    });

    it("STLAlgorithmCompatibility_Sort", () => {
        const size = 100;
        const array = new RangedArrayOfInts(1, size);
        const vector = new Int32Array(size);
        const generator = new Random(1); // Fixed seed for reproducible tests
        for (let index = 1; index <= size; index++) {
            const value = generator.nextInt(2147483647);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        const firstPosition = array.getPosition(1);
        array
            .getData()
            .subarray(firstPosition, firstPosition + size)
            .sort();
        vector.sort();

        for (let index = 1; index <= size; index++) {
            expect(array.getValue(index)).toBe(vector[index - 1]!);
        }
    });

    // ============================================================================
    // Zero-based construction
    // ============================================================================
    it("SizeConstructor_AllocatesCorrectly", () => {
        const size = 10;
        const array = new RangedArrayOfInts(size);

        expect(size).toBe(array.size());
        expect(array.getLower()).toBe(0);
        expect(size - 1).toBe(array.getUpper());
        expect(array.isEmpty()).toBe(false);
        expect(array.isDeletable()).toBe(true);
    });

    it("SizeConstructor_ZeroSize", () => {
        const array = new RangedArrayOfInts(0);

        expect(array.size()).toBe(0);
        expect(array.isEmpty()).toBe(true);
    });

    it("SizeConstructor_AtAccess", () => {
        const size = 5;
        const array = new RangedArrayOfInts(size);

        for (let i = 0; i < size; i++) {
            array.setAt(i, i * 10);
        }

        for (let i = 0; i < size; i++) {
            expect(i * 10).toBe(array.at(i));
        }
    });

    it("SizeConstructor_IteratorAccess", () => {
        const size = 6;
        const array = new RangedArrayOfInts(size);

        let fill = 0;
        for (let index = 0; index < array.size(); index++) {
            array.setAt(index, fill++);
        }

        let check = 0;
        for (let index = 0; index < array.size(); index++) {
            expect(array.at(index)).toBe(check++);
        }
        expect(check).toBe(size);
    });

    it("SizeConstructor_LegacyValueOperator", () => {
        // When the lower bound is 0, getValue(i) also works 0-based
        const size = 4;
        const array = new RangedArrayOfInts(size);
        for (let i = 0; i < size; i++) {
            array.setValue(i, i + 100);
        }
        for (let i = 0; i < size; i++) {
            expect(i + 100).toBe(array.getValue(i));
        }
    });

    it("SizeConstructor_BufferReuse_NotOwner", () => {
        const buf = Int32Array.of(10, 20, 30, 40, 50, 60, 70, 80);
        const array = new RangedArrayOfInts(buf, 8);

        expect(array.isDeletable()).toBe(false);
        expect(array.size()).toBe(8);
        expect(array.getLower()).toBe(0);
        expect(array.getUpper()).toBe(7);
    });

    it("SizeConstructor_BufferReuse_DataPreserved", () => {
        const buf = Int32Array.of(1, 2, 3, 4, 5);
        const array = new RangedArrayOfInts(buf, 5);

        for (let i = 0; i < 5; i++) {
            expect(i + 1).toBe(array.at(i));
        }
    });

    it("SizeConstructor_BufferReuse_WritesGoToBuffer", () => {
        const buf = Int32Array.of(0, 0, 0, 0);
        {
            const array = new RangedArrayOfInts(buf, 4);
            for (let i = 0; i < 4; i++) {
                array.setAt(i, i + 7);
            }
        }
        // After array goes out of scope, buffer should still hold written values
        for (let i = 0; i < 4; i++) {
            expect(i + 7).toBe(buf[i]!);
        }
    });

    it("SizeConstructor_StdVectorBufferReuse", () => {
        const vector = Int32Array.of(1, 2, 3, 4);
        const array = new RangedArrayOfInts(vector, vector.length);

        expect(array.isDeletable()).toBe(false);
        expect(array.size()).toBe(vector.length);
        array.setAt(2, 30);
        expect(vector[2]!).toBe(30);
    });

    it("SizeConstructor_Resize_Grow", () => {
        const array = new RangedArrayOfInts(3);
        array.setAt(0, 10);
        array.setAt(1, 20);
        array.setAt(2, 30);

        array.resize(5, true);

        expect(array.size()).toBe(5);
        expect(array.at(0)).toBe(10);
        expect(array.at(1)).toBe(20);
        expect(array.at(2)).toBe(30);
    });

    it("SizeConstructor_Resize_Shrink", () => {
        const array = new RangedArrayOfInts(5);
        for (let i = 0; i < 5; i++) {
            array.setAt(i, i);
        }

        array.resize(3, true);

        expect(array.size()).toBe(3);
        expect(array.at(0)).toBe(0);
        expect(array.at(1)).toBe(1);
        expect(array.at(2)).toBe(2);
    });

    it("SizeConstructor_Resize_NoData", () => {
        const array = new RangedArrayOfInts(4);
        array.setAt(0, 99);

        array.resize(6, false);

        expect(array.size()).toBe(6);
        expect(array.isDeletable()).toBe(true);
    });

    it("SizeConstructor_MoveSemantics", () => {
        const anSrc = new RangedArrayOfInts(3);
        anSrc.setAt(0, 1);
        anSrc.setAt(1, 2);
        anSrc.setAt(2, 3);

        const anDst = new RangedArrayOfInts();
        anDst.move(anSrc);

        expect(anDst.size()).toBe(3);
        expect(anDst.at(0)).toBe(1);
        expect(anDst.at(1)).toBe(2);
        expect(anDst.at(2)).toBe(3);
        expect(anSrc.size()).toBe(0);
        expect(anSrc.isEmpty()).toBe(true);
    });

    it("InclusiveIntegerBounds", () => {
        const min = Integer.MIN_VALUE;
        const max = 2147483647;
        expect(RangedArrayOfInts.getRangeSize(min, min + 2)).toBe(3);
        expect(RangedArrayOfInts.getRangeSize(max - 2, max)).toBe(3);
        expect(RangedArrayOfInts.getRangeSize(-2, 2)).toBe(5);
        expect(RangedArrayOfInts.getRangeSize(5, 4)).toBe(0);
    });
});
