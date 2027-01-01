import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Integer } from "java/lang/Integer.js";
import { RangedArray2DOfInts } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfInts.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";

describe("RangedArray2DTest", () => {
    // --- Constructor Tests ---
    it("DefaultConstructor", () => {
        const array = new RangedArray2DOfInts();
        expect(array.getLength()).toBe(0);
        expect(array.getNumberOfRows()).toBe(0);
        expect(array.getNumberOfColumns()).toBe(0);
    });

    it("ConstructorWithBounds", () => {
        const array = new RangedArray2DOfInts(1, 5, 1, 10);
        expect(array.getLength()).toBe(50);
        expect(array.getNumberOfRows()).toBe(5);
        expect(array.getNumberOfColumns()).toBe(10);
        expect(array.getLowerRow()).toBe(1);
        expect(array.getUpperRow()).toBe(5);
        expect(array.getLowerCol()).toBe(1);
        expect(array.getUpperCol()).toBe(10);
    });

    it("ConstructorWithNegativeBounds", () => {
        const array = new RangedArray2DOfInts(-2, 2, -5, 5); // 5 rows, 11 cols
        expect(array.getLength()).toBe(55);
        expect(array.getNumberOfRows()).toBe(5);
        expect(array.getNumberOfColumns()).toBe(11);
        expect(array.getLowerRow()).toBe(-2);
        expect(array.getUpperRow()).toBe(2);
        expect(array.getLowerCol()).toBe(-5);
        expect(array.getUpperCol()).toBe(5);
    });

    // --- Data Access and Manipulation ---
    it("ValueAccess", () => {
        const array = new RangedArray2DOfInts(1, 3, 1, 4);
        for (let rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (let colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        for (let rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (let colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                expect(rowIter * 100 + colIter).toBe(array.getValue(rowIter, colIter));
                expect(rowIter * 100 + colIter).toBe(array.getValue(rowIter, colIter));
            }
        }
    });

    it("ChangeValueAccess", () => {
        const array = new RangedArray2DOfInts(0, 2, 0, 3);
        for (let rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (let colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        // Verify initial values
        expect(array.getValue(1, 2)).toBe(102);

        // Modify a value
        array.setValue(1, 2, 999);
        expect(array.getValue(1, 2)).toBe(999);
    });

    it("Init", () => {
        const array = new RangedArray2DOfInts(1, 5, 1, 5);
        array.init(42);
        for (let rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (let colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                expect(array.getValue(rowIter, colIter)).toBe(42);
            }
        }
    });

    // --- Copy and Move Semantics ---
    it("CopyConstructor", () => {
        const array1 = new RangedArray2DOfInts(1, 3, 1, 4);
        array1.init(123);

        const array2 = new RangedArray2DOfInts(array1);

        // Verify dimensions and data are copied
        expect(array1.getLength()).toBe(array2.getLength());
        expect(array1.getNumberOfRows()).toBe(array2.getNumberOfRows());
        expect(array1.getNumberOfColumns()).toBe(array2.getNumberOfColumns());
        expect(array1.getValue(2, 3)).toBe(array2.getValue(2, 3));

        // Modify original to ensure it was a deep copy
        array1.setValue(2, 3, 999);
        expect(array2.getValue(2, 3)).toBe(123);
        expect(array1.getValue(2, 3)).not.toBe(array2.getValue(2, 3));
    });

    it("AssignmentOperator", () => {
        const array1 = new RangedArray2DOfInts(5, 7, 10, 13);
        for (let rowIter = array1.getLowerRow(); rowIter <= array1.getUpperRow(); rowIter++) {
            for (let colIter = array1.getLowerCol(); colIter <= array1.getUpperCol(); colIter++) {
                array1.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        const array2 = new RangedArray2DOfInts(1, 1, 1, 1);
        array2.init(0);

        array2.assign(array1); // Assign

        // Verify dimensions and data are copied
        expect(array1.getNumberOfRows()).toBe(array2.getNumberOfRows());
        expect(array1.getNumberOfColumns()).toBe(array2.getNumberOfColumns());
        expect(array1.getLowerRow()).toBe(array2.getLowerRow());
        expect(array1.getLowerCol()).toBe(array2.getLowerCol());
        expect(array2.getValue(6, 12)).toBe(612);

        // Modify original to ensure it was a deep copy
        array1.setValue(6, 12, 999);
        expect(array2.getValue(6, 12)).toBe(612);
    });

    it("AssignmentOperatorReusesSameSizeOwnedStorage", () => {
        const array = new RangedArray2DOfInts(1, 3, 1, 4);
        const initialData = array.getData();

        const source = new RangedArray2DOfInts(10, 12, 20, 23);
        for (let rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (let colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        expect(array.getData()).toBe(initialData);
        expect(array.getLowerRow()).toBe(10);
        expect(array.getUpperRow()).toBe(12);
        expect(array.getLowerCol()).toBe(20);
        expect(array.getUpperCol()).toBe(23);
        expect(array.getValue(11, 22)).toBe(1122);
    });

    it("AssignmentOperatorReusesSameSizeExternalBuffer", () => {
        const buffer = Int32Array.of(0, 0, 0, 0);

        const array = new RangedArray2DOfInts(buffer, 2, 2);
        const source = new RangedArray2DOfInts(5, 6, 7, 8);
        for (let rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (let colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        expect(array.isDeletable()).toBe(false);
        expect(array.getLowerRow()).toBe(5);
        expect(array.getLowerCol()).toBe(7);
        expect(buffer[0]!).toBe(507);
        expect(buffer[1]!).toBe(508);
        expect(buffer[2]!).toBe(607);
        expect(buffer[3]!).toBe(608);
    });

    it("AssignmentOperatorDetachesDifferentSizeExternalBuffer", () => {
        const buffer = Int32Array.of(1, 2, 3, 4);

        const array = new RangedArray2DOfInts(buffer, 2, 2);
        const source = new RangedArray2DOfInts(5, 6, 7, 9);
        for (let rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (let colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        expect(array.isDeletable()).toBe(true);
        expect(array.getData()).not.toBe(buffer);
        expect(array.getNumberOfRows()).toBe(2);
        expect(array.getNumberOfColumns()).toBe(3);
        expect(array.getLowerRow()).toBe(5);
        expect(array.getLowerCol()).toBe(7);
        expect(buffer[0]!).toBe(1);
        expect(buffer[1]!).toBe(2);
        expect(buffer[2]!).toBe(3);
        expect(buffer[3]!).toBe(4);
        expect(array.getValue(6, 8)).toBe(608);
    });

    it("CopyValuesPreservesBounds", () => {
        const source = new RangedArray2DOfInts(5, 6, 7, 9);
        for (let rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (let colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        const array = new RangedArray2DOfInts(1, 2, 1, 3);
        array.copyValues(source);

        expect(array.getLowerRow()).toBe(1);
        expect(array.getUpperRow()).toBe(2);
        expect(array.getLowerCol()).toBe(1);
        expect(array.getUpperCol()).toBe(3);
        expect(array.getValue(1, 1)).toBe(507);
        expect(array.getValue(2, 3)).toBe(609);
    });

    it("CopyValuesDifferentDimensions", () => {
        const array = new RangedArray2DOfInts(1, 2, 1, 3);
        const source = new RangedArray2DOfInts(1, 3, 1, 2);
        if (RangedArrayOfInts.CHECKED) {
            expect(() => array.copyValues(source)).toThrow(IllegalArgumentException);
        }
    });

    it("MoveConstructor", () => {
        const array1 = new RangedArray2DOfInts(1, 5, 1, 10);
        array1.setValue(3, 7, 123);

        // Move construct
        const array2 = new RangedArray2DOfInts();
        array2.move(array1);

        // Verify new array has the data and dimensions
        expect(array2.getLength()).toBe(50);
        expect(array2.getNumberOfRows()).toBe(5);
        expect(array2.getNumberOfColumns()).toBe(10);
        expect(array2.getLowerRow()).toBe(1);
        expect(array2.getUpperCol()).toBe(10);
        expect(array2.getValue(3, 7)).toBe(123);

        // Verify the moved-from array is empty
        expect(array1.getLength()).toBe(0);
        expect(array1.getNumberOfRows()).toBe(0);
    });

    it("MoveConstructorFromArray1", () => {
        const array1 = new RangedArrayOfInts(1, 6);
        for (let index = 0; index < array1.size(); index++) {
            array1.setAt(index, index + 1);
        }
        const data = array1.getData();

        const array2 = new RangedArray2DOfInts(array1, 1, 2, 1, 3);

        expect(array2.getData()).toBe(data);
        expect(array1.size()).toBe(0);
        expect(array2.isDeletable()).toBe(true);
        expect(array2.getNumberOfRows()).toBe(2);
        expect(array2.getNumberOfColumns()).toBe(3);
        expect(RangedArray2DOfInts.getBeginPosition(1, 2, 1, 3)).toBe(array2.getArray1().getLower());
        expect(array2.getValue(1, 1)).toBe(1);
        expect(array2.getValue(2, 3)).toBe(6);
    });

    it("MoveConstructorFromArray1ZeroBased", () => {
        const array1 = new RangedArrayOfInts(6);
        for (let index = 0; index < array1.size(); index++) {
            array1.setAt(index, index + 1);
        }
        const data = array1.getData();

        const array2 = new RangedArray2DOfInts(array1, 2, 3);

        expect(array2.getData()).toBe(data);
        expect(array1.size()).toBe(0);
        expect(array2.isDeletable()).toBe(true);
        expect(array2.getLowerRow()).toBe(0);
        expect(array2.getLowerCol()).toBe(0);
        expect(array2.getNumberOfRows()).toBe(2);
        expect(array2.getNumberOfColumns()).toBe(3);
        expect(array2.getArray1().getLower()).toBe(0);
        expect(array2.at(0, 0)).toBe(1);
        expect(array2.at(1, 2)).toBe(6);
    });

    it("MoveConstructorFromArray1RejectsWrongSize", () => {
        if (RangedArrayOfInts.CHECKED) {
            const array1 = new RangedArrayOfInts(1, 5);
            expect(() => new RangedArray2DOfInts(array1, 1, 2, 1, 3)).toThrow(IllegalArgumentException);
            expect(array1.size()).toBe(5);
        }
    });

    it("MoveAssignment", () => {
        const array1 = new RangedArray2DOfInts(1, 5, 1, 10);
        array1.setValue(3, 7, 123);

        const array2 = new RangedArray2DOfInts();
        array2.move(array1);

        // Verify new array has the data and dimensions
        expect(array2.getLength()).toBe(50);
        expect(array2.getNumberOfRows()).toBe(5);
        expect(array2.getValue(3, 7)).toBe(123);

        // Verify the moved-from array is empty
        expect(array1.getLength()).toBe(0);
    });

    // --- Resizing and Re-indexing ---
    it("Resize", () => {
        const array = new RangedArray2DOfInts(1, 4, 1, 5); // 4x5 array
        for (let rowIter = 1; rowIter <= 4; rowIter++) {
            for (let colIter = 1; colIter <= 5; colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        // Resize to be larger, keeping data
        array.resize(0, 5, 0, 6, true); // New size 6x7

        // Verify new dimensions
        expect(array.getNumberOfRows()).toBe(6);
        expect(array.getNumberOfColumns()).toBe(7);
        expect(array.getLowerRow()).toBe(0);
        expect(array.getUpperCol()).toBe(6);

        // Verify original data is preserved in the correct locations
        for (let rowIter = 0; rowIter <= 3; rowIter++) {
            for (let colIter = 0; colIter <= 4; colIter++) {
                expect((rowIter + 1) * 100 + (colIter + 1)).toBe(array.getValue(rowIter, colIter));
            }
        }
    });

    it("ReIndex_UpdateBounds", () => {
        const array = new RangedArray2DOfInts(1, 5, 1, 10); // 5x10 array

        // Test updating lower bounds
        array.updateLowerRow(0);
        array.updateLowerCol(0);
        expect(array.getLowerRow()).toBe(0);
        expect(array.getUpperRow()).toBe(4); // 0 + 5 - 1
        expect(array.getLowerCol()).toBe(0);
        expect(array.getUpperCol()).toBe(9); // 0 + 10 - 1
        expect(array.getNumberOfRows()).toBe(5); // Size should not change
        expect(array.getNumberOfColumns()).toBe(10);

        // Test updating upper bounds (which shifts the lower bounds)
        array.updateUpperRow(10); // Request upper row to be 10
        array.updateUpperCol(20); // Request upper col to be 20
        expect(array.getUpperRow()).toBe(10);
        expect(array.getUpperCol()).toBe(20);
        expect(array.getLowerRow()).toBe(6); // Lower is now 10 - 5 + 1
        expect(array.getLowerCol()).toBe(11); // Lower is now 20 - 10 + 1
        expect(array.getNumberOfRows()).toBe(5); // Size should not change
        expect(array.getNumberOfColumns()).toBe(10);
    });

    // --- Iteration ---
    it("STLIteration", () => {
        const array = new RangedArray2DOfInts(1, 2, 1, 3); // 2x3 array
        for (let rowIter = 1; rowIter <= 2; rowIter++) {
            for (let colIter = 1; colIter <= 3; colIter++) {
                array.setValue(rowIter, colIter, rowIter * 10 + colIter); // 11, 12, 13, 21, 22, 23
            }
        }

        const expectedValues = Int32Array.of(11, 12, 13, 21, 22, 23);
        const firstPosition = array.getPosition(1, 1);
        for (let index = 0; index < array.size(); index++) {
            expect(array.getData()[firstPosition + index]!).toBe(expectedValues[index]!);
        }
        expect(array.size()).toBe(6);
        expect(
            array
                .getData()
                .subarray(firstPosition, firstPosition + array.size())
                .reduce((total, value) => total + value, 0),
        ).toBe(102);

        for (let index = 0; index < array.size(); index++) {
            array.getData()[firstPosition + index]! += 1;
        }
        expect(array.getValue(1, 1)).toBe(12);
        expect(array.getValue(2, 3)).toBe(24);
    });

    it("ResizeWithTrim_PreservesElementPositions", () => {
        // Fill a 5x4 array with values encoding (row, col) position.
        const array = new RangedArray2DOfInts(1, 5, 1, 4);
        for (let row = 1; row <= 5; row++) {
            for (let col = 1; col <= 4; col++) {
                array.setValue(row, col, row * 100 + col);
            }
        }

        // Shrink rows (5x4 -> 3x4): only rows 1-3 should be preserved.
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 3, 1, 4, true);
            expect(copy.getNumberOfRows()).toBe(3);
            expect(copy.getNumberOfColumns()).toBe(4);
            for (let row = 1; row <= 3; row++) {
                for (let col = 1; col <= 4; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }

        // Shrink columns (5x4 -> 5x2): only cols 1-2 should be preserved.
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 5, 1, 2, true);
            expect(copy.getNumberOfRows()).toBe(5);
            expect(copy.getNumberOfColumns()).toBe(2);
            for (let row = 1; row <= 5; row++) {
                for (let col = 1; col <= 2; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }

        // Shrink both (5x4 -> 3x2): common sub-matrix [1..3, 1..2].
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 3, 1, 2, true);
            expect(copy.getNumberOfRows()).toBe(3);
            expect(copy.getNumberOfColumns()).toBe(2);
            for (let row = 1; row <= 3; row++) {
                for (let col = 1; col <= 2; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }

        // Grow both (5x4 -> 7x6): original data preserved, new area is default.
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 7, 1, 6, true);
            expect(copy.getNumberOfRows()).toBe(7);
            expect(copy.getNumberOfColumns()).toBe(6);
            for (let row = 1; row <= 5; row++) {
                for (let col = 1; col <= 4; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }
    });

    it("ResizeWithTrim_NonUnitLowerBounds", () => {
        // Array with non-1 lower bounds: rows [3..5], cols [10..12].
        const array = new RangedArray2DOfInts(3, 5, 10, 12);
        for (let row = 3; row <= 5; row++) {
            for (let col = 10; col <= 12; col++) {
                array.setValue(row, col, row * 100 + col);
            }
        }

        // Shrink rows, keep cols: [3..4, 10..12].
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 4, 10, 12, true);
            expect(copy.getNumberOfRows()).toBe(2);
            expect(copy.getNumberOfColumns()).toBe(3);
            for (let row = 3; row <= 4; row++) {
                for (let col = 10; col <= 12; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }

        // Grow both: [3..7, 10..14].
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 7, 10, 14, true);
            expect(copy.getNumberOfRows()).toBe(5);
            expect(copy.getNumberOfColumns()).toBe(5);
            for (let row = 3; row <= 5; row++) {
                for (let col = 10; col <= 12; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }

        // Same dimensions (no-op optimization): [3..5, 10..12].
        {
            const copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 5, 10, 12, true);
            expect(copy.getNumberOfRows()).toBe(3);
            expect(copy.getNumberOfColumns()).toBe(3);
            for (let row = 3; row <= 5; row++) {
                for (let col = 10; col <= 12; col++) {
                    expect(row * 100 + col).toBe(copy.getValue(row, col));
                }
            }
        }
    });

    it("Resize_FromEmpty", () => {
        // Default-constructed (empty) array resized with data copy should not crash.
        const empty = new RangedArray2DOfInts();
        expect(empty.getNumberOfRows()).toBe(0);
        expect(empty.getNumberOfColumns()).toBe(0);

        // Resize with copy (from empty -- nothing to copy, but must not dereference null).
        empty.resize(1, 3, 1, 2, true);
        expect(empty.getNumberOfRows()).toBe(3);
        expect(empty.getNumberOfColumns()).toBe(2);

        // resizeWithTrim from empty.
        const empty2 = new RangedArray2DOfInts();
        empty2.resizeWithTrim(1, 2, 1, 4, true);
        expect(empty2.getNumberOfRows()).toBe(2);
        expect(empty2.getNumberOfColumns()).toBe(4);
    });

    it("Resize_SameSizeNewBounds", () => {
        // When dimensions are unchanged but lower bounds change,
        // the Array1 lower bound must also be updated.
        const array = new RangedArray2DOfInts(1, 3, 1, 3);
        for (let row = 1; row <= 3; row++) {
            for (let col = 1; col <= 3; col++) {
                array.setValue(row, col, row * 10 + col);
            }
        }

        // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
        array.resizeWithTrim(5, 7, 10, 12, true);
        expect(array.getNumberOfRows()).toBe(3);
        expect(array.getNumberOfColumns()).toBe(3);

        // Data should be preserved with new indices.
        for (let row = 5; row <= 7; row++) {
            for (let col = 10; col <= 12; col++) {
                expect((row - 4) * 10 + (col - 9)).toBe(array.getValue(row, col));
            }
        }
    });

    it("Resize_ChangeShapeSameSize", () => {
        // This test checks for data scrambling when resizing to a different shape
        // with the same total number of elements.
        const array = new RangedArray2DOfInts(1, 4, 1, 6); // 4x6 = 24 elements
        let expectedValue = 0;
        for (let rowIter = 1; rowIter <= 4; rowIter++) {
            for (let colIter = 1; colIter <= 6; colIter++) {
                array.setValue(rowIter, colIter, expectedValue++);
            }
        }

        // Resize to 6x4 (24 elements), copying data
        array.resize(1, 6, 1, 4, true);

        // Verify new dimensions
        expect(array.getNumberOfRows()).toBe(6);
        expect(array.getNumberOfColumns()).toBe(4);
        expect(array.getLength()).toBe(24);

        // Verify the common 4x4 sub-matrix was not scrambled.
        // This will fail if the copy logic in Resize is incorrect.
        for (let elemInd = array.getArray1().getLower(); elemInd < array.getArray1().getLower() + 16; elemInd++) {
            expect(elemInd - array.getArray1().getLower()).toBe(array.getArray1().getValue(elemInd));
        }
    });

    it("ReIndex_Interference", () => {
        // This test explicitly verifies that updateUpperRow modifies the getLowerRow,
        // showing how the separate update methods can interfere with each other.
        const array = new RangedArray2DOfInts(1, 10, 1, 1); // A 10x1 array
        const initialNbRows = array.getNumberOfRows();

        // 1.0 User sets a new lower bound.
        array.updateLowerRow(5);
        expect(array.getLowerRow()).toBe(5);
        expect(array.getUpperRow()).toBe(14); // Upper bound is now 5 + 10 - 1

        // 2.0 User then sets a new upper bound, expecting the lower bound to stay at 5.
        array.updateUpperRow(12);

        // 3.0 Verify the final state.
        expect(array.getUpperRow()).toBe(12); // The upper bound is set as requested.

        // Verify that the lower bound was changed to accommodate the new upper bound,
        // undoing the previous call to updateLowerRow.
        expect(array.getLowerRow()).toBe(3); // Lower bound is now 12 - 10 + 1 = 3
        expect(array.getLowerRow()).not.toBe(5); // It is no longer 5.

        // The total number of rows should never change during these operations.
        expect(initialNbRows).toBe(array.getNumberOfRows());
    });

    it("Resize_SameSizeNewBounds_Linear", () => {
        // Test resize() (linear copy) with same dimensions but shifted bounds.
        const array = new RangedArray2DOfInts(1, 3, 1, 3);
        for (let row = 1; row <= 3; row++) {
            for (let col = 1; col <= 3; col++) {
                array.setValue(row, col, row * 10 + col);
            }
        }

        // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
        array.resize(5, 7, 10, 12, true);
        expect(array.getNumberOfRows()).toBe(3);
        expect(array.getNumberOfColumns()).toBe(3);

        // Data should be preserved with new indices.
        for (let row = 5; row <= 7; row++) {
            for (let col = 10; col <= 12; col++) {
                expect((row - 4) * 10 + (col - 9)).toBe(array.getValue(row, col));
            }
        }
    });

    it("Resize_NoCopy", () => {
        // Test resize(..., false) re-allocates without copying data.
        const array = new RangedArray2DOfInts(1, 3, 1, 4);
        array.init(42);

        // Resize without copy to different dimensions.
        array.resize(1, 5, 1, 2, false);
        expect(array.getNumberOfRows()).toBe(5);
        expect(array.getNumberOfColumns()).toBe(2);

        // Resize without copy to same dimensions (no-op for allocation, but bounds may differ).
        array.init(7);
        array.resize(10, 14, 20, 21, false);
        expect(array.getNumberOfRows()).toBe(5);
        expect(array.getNumberOfColumns()).toBe(2);
        expect(array.getLowerRow()).toBe(10);
        expect(array.getLowerCol()).toBe(20);
    });

    it("ResizeWithTrim_GrowPreservesOldRegion", () => {
        // Verify that the preserved sub-matrix is intact after growing.
        // New (uncopied) elements are uninitialized for POD types, so only
        // the old region is checked.
        const array = new RangedArray2DOfInts(1, 2, 1, 2);
        array.init(99);

        // Grow from 2x2 to 4x3.
        array.resizeWithTrim(1, 4, 1, 3, true);
        expect(array.getNumberOfRows()).toBe(4);
        expect(array.getNumberOfColumns()).toBe(3);

        // Old 2x2 region should be preserved.
        for (let row = 1; row <= 2; row++) {
            for (let col = 1; col <= 2; col++) {
                expect(array.getValue(row, col)).toBe(99);
            }
        }
    });

    // ============================================================================
    // Zero-based construction
    // ============================================================================
    it("SizeConstructor_AllocatesCorrectly", () => {
        const nbRows = 3;
        const nbCols = 4;
        const array = new RangedArray2DOfInts(nbRows, nbCols);

        expect(nbRows).toBe(array.getNumberOfRows());
        expect(nbCols).toBe(array.getNumberOfColumns());
        expect(nbRows * nbCols).toBe(array.size());
        expect(array.getLowerRow()).toBe(0);
        expect(array.getLowerCol()).toBe(0);
        expect(nbRows - 1).toBe(array.getUpperRow());
        expect(nbCols - 1).toBe(array.getUpperCol());
        expect(array.isDeletable()).toBe(true);
    });

    it("SizeConstructor_AtAccess", () => {
        const nbRows = 3;
        const nbCols = 5;
        const array = new RangedArray2DOfInts(nbRows, nbCols);

        for (let row = 0; row < nbRows; row++) {
            for (let col = 0; col < nbCols; col++) {
                array.setAt(row, col, row * 100 + col);
            }
        }

        for (let row = 0; row < nbRows; row++) {
            for (let col = 0; col < nbCols; col++) {
                expect(row * 100 + col).toBe(array.at(row, col));
            }
        }
    });

    it("SizeConstructor_LegacyOperatorZeroBased", () => {
        // When the lower bounds are 0, getValue(row, col) is also 0-based
        const array = new RangedArray2DOfInts(2, 3);
        array.setValue(0, 0, 1);
        array.setValue(0, 1, 2);
        array.setValue(1, 2, 9);

        expect(array.at(0, 0)).toBe(1);
        expect(array.at(0, 1)).toBe(2);
        expect(array.at(1, 2)).toBe(9);
    });

    it("SizeConstructor_BufferReuse_NotOwner", () => {
        const buf = Int32Array.of(1, 2, 3, 4, 5, 6);
        const array = new RangedArray2DOfInts(buf, 2, 3);

        expect(array.isDeletable()).toBe(false);
        expect(array.getNumberOfRows()).toBe(2);
        expect(array.getNumberOfColumns()).toBe(3);
        expect(array.getLowerRow()).toBe(0);
        expect(array.getLowerCol()).toBe(0);
    });

    it("SizeConstructor_BufferReuse_DataPreserved", () => {
        // Row-major layout: buf[row * nbCols + col]
        const buf = Int32Array.of(10, 20, 30, 40, 50, 60);
        const array = new RangedArray2DOfInts(buf, 2, 3);

        expect(array.at(0, 0)).toBe(10);
        expect(array.at(0, 1)).toBe(20);
        expect(array.at(0, 2)).toBe(30);
        expect(array.at(1, 0)).toBe(40);
        expect(array.at(1, 1)).toBe(50);
        expect(array.at(1, 2)).toBe(60);
    });

    it("SizeConstructor_Resize_Grow", () => {
        const array = new RangedArray2DOfInts(2, 2);
        array.init(7);

        array.resize(3, 3, true);

        expect(array.getNumberOfRows()).toBe(3);
        expect(array.getNumberOfColumns()).toBe(3);
        // Original 2x2 values (linear copy) should be preserved in first 4 elements
        expect(array.at(0, 0)).toBe(7);
        expect(array.at(0, 1)).toBe(7);
    });

    it("SizeConstructor_Resize_NoData", () => {
        const array = new RangedArray2DOfInts(3, 4);
        array.init(5);

        array.resize(2, 2, false);

        expect(array.getNumberOfRows()).toBe(2);
        expect(array.getNumberOfColumns()).toBe(2);
        expect(array.getLowerRow()).toBe(0);
        expect(array.getLowerCol()).toBe(0);
        expect(array.isDeletable()).toBe(true);
    });

    it("SizeConstructor_ResizeWithTrim_GrowPreserves", () => {
        const array = new RangedArray2DOfInts(2, 2);
        array.init(42);

        array.resizeWithTrim(3, 3, true);

        expect(array.getNumberOfRows()).toBe(3);
        expect(array.getNumberOfColumns()).toBe(3);
        // Original 2x2 corner should be preserved
        for (let row = 0; row < 2; row++) {
            for (let col = 0; col < 2; col++) {
                expect(array.at(row, col)).toBe(42);
            }
        }
    });

    it("WideSignedBoundsPreserveRebaseArithmetic", () => {
        const min = Integer.MIN_VALUE;
        const max = 2147483647;
        const line = new RangedArrayOfInts(min, min + 2);
        line.init(7);
        expect(line.getUpper()).toBe(min + 2);
        line.updateUpperBound(max);
        expect(line.getLower()).toBe(max - 2);
        expect(line.getUpper()).toBe(max);
        expect(line.getValue(max)).toBe(7);
        line.updateUpperBound(min + 2);
        expect(line.getLower()).toBe(min);
        expect(line.getValue(min + 2)).toBe(7);

        const row = min / 2 - 1;
        const shiftedGrid = new RangedArray2DOfInts(row, row, max - 1, max);
        shiftedGrid.init(9);
        expect(shiftedGrid.size()).toBe(2);
        expect(shiftedGrid.getUpperRow()).toBe(row);
        expect(shiftedGrid.getUpperCol()).toBe(max);
        expect(shiftedGrid.getValue(row, max)).toBe(9);
        expect(RangedArray2DOfInts.getBeginPosition(row, row, max - 1, max)).toBe(-4);
        expect(RangedArray2DOfInts.getLastPosition(row, row, max - 1, max)).toBe(-3);

        const grid = new RangedArray2DOfInts(0, 2, 0, 1);
        grid.init(7);
        grid.updateUpperRow(min + 2);
        grid.updateUpperCol(max);
        expect(grid.getLowerRow()).toBe(min);
        expect(grid.getLowerCol()).toBe(max - 1);
        expect(grid.getValue(min + 2, max)).toBe(7);
        grid.updateUpperRow(max);
        grid.updateUpperCol(min + 1);
        expect(grid.getLowerRow()).toBe(max - 2);
        expect(grid.getLowerCol()).toBe(min);
        expect(grid.getValue(max, min)).toBe(7);
    });

    it("EmptyStorageCopyAndMovePreserveDimensions", () => {
        for (const isEmptyRow of [false, true]) {
            const rows = isEmptyRow ? 0 : 3;
            const cols = isEmptyRow ? 3 : 0;
            const source = new RangedArray2DOfInts(rows, cols);
            expect(source.getUpperRow()).toBe(isEmptyRow ? -1 : 2);
            expect(source.getUpperCol()).toBe(isEmptyRow ? 2 : -1);
            const copy = new RangedArray2DOfInts(source);
            expect(copy.getRowSize()).toBe(rows);
            expect(copy.getColSize()).toBe(cols);
            const moved = new RangedArray2DOfInts();
            moved.move(copy);
            expect(moved.getRowSize()).toBe(rows);
            expect(moved.getColSize()).toBe(cols);
        }
    });
});
