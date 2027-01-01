package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class RangedArray2DTest
{
    // --- Constructor Tests ---

    @Test
    void DefaultConstructor()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts();
        assertThat(array.getLength()).isEqualTo(0);
        assertThat(array.getNumberOfRows()).isEqualTo(0);
        assertThat(array.getNumberOfColumns()).isEqualTo(0);
    }

    @Test
    void ConstructorWithBounds()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 5, 1, 10);
        assertThat(array.getLength()).isEqualTo(50);
        assertThat(array.getNumberOfRows()).isEqualTo(5);
        assertThat(array.getNumberOfColumns()).isEqualTo(10);
        assertThat(array.getLowerRow()).isEqualTo(1);
        assertThat(array.getUpperRow()).isEqualTo(5);
        assertThat(array.getLowerCol()).isEqualTo(1);
        assertThat(array.getUpperCol()).isEqualTo(10);
    }

    @Test
    void ConstructorWithNegativeBounds()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(-2, 2, -5, 5); // 5 rows, 11 cols
        assertThat(array.getLength()).isEqualTo(55);
        assertThat(array.getNumberOfRows()).isEqualTo(5);
        assertThat(array.getNumberOfColumns()).isEqualTo(11);
        assertThat(array.getLowerRow()).isEqualTo(-2);
        assertThat(array.getUpperRow()).isEqualTo(2);
        assertThat(array.getLowerCol()).isEqualTo(-5);
        assertThat(array.getUpperCol()).isEqualTo(5);
    }

    // --- Data Access and Manipulation ---

    @Test
    void ValueAccess()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 3, 1, 4);
        for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                assertThat(rowIter * 100 + colIter).isEqualTo(array.getValue(rowIter, colIter));
                assertThat(rowIter * 100 + colIter).isEqualTo(array.getValue(rowIter, colIter));
            }
        }
    }

    @Test
    void ChangeValueAccess()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(0, 2, 0, 3);
        for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        // Verify initial values
        assertThat(array.getValue(1, 2)).isEqualTo(102);

        // Modify a value
        array.setValue(1, 2, 999);
        assertThat(array.getValue(1, 2)).isEqualTo(999);
    }

    @Test
    void Init()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 5, 1, 5);
        array.init(42);
        for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); rowIter++) {
            for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); colIter++) {
                assertThat(array.getValue(rowIter, colIter)).isEqualTo(42);
            }
        }
    }

    // --- Copy and Move Semantics ---

    @Test
    void CopyConstructor()
    {
        RangedArray2DOfInts array1 = new RangedArray2DOfInts(1, 3, 1, 4);
        array1.init(123);

        RangedArray2DOfInts array2 = new RangedArray2DOfInts(array1);

        // Verify dimensions and data are copied
        assertThat(array1.getLength()).isEqualTo(array2.getLength());
        assertThat(array1.getNumberOfRows()).isEqualTo(array2.getNumberOfRows());
        assertThat(array1.getNumberOfColumns()).isEqualTo(array2.getNumberOfColumns());
        assertThat(array1.getValue(2, 3)).isEqualTo(array2.getValue(2, 3));

        // Modify original to ensure it was a deep copy
        array1.setValue(2, 3, 999);
        assertThat(array2.getValue(2, 3)).isEqualTo(123);
        assertThat(array1.getValue(2, 3)).isNotEqualTo(array2.getValue(2, 3));
    }

    @Test
    void AssignmentOperator()
    {
        RangedArray2DOfInts array1 = new RangedArray2DOfInts(5, 7, 10, 13);
        for (int rowIter = array1.getLowerRow(); rowIter <= array1.getUpperRow(); rowIter++) {
            for (int colIter = array1.getLowerCol(); colIter <= array1.getUpperCol(); colIter++) {
                array1.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        RangedArray2DOfInts array2 = new RangedArray2DOfInts(1, 1, 1, 1);
        array2.init(0);

        array2.assign(array1); // Assign

        // Verify dimensions and data are copied
        assertThat(array1.getNumberOfRows()).isEqualTo(array2.getNumberOfRows());
        assertThat(array1.getNumberOfColumns()).isEqualTo(array2.getNumberOfColumns());
        assertThat(array1.getLowerRow()).isEqualTo(array2.getLowerRow());
        assertThat(array1.getLowerCol()).isEqualTo(array2.getLowerCol());
        assertThat(array2.getValue(6, 12)).isEqualTo(612);

        // Modify original to ensure it was a deep copy
        array1.setValue(6, 12, 999);
        assertThat(array2.getValue(6, 12)).isEqualTo(612);
    }

    @Test
    void AssignmentOperatorReusesSameSizeOwnedStorage()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 3, 1, 4);
        int[] initialData = array.getData();

        RangedArray2DOfInts source = new RangedArray2DOfInts(10, 12, 20, 23);
        for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        assertThat(array.getData()).isSameAs(initialData);
        assertThat(array.getLowerRow()).isEqualTo(10);
        assertThat(array.getUpperRow()).isEqualTo(12);
        assertThat(array.getLowerCol()).isEqualTo(20);
        assertThat(array.getUpperCol()).isEqualTo(23);
        assertThat(array.getValue(11, 22)).isEqualTo(1122);
    }

    @Test
    void AssignmentOperatorReusesSameSizeExternalBuffer()
    {
        int[] buffer = {0, 0, 0, 0};

        RangedArray2DOfInts array = new RangedArray2DOfInts(buffer, 2, 2);
        RangedArray2DOfInts source = new RangedArray2DOfInts(5, 6, 7, 8);
        for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        assertThat(array.isDeletable()).isFalse();
        assertThat(array.getLowerRow()).isEqualTo(5);
        assertThat(array.getLowerCol()).isEqualTo(7);
        assertThat(buffer[0]).isEqualTo(507);
        assertThat(buffer[1]).isEqualTo(508);
        assertThat(buffer[2]).isEqualTo(607);
        assertThat(buffer[3]).isEqualTo(608);
    }

    @Test
    void AssignmentOperatorDetachesDifferentSizeExternalBuffer()
    {
        int[] buffer = {1, 2, 3, 4};

        RangedArray2DOfInts array = new RangedArray2DOfInts(buffer, 2, 2);
        RangedArray2DOfInts source = new RangedArray2DOfInts(5, 6, 7, 9);
        for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        array.assign(source);

        assertThat(array.isDeletable()).isTrue();
        assertThat(array.getData()).isNotSameAs(buffer);
        assertThat(array.getNumberOfRows()).isEqualTo(2);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);
        assertThat(array.getLowerRow()).isEqualTo(5);
        assertThat(array.getLowerCol()).isEqualTo(7);
        assertThat(buffer[0]).isEqualTo(1);
        assertThat(buffer[1]).isEqualTo(2);
        assertThat(buffer[2]).isEqualTo(3);
        assertThat(buffer[3]).isEqualTo(4);
        assertThat(array.getValue(6, 8)).isEqualTo(608);
    }

    @Test
    void CopyValuesPreservesBounds()
    {
        RangedArray2DOfInts source = new RangedArray2DOfInts(5, 6, 7, 9);
        for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); rowIter++) {
            for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); colIter++) {
                source.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 2, 1, 3);
        array.copyValues(source);

        assertThat(array.getLowerRow()).isEqualTo(1);
        assertThat(array.getUpperRow()).isEqualTo(2);
        assertThat(array.getLowerCol()).isEqualTo(1);
        assertThat(array.getUpperCol()).isEqualTo(3);
        assertThat(array.getValue(1, 1)).isEqualTo(507);
        assertThat(array.getValue(2, 3)).isEqualTo(609);
    }

    @Test
    void CopyValuesDifferentDimensions()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 2, 1, 3);
        RangedArray2DOfInts source = new RangedArray2DOfInts(1, 3, 1, 2);
        if (RangedArrayOfInts.CHECKED) {
            assertThatThrownBy(() -> array.copyValues(source)).isInstanceOf(IllegalArgumentException.class);
        }
    }

    @Test
    void MoveConstructor()
    {
        RangedArray2DOfInts array1 = new RangedArray2DOfInts(1, 5, 1, 10);
        array1.setValue(3, 7, 123);

        // Move construct
        RangedArray2DOfInts array2 = new RangedArray2DOfInts();
        array2.move(array1);

        // Verify new array has the data and dimensions
        assertThat(array2.getLength()).isEqualTo(50);
        assertThat(array2.getNumberOfRows()).isEqualTo(5);
        assertThat(array2.getNumberOfColumns()).isEqualTo(10);
        assertThat(array2.getLowerRow()).isEqualTo(1);
        assertThat(array2.getUpperCol()).isEqualTo(10);
        assertThat(array2.getValue(3, 7)).isEqualTo(123);

        // Verify the moved-from array is empty
        assertThat(array1.getLength()).isEqualTo(0);
        assertThat(array1.getNumberOfRows()).isEqualTo(0);
    }

    @Test
    void MoveConstructorFromArray1()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(1, 6);
        for (int index = 0; index < array1.size(); index++) {
            array1.setAt(index, index + 1);
        }
        int[] data = array1.getData();

        RangedArray2DOfInts array2 = new RangedArray2DOfInts(array1, 1, 2, 1, 3);

        assertThat(array2.getData()).isSameAs(data);
        assertThat(array1.size()).isEqualTo(0);
        assertThat(array2.isDeletable()).isTrue();
        assertThat(array2.getNumberOfRows()).isEqualTo(2);
        assertThat(array2.getNumberOfColumns()).isEqualTo(3);
        assertThat(RangedArray2DOfInts.getBeginPosition(1, 2, 1, 3)).isEqualTo(array2.getArray1().getLower());
        assertThat(array2.getValue(1, 1)).isEqualTo(1);
        assertThat(array2.getValue(2, 3)).isEqualTo(6);
    }

    @Test
    void MoveConstructorFromArray1ZeroBased()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(6);
        for (int index = 0; index < array1.size(); index++) {
            array1.setAt(index, index + 1);
        }
        int[] data = array1.getData();

        RangedArray2DOfInts array2 = new RangedArray2DOfInts(array1, 2, 3);

        assertThat(array2.getData()).isSameAs(data);
        assertThat(array1.size()).isEqualTo(0);
        assertThat(array2.isDeletable()).isTrue();
        assertThat(array2.getLowerRow()).isEqualTo(0);
        assertThat(array2.getLowerCol()).isEqualTo(0);
        assertThat(array2.getNumberOfRows()).isEqualTo(2);
        assertThat(array2.getNumberOfColumns()).isEqualTo(3);
        assertThat(array2.getArray1().getLower()).isEqualTo(0);
        assertThat(array2.at(0, 0)).isEqualTo(1);
        assertThat(array2.at(1, 2)).isEqualTo(6);
    }

    @Test
    void MoveConstructorFromArray1RejectsWrongSize()
    {
        if (RangedArrayOfInts.CHECKED) {
            RangedArrayOfInts array1 = new RangedArrayOfInts(1, 5);
            assertThatThrownBy(() -> new RangedArray2DOfInts(array1, 1, 2, 1, 3))
                .isInstanceOf(IllegalArgumentException.class);
            assertThat(array1.size()).isEqualTo(5);
        }
    }

    @Test
    void MoveAssignment()
    {
        RangedArray2DOfInts array1 = new RangedArray2DOfInts(1, 5, 1, 10);
        array1.setValue(3, 7, 123);

        RangedArray2DOfInts array2 = new RangedArray2DOfInts();
        array2.move(array1);

        // Verify new array has the data and dimensions
        assertThat(array2.getLength()).isEqualTo(50);
        assertThat(array2.getNumberOfRows()).isEqualTo(5);
        assertThat(array2.getValue(3, 7)).isEqualTo(123);

        // Verify the moved-from array is empty
        assertThat(array1.getLength()).isEqualTo(0);
    }

    // --- Resizing and Re-indexing ---

    @Test
    void Resize()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 4, 1, 5); // 4x5 array
        for (int rowIter = 1; rowIter <= 4; rowIter++) {
            for (int colIter = 1; colIter <= 5; colIter++) {
                array.setValue(rowIter, colIter, rowIter * 100 + colIter);
            }
        }

        // Resize to be larger, keeping data
        array.resize(0, 5, 0, 6, true); // New size 6x7

        // Verify new dimensions
        assertThat(array.getNumberOfRows()).isEqualTo(6);
        assertThat(array.getNumberOfColumns()).isEqualTo(7);
        assertThat(array.getLowerRow()).isEqualTo(0);
        assertThat(array.getUpperCol()).isEqualTo(6);

        // Verify original data is preserved in the correct locations
        for (int rowIter = 0; rowIter <= 3; rowIter++) {
            for (int colIter = 0; colIter <= 4; colIter++) {
                assertThat((rowIter + 1) * 100 + (colIter + 1)).isEqualTo(array.getValue(rowIter, colIter));
            }
        }
    }

    @Test
    void ReIndex_UpdateBounds()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 5, 1, 10); // 5x10 array

        // Test updating lower bounds
        array.updateLowerRow(0);
        array.updateLowerCol(0);
        assertThat(array.getLowerRow()).isEqualTo(0);
        assertThat(array.getUpperRow()).isEqualTo(4); // 0 + 5 - 1
        assertThat(array.getLowerCol()).isEqualTo(0);
        assertThat(array.getUpperCol()).isEqualTo(9); // 0 + 10 - 1
        assertThat(array.getNumberOfRows()).isEqualTo(5);   // Size should not change
        assertThat(array.getNumberOfColumns()).isEqualTo(10);

        // Test updating upper bounds (which shifts the lower bounds)
        array.updateUpperRow(10); // Request upper row to be 10
        array.updateUpperCol(20); // Request upper col to be 20
        assertThat(array.getUpperRow()).isEqualTo(10);
        assertThat(array.getUpperCol()).isEqualTo(20);
        assertThat(array.getLowerRow()).isEqualTo(6);  // Lower is now 10 - 5 + 1
        assertThat(array.getLowerCol()).isEqualTo(11); // Lower is now 20 - 10 + 1
        assertThat(array.getNumberOfRows()).isEqualTo(5);    // Size should not change
        assertThat(array.getNumberOfColumns()).isEqualTo(10);
    }

    // --- Iteration ---

    @Test
    void STLIteration()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 2, 1, 3); // 2x3 array
        for (int rowIter = 1; rowIter <= 2; rowIter++) {
            for (int colIter = 1; colIter <= 3; colIter++) {
                array.setValue(rowIter, colIter, rowIter * 10 + colIter); // 11, 12, 13, 21, 22, 23
            }
        }

        int[] expectedValues = {11, 12, 13, 21, 22, 23};
        int firstPosition = array.getPosition(1, 1);
        for (int index = 0; index < array.size(); index++) {
            assertThat(array.getData()[firstPosition + index]).isEqualTo(expectedValues[index]);
        }
        assertThat(array.size()).isEqualTo(6);
        assertThat(Arrays.stream(array.getData(), firstPosition, firstPosition + array.size()).sum()).isEqualTo(102);

        for (int index = 0; index < array.size(); index++) {
            array.getData()[firstPosition + index] += 1;
        }
        assertThat(array.getValue(1, 1)).isEqualTo(12);
        assertThat(array.getValue(2, 3)).isEqualTo(24);
    }

    @Test
    void ResizeWithTrim_PreservesElementPositions()
    {
        // Fill a 5x4 array with values encoding (row, col) position.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 5, 1, 4);
        for (int row = 1; row <= 5; row++) {
            for (int col = 1; col <= 4; col++) {
                array.setValue(row, col, row * 100 + col);
            }
        }

        // Shrink rows (5x4 -> 3x4): only rows 1-3 should be preserved.
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 3, 1, 4, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(3);
            assertThat(copy.getNumberOfColumns()).isEqualTo(4);
            for (int row = 1; row <= 3; row++) {
                for (int col = 1; col <= 4; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }

        // Shrink columns (5x4 -> 5x2): only cols 1-2 should be preserved.
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 5, 1, 2, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(5);
            assertThat(copy.getNumberOfColumns()).isEqualTo(2);
            for (int row = 1; row <= 5; row++) {
                for (int col = 1; col <= 2; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }

        // Shrink both (5x4 -> 3x2): common sub-matrix [1..3, 1..2].
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 3, 1, 2, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(3);
            assertThat(copy.getNumberOfColumns()).isEqualTo(2);
            for (int row = 1; row <= 3; row++) {
                for (int col = 1; col <= 2; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }

        // Grow both (5x4 -> 7x6): original data preserved, new area is default.
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(1, 7, 1, 6, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(7);
            assertThat(copy.getNumberOfColumns()).isEqualTo(6);
            for (int row = 1; row <= 5; row++) {
                for (int col = 1; col <= 4; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }
    }

    @Test
    void ResizeWithTrim_NonUnitLowerBounds()
    {
        // Array with non-1 lower bounds: rows [3..5], cols [10..12].
        RangedArray2DOfInts array = new RangedArray2DOfInts(3, 5, 10, 12);
        for (int row = 3; row <= 5; row++) {
            for (int col = 10; col <= 12; col++) {
                array.setValue(row, col, row * 100 + col);
            }
        }

        // Shrink rows, keep cols: [3..4, 10..12].
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 4, 10, 12, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(2);
            assertThat(copy.getNumberOfColumns()).isEqualTo(3);
            for (int row = 3; row <= 4; row++) {
                for (int col = 10; col <= 12; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }

        // Grow both: [3..7, 10..14].
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 7, 10, 14, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(5);
            assertThat(copy.getNumberOfColumns()).isEqualTo(5);
            for (int row = 3; row <= 5; row++) {
                for (int col = 10; col <= 12; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }

        // Same dimensions (no-op optimization): [3..5, 10..12].
        {
            RangedArray2DOfInts copy = new RangedArray2DOfInts(array);
            copy.resizeWithTrim(3, 5, 10, 12, true);
            assertThat(copy.getNumberOfRows()).isEqualTo(3);
            assertThat(copy.getNumberOfColumns()).isEqualTo(3);
            for (int row = 3; row <= 5; row++) {
                for (int col = 10; col <= 12; col++) {
                    assertThat(row * 100 + col).isEqualTo(copy.getValue(row, col));
                }
            }
        }
    }

    @Test
    void Resize_FromEmpty()
    {
        // Default-constructed (empty) array resized with data copy should not crash.
        RangedArray2DOfInts empty = new RangedArray2DOfInts();
        assertThat(empty.getNumberOfRows()).isEqualTo(0);
        assertThat(empty.getNumberOfColumns()).isEqualTo(0);

        // Resize with copy (from empty -- nothing to copy, but must not dereference null).
        empty.resize(1, 3, 1, 2, true);
        assertThat(empty.getNumberOfRows()).isEqualTo(3);
        assertThat(empty.getNumberOfColumns()).isEqualTo(2);

        // resizeWithTrim from empty.
        RangedArray2DOfInts empty2 = new RangedArray2DOfInts();
        empty2.resizeWithTrim(1, 2, 1, 4, true);
        assertThat(empty2.getNumberOfRows()).isEqualTo(2);
        assertThat(empty2.getNumberOfColumns()).isEqualTo(4);
    }

    @Test
    void Resize_SameSizeNewBounds()
    {
        // When dimensions are unchanged but lower bounds change,
        // the Array1 lower bound must also be updated.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 3, 1, 3);
        for (int row = 1; row <= 3; row++) {
            for (int col = 1; col <= 3; col++) {
                array.setValue(row, col, row * 10 + col);
            }
        }

        // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
        array.resizeWithTrim(5, 7, 10, 12, true);
        assertThat(array.getNumberOfRows()).isEqualTo(3);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);

        // Data should be preserved with new indices.
        for (int row = 5; row <= 7; row++) {
            for (int col = 10; col <= 12; col++) {
                assertThat((row - 4) * 10 + (col - 9)).isEqualTo(array.getValue(row, col));
            }
        }
    }

    @Test
    void Resize_ChangeShapeSameSize()
    {
        // This test checks for data scrambling when resizing to a different shape
        // with the same total number of elements.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 4, 1, 6); // 4x6 = 24 elements
        int expectedValue = 0;
        for (int rowIter = 1; rowIter <= 4; rowIter++) {
            for (int colIter = 1; colIter <= 6; colIter++) {
                array.setValue(rowIter, colIter, expectedValue++);
            }
        }

        // Resize to 6x4 (24 elements), copying data
        array.resize(1, 6, 1, 4, true);

        // Verify new dimensions
        assertThat(array.getNumberOfRows()).isEqualTo(6);
        assertThat(array.getNumberOfColumns()).isEqualTo(4);
        assertThat(array.getLength()).isEqualTo(24);

        // Verify the common 4x4 sub-matrix was not scrambled.
        // This will fail if the copy logic in Resize is incorrect.
        for (int elemInd = array.getArray1().getLower(); elemInd < array.getArray1().getLower() + 16;
            elemInd++) {
            assertThat(elemInd - array.getArray1().getLower()).isEqualTo(array.getArray1().getValue(elemInd));
        }
    }

    @Test
    void ReIndex_Interference()
    {
        // This test explicitly verifies that updateUpperRow modifies the getLowerRow,
        // showing how the separate update methods can interfere with each other.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 10, 1, 1); // A 10x1 array
        int initialNbRows = array.getNumberOfRows();

        // 1.0 User sets a new lower bound.
        array.updateLowerRow(5);
        assertThat(array.getLowerRow()).isEqualTo(5);
        assertThat(array.getUpperRow()).isEqualTo(14); // Upper bound is now 5 + 10 - 1

        // 2.0 User then sets a new upper bound, expecting the lower bound to stay at 5.
        array.updateUpperRow(12);

        // 3.0 Verify the final state.
        assertThat(array.getUpperRow()).isEqualTo(12); // The upper bound is set as requested.

        // Verify that the lower bound was changed to accommodate the new upper bound,
        // undoing the previous call to updateLowerRow.
        assertThat(array.getLowerRow()).isEqualTo(3); // Lower bound is now 12 - 10 + 1 = 3
        assertThat(array.getLowerRow()).isNotEqualTo(5); // It is no longer 5.

        // The total number of rows should never change during these operations.
        assertThat(initialNbRows).isEqualTo(array.getNumberOfRows());
    }

    @Test
    void Resize_SameSizeNewBounds_Linear()
    {
        // Test resize() (linear copy) with same dimensions but shifted bounds.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 3, 1, 3);
        for (int row = 1; row <= 3; row++) {
            for (int col = 1; col <= 3; col++) {
                array.setValue(row, col, row * 10 + col);
            }
        }

        // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
        array.resize(5, 7, 10, 12, true);
        assertThat(array.getNumberOfRows()).isEqualTo(3);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);

        // Data should be preserved with new indices.
        for (int row = 5; row <= 7; row++) {
            for (int col = 10; col <= 12; col++) {
                assertThat((row - 4) * 10 + (col - 9)).isEqualTo(array.getValue(row, col));
            }
        }
    }

    @Test
    void Resize_NoCopy()
    {
        // Test resize(..., false) re-allocates without copying data.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 3, 1, 4);
        array.init(42);

        // Resize without copy to different dimensions.
        array.resize(1, 5, 1, 2, false);
        assertThat(array.getNumberOfRows()).isEqualTo(5);
        assertThat(array.getNumberOfColumns()).isEqualTo(2);

        // Resize without copy to same dimensions (no-op for allocation, but bounds may differ).
        array.init(7);
        array.resize(10, 14, 20, 21, false);
        assertThat(array.getNumberOfRows()).isEqualTo(5);
        assertThat(array.getNumberOfColumns()).isEqualTo(2);
        assertThat(array.getLowerRow()).isEqualTo(10);
        assertThat(array.getLowerCol()).isEqualTo(20);
    }

    @Test
    void ResizeWithTrim_GrowPreservesOldRegion()
    {
        // Verify that the preserved sub-matrix is intact after growing.
        // New (uncopied) elements are uninitialized for POD types, so only
        // the old region is checked.
        RangedArray2DOfInts array = new RangedArray2DOfInts(1, 2, 1, 2);
        array.init(99);

        // Grow from 2x2 to 4x3.
        array.resizeWithTrim(1, 4, 1, 3, true);
        assertThat(array.getNumberOfRows()).isEqualTo(4);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);

        // Old 2x2 region should be preserved.
        for (int row = 1; row <= 2; row++) {
            for (int col = 1; col <= 2; col++) {
                assertThat(array.getValue(row, col)).isEqualTo(99);
            }
        }
    }

    // ============================================================================
    // Zero-based construction
    // ============================================================================

    @Test
    void SizeConstructor_AllocatesCorrectly()
    {
        int nbRows = 3;
        int nbCols = 4;
        RangedArray2DOfInts array = new RangedArray2DOfInts(nbRows, nbCols);

        assertThat(nbRows).isEqualTo((array.getNumberOfRows()));
        assertThat(nbCols).isEqualTo((array.getNumberOfColumns()));
        assertThat(nbRows * nbCols).isEqualTo(array.size());
        assertThat(array.getLowerRow()).isEqualTo(0);
        assertThat(array.getLowerCol()).isEqualTo(0);
        assertThat(nbRows - 1).isEqualTo(array.getUpperRow());
        assertThat(nbCols - 1).isEqualTo(array.getUpperCol());
        assertThat(array.isDeletable()).isTrue();
    }

    @Test
    void SizeConstructor_AtAccess()
    {
        int nbRows = 3;
        int nbCols = 5;
        RangedArray2DOfInts array = new RangedArray2DOfInts(nbRows, nbCols);

        for (int row = 0; row < nbRows; row++) {
            for (int col = 0; col < nbCols; col++) {
                array.setAt(row, col, row * 100 + col);
            }
        }

        for (int row = 0; row < nbRows; row++) {
            for (int col = 0; col < nbCols; col++) {
                assertThat(row * 100 + col).isEqualTo(array.at(row, col));
            }
        }
    }

    @Test
    void SizeConstructor_LegacyOperatorZeroBased()
    {
        // When the lower bounds are 0, getValue(row, col) is also 0-based
        RangedArray2DOfInts array = new RangedArray2DOfInts(2, 3);
        array.setValue(0, 0, 1);
        array.setValue(0, 1, 2);
        array.setValue(1, 2, 9);

        assertThat(array.at(0, 0)).isEqualTo(1);
        assertThat(array.at(0, 1)).isEqualTo(2);
        assertThat(array.at(1, 2)).isEqualTo(9);
    }

    @Test
    void SizeConstructor_BufferReuse_NotOwner()
    {
        int[] buf = {1, 2, 3, 4, 5, 6};
        RangedArray2DOfInts array = new RangedArray2DOfInts(buf, 2, 3);

        assertThat(array.isDeletable()).isFalse();
        assertThat(array.getNumberOfRows()).isEqualTo(2);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);
        assertThat(array.getLowerRow()).isEqualTo(0);
        assertThat(array.getLowerCol()).isEqualTo(0);
    }

    @Test
    void SizeConstructor_BufferReuse_DataPreserved()
    {
        // Row-major layout: buf[row * nbCols + col]
        int[] buf = {10, 20, 30, 40, 50, 60};
        RangedArray2DOfInts array = new RangedArray2DOfInts(buf, 2, 3);

        assertThat(array.at(0, 0)).isEqualTo(10);
        assertThat(array.at(0, 1)).isEqualTo(20);
        assertThat(array.at(0, 2)).isEqualTo(30);
        assertThat(array.at(1, 0)).isEqualTo(40);
        assertThat(array.at(1, 1)).isEqualTo(50);
        assertThat(array.at(1, 2)).isEqualTo(60);
    }

    @Test
    void SizeConstructor_Resize_Grow()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(2, 2);
        array.init(7);

        array.resize(3, 3, true);

        assertThat(array.getNumberOfRows()).isEqualTo(3);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);
        // Original 2x2 values (linear copy) should be preserved in first 4 elements
        assertThat(array.at(0, 0)).isEqualTo(7);
        assertThat(array.at(0, 1)).isEqualTo(7);
    }

    @Test
    void SizeConstructor_Resize_NoData()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(3, 4);
        array.init(5);

        array.resize(2, 2, false);

        assertThat(array.getNumberOfRows()).isEqualTo(2);
        assertThat(array.getNumberOfColumns()).isEqualTo(2);
        assertThat(array.getLowerRow()).isEqualTo(0);
        assertThat(array.getLowerCol()).isEqualTo(0);
        assertThat(array.isDeletable()).isTrue();
    }

    @Test
    void SizeConstructor_ResizeWithTrim_GrowPreserves()
    {
        RangedArray2DOfInts array = new RangedArray2DOfInts(2, 2);
        array.init(42);

        array.resizeWithTrim(3, 3, true);

        assertThat(array.getNumberOfRows()).isEqualTo(3);
        assertThat(array.getNumberOfColumns()).isEqualTo(3);
        // Original 2x2 corner should be preserved
        for (int row = 0; row < 2; row++) {
            for (int col = 0; col < 2; col++) {
                assertThat(array.at(row, col)).isEqualTo(42);
            }
        }
    }

    @Test
    void WideSignedBoundsPreserveRebaseArithmetic()
    {
        int min = Integer.MIN_VALUE;
        int max = Integer.MAX_VALUE;
        RangedArrayOfInts line = new RangedArrayOfInts(min, min + 2);
        line.init(7);
        assertThat(line.getUpper()).isEqualTo(min + 2);
        line.updateUpperBound(max);
        assertThat(line.getLower()).isEqualTo(max - 2);
        assertThat(line.getUpper()).isEqualTo(max);
        assertThat(line.getValue(max)).isEqualTo(7);
        line.updateUpperBound(min + 2);
        assertThat(line.getLower()).isEqualTo(min);
        assertThat(line.getValue(min + 2)).isEqualTo(7);

        int row = min / 2 - 1;
        RangedArray2DOfInts shiftedGrid = new RangedArray2DOfInts(row, row, max - 1, max);
        shiftedGrid.init(9);
        assertThat(shiftedGrid.size()).isEqualTo(2);
        assertThat(shiftedGrid.getUpperRow()).isEqualTo(row);
        assertThat(shiftedGrid.getUpperCol()).isEqualTo(max);
        assertThat(shiftedGrid.getValue(row, max)).isEqualTo(9);
        assertThat(RangedArray2DOfInts.getBeginPosition(row, row, max - 1, max)).isEqualTo(-4);
        assertThat(RangedArray2DOfInts.getLastPosition(row, row, max - 1, max)).isEqualTo(-3);

        RangedArray2DOfInts grid = new RangedArray2DOfInts(0, 2, 0, 1);
        grid.init(7);
        grid.updateUpperRow(min + 2);
        grid.updateUpperCol(max);
        assertThat(grid.getLowerRow()).isEqualTo(min);
        assertThat(grid.getLowerCol()).isEqualTo(max - 1);
        assertThat(grid.getValue(min + 2, max)).isEqualTo(7);
        grid.updateUpperRow(max);
        grid.updateUpperCol(min + 1);
        assertThat(grid.getLowerRow()).isEqualTo(max - 2);
        assertThat(grid.getLowerCol()).isEqualTo(min);
        assertThat(grid.getValue(max, min)).isEqualTo(7);
    }

    @Test
    void EmptyStorageCopyAndMovePreserveDimensions()
    {
        for (boolean isEmptyRow : new boolean[] {false, true}) {
            int rows = isEmptyRow ? 0 : 3;
            int cols = isEmptyRow ? 3 : 0;
            RangedArray2DOfInts source = new RangedArray2DOfInts(rows, cols);
            assertThat(source.getUpperRow()).isEqualTo(isEmptyRow ? -1 : 2);
            assertThat(source.getUpperCol()).isEqualTo(isEmptyRow ? 2 : -1);
            RangedArray2DOfInts copy = new RangedArray2DOfInts(source);
            assertThat(copy.getRowSize()).isEqualTo(rows);
            assertThat(copy.getColSize()).isEqualTo(cols);
            RangedArray2DOfInts moved = new RangedArray2DOfInts();
            moved.move(copy);
            assertThat(moved.getRowSize()).isEqualTo(rows);
            assertThat(moved.getColSize()).isEqualTo(cols);
        }
    }
}
