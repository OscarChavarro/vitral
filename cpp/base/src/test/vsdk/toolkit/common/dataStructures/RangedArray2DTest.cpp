#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

// --- Constructor Tests ---

TEST(RangedArray2DTest, DefaultConstructor)
{
  RangedArray2D<int> array;
  EXPECT_EQ(0, array.getLength());
  EXPECT_EQ(0, array.getNumberOfRows());
  EXPECT_EQ(0, array.getNumberOfColumns());
}

TEST(RangedArray2DTest, ConstructorWithBounds)
{
  RangedArray2D<int> array(1, 5, 1, 10);
  EXPECT_EQ(50, array.getLength());
  EXPECT_EQ(5, array.getNumberOfRows());
  EXPECT_EQ(10, array.getNumberOfColumns());
  EXPECT_EQ(1, array.getLowerRow());
  EXPECT_EQ(5, array.getUpperRow());
  EXPECT_EQ(1, array.getLowerCol());
  EXPECT_EQ(10, array.getUpperCol());
}

TEST(RangedArray2DTest, ConstructorWithNegativeBounds)
{
  RangedArray2D<int> array(-2, 2, -5, 5); // 5 rows, 11 cols
  EXPECT_EQ(55, array.getLength());
  EXPECT_EQ(5, array.getNumberOfRows());
  EXPECT_EQ(11, array.getNumberOfColumns());
  EXPECT_EQ(-2, array.getLowerRow());
  EXPECT_EQ(2, array.getUpperRow());
  EXPECT_EQ(-5, array.getLowerCol());
  EXPECT_EQ(5, array.getUpperCol());
}

// --- Data Access and Manipulation ---

TEST(RangedArray2DTest, ValueAccess)
{
  RangedArray2D<int> array(1, 3, 1, 4);
  for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); ++rowIter)
  {
    for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); ++colIter)
    {
      array.setValue(rowIter, colIter, rowIter * 100 + colIter);
    }
  }

  for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); ++rowIter)
  {
    for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); ++colIter)
    {
      EXPECT_EQ(rowIter * 100 + colIter, array.getValue(rowIter, colIter));
      EXPECT_EQ(rowIter * 100 + colIter, array(rowIter, colIter)); // Using operator()
    }
  }
}

TEST(RangedArray2DTest, ChangeValueAccess)
{
  RangedArray2D<int> array(0, 2, 0, 3);
  for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); ++rowIter)
  {
    for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); ++colIter)
    {
      array.changeValue(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  // Verify initial values
  EXPECT_EQ(102, array(1, 2));

  // Modify a value
  array.changeValue(1, 2) = 999;
  EXPECT_EQ(999, array(1, 2));
}

TEST(RangedArray2DTest, Init)
{
  RangedArray2D<int> array(1, 5, 1, 5);
  array.init(42);
  for (int rowIter = array.getLowerRow(); rowIter <= array.getUpperRow(); ++rowIter)
  {
    for (int colIter = array.getLowerCol(); colIter <= array.getUpperCol(); ++colIter)
    {
      EXPECT_EQ(42, array(rowIter, colIter));
    }
  }
}

// --- Copy and Move Semantics ---

TEST(RangedArray2DTest, CopyConstructor)
{
  RangedArray2D<int> array1(1, 3, 1, 4);
  array1.init(123);

  RangedArray2D<int> array2(array1);

  // Verify dimensions and data are copied
  EXPECT_EQ(array1.getLength(), array2.getLength());
  EXPECT_EQ(array1.getNumberOfRows(), array2.getNumberOfRows());
  EXPECT_EQ(array1.getNumberOfColumns(), array2.getNumberOfColumns());
  EXPECT_EQ(array1(2, 3), array2(2, 3));

  // Modify original to ensure it was a deep copy
  array1.setValue(2, 3, 999);
  EXPECT_EQ(123, array2(2, 3));
  EXPECT_NE(array1(2, 3), array2(2, 3));
}

TEST(RangedArray2DTest, AssignmentOperator)
{
  RangedArray2D<int> array1(5, 7, 10, 13);
  for (int rowIter = array1.getLowerRow(); rowIter <= array1.getUpperRow(); ++rowIter)
  {
    for (int colIter = array1.getLowerCol(); colIter <= array1.getUpperCol(); ++colIter)
    {
      array1(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  RangedArray2D<int> array2(1, 1, 1, 1);
  array2.init(0);

  array2 = array1; // Assign

  // Verify dimensions and data are copied
  EXPECT_EQ(array1.getNumberOfRows(), array2.getNumberOfRows());
  EXPECT_EQ(array1.getNumberOfColumns(), array2.getNumberOfColumns());
  EXPECT_EQ(array1.getLowerRow(), array2.getLowerRow());
  EXPECT_EQ(array1.getLowerCol(), array2.getLowerCol());
  EXPECT_EQ(612, array2(6, 12));

  // Modify original to ensure it was a deep copy
  array1.setValue(6, 12, 999);
  EXPECT_EQ(612, array2(6, 12));
}

TEST(RangedArray2DTest, AssignmentOperatorReusesSameSizeOwnedStorage)
{
  RangedArray2D<int> array(1, 3, 1, 4);
  int*               initialPointer = &array.changeFirst();

  RangedArray2D<int> source(10, 12, 20, 23);
  for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); ++rowIter)
  {
    for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); ++colIter)
    {
      source(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  array = source;

  EXPECT_EQ(initialPointer, &array.changeFirst());
  EXPECT_EQ(10, array.getLowerRow());
  EXPECT_EQ(12, array.getUpperRow());
  EXPECT_EQ(20, array.getLowerCol());
  EXPECT_EQ(23, array.getUpperCol());
  EXPECT_EQ(1122, array(11, 22));
}

TEST(RangedArray2DTest, AssignmentOperatorReusesSameSizeExternalBuffer)
{
  int buffer[4] = {0, 0, 0, 0};

  RangedArray2D<int> array(buffer, 2, 2);
  RangedArray2D<int> source(5, 6, 7, 8);
  for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); ++rowIter)
  {
    for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); ++colIter)
    {
      source(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  array = source;

  EXPECT_FALSE(array.isDeletable());
  EXPECT_EQ(5, array.getLowerRow());
  EXPECT_EQ(7, array.getLowerCol());
  EXPECT_EQ(507, buffer[0]);
  EXPECT_EQ(508, buffer[1]);
  EXPECT_EQ(607, buffer[2]);
  EXPECT_EQ(608, buffer[3]);
}

TEST(RangedArray2DTest, AssignmentOperatorDetachesDifferentSizeExternalBuffer)
{
  int buffer[4] = {1, 2, 3, 4};

  RangedArray2D<int> array(buffer, 2, 2);
  RangedArray2D<int> source(5, 6, 7, 9);
  for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); ++rowIter)
  {
    for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); ++colIter)
    {
      source(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  array = source;

  EXPECT_TRUE(array.isDeletable());
  EXPECT_NE(buffer, &array.changeFirst());
  EXPECT_EQ(2, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());
  EXPECT_EQ(5, array.getLowerRow());
  EXPECT_EQ(7, array.getLowerCol());
  EXPECT_EQ(1, buffer[0]);
  EXPECT_EQ(2, buffer[1]);
  EXPECT_EQ(3, buffer[2]);
  EXPECT_EQ(4, buffer[3]);
  EXPECT_EQ(608, array(6, 8));
}

TEST(RangedArray2DTest, CopyValuesPreservesBounds)
{
  RangedArray2D<int> source(5, 6, 7, 9);
  for (int rowIter = source.getLowerRow(); rowIter <= source.getUpperRow(); ++rowIter)
  {
    for (int colIter = source.getLowerCol(); colIter <= source.getUpperCol(); ++colIter)
    {
      source(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  RangedArray2D<int> array(1, 2, 1, 3);
  array.copyValues(source);

  EXPECT_EQ(1, array.getLowerRow());
  EXPECT_EQ(2, array.getUpperRow());
  EXPECT_EQ(1, array.getLowerCol());
  EXPECT_EQ(3, array.getUpperCol());
  EXPECT_EQ(507, array(1, 1));
  EXPECT_EQ(609, array(2, 3));
}

TEST(RangedArray2DTest, CopyValuesDifferentDimensions)
{
  [[maybe_unused]] RangedArray2D<int> array(1, 2, 1, 3);
  [[maybe_unused]] RangedArray2D<int> source(1, 3, 1, 2);
  if (RangedArray<int>::CHECKED)
  {
    EXPECT_THROW(array.copyValues(source), java::IllegalArgumentException);
  }
}

TEST(RangedArray2DTest, MoveConstructor)
{
  RangedArray2D<int> array1(1, 5, 1, 10);
  array1.setValue(3, 7, 123);

  // Move construct
  RangedArray2D<int> array2(std::move(array1));

  // Verify new array has the data and dimensions
  EXPECT_EQ(50, array2.getLength());
  EXPECT_EQ(5, array2.getNumberOfRows());
  EXPECT_EQ(10, array2.getNumberOfColumns());
  EXPECT_EQ(1, array2.getLowerRow());
  EXPECT_EQ(10, array2.getUpperCol());
  EXPECT_EQ(123, array2(3, 7));

  // Verify the moved-from array is empty
  EXPECT_EQ(0, array1.getLength());
  EXPECT_EQ(0, array1.getNumberOfRows());
}

TEST(RangedArray2DTest, MoveConstructorFromArray1)
{
  RangedArray<int> array1(1, 6);
  for (size_t index = 0; index < array1.size(); ++index)
  {
    array1.changeAt(index) = static_cast<int>(index + 1);
  }
  const int* data = array1.getData();

  RangedArray2D<int> array2(std::move(array1), 1, 2, 1, 3);

  EXPECT_EQ(data, array2.getData());
  EXPECT_EQ(0u, array1.size());
  EXPECT_TRUE(array2.isDeletable());
  EXPECT_EQ(2, array2.getNumberOfRows());
  EXPECT_EQ(3, array2.getNumberOfColumns());
  EXPECT_EQ(RangedArray2D<int>::getBeginPosition(1, 2, 1, 3), array2.getArray1().getLower());
  EXPECT_EQ(1, array2(1, 1));
  EXPECT_EQ(6, array2(2, 3));
}

TEST(RangedArray2DTest, MoveConstructorFromArray1ZeroBased)
{
  RangedArray<int> array1(6);
  for (size_t index = 0; index < array1.size(); ++index)
  {
    array1.changeAt(index) = static_cast<int>(index + 1);
  }
  const int* data = array1.getData();

  RangedArray2D<int> array2(std::move(array1), size_t(2), size_t(3));

  EXPECT_EQ(data, array2.getData());
  EXPECT_EQ(0u, array1.size());
  EXPECT_TRUE(array2.isDeletable());
  EXPECT_EQ(0, array2.getLowerRow());
  EXPECT_EQ(0, array2.getLowerCol());
  EXPECT_EQ(2, array2.getNumberOfRows());
  EXPECT_EQ(3, array2.getNumberOfColumns());
  EXPECT_EQ(0, array2.getArray1().getLower());
  EXPECT_EQ(1, array2.at(0, 0));
  EXPECT_EQ(6, array2.at(1, 2));
}

TEST(RangedArray2DTest, MoveConstructorFromArray1RejectsWrongSize)
{
  if (RangedArray<int>::CHECKED)
  {
    RangedArray<int> array1(1, 5);
    EXPECT_THROW((RangedArray2D<int>(std::move(array1), 1, 2, 1, 3)), java::IllegalArgumentException);
    EXPECT_EQ(5u, array1.size());
  }
}

TEST(RangedArray2DTest, MoveAssignment)
{
  RangedArray2D<int> array1(1, 5, 1, 10);
  array1.setValue(3, 7, 123);

  RangedArray2D<int> array2;
  array2 = std::move(array1); // Move assignment

  // Verify new array has the data and dimensions
  EXPECT_EQ(50, array2.getLength());
  EXPECT_EQ(5, array2.getNumberOfRows());
  EXPECT_EQ(123, array2(3, 7));

  // Verify the moved-from array is empty
  EXPECT_EQ(0, array1.getLength());
}

// --- Resizing and Re-indexing ---

TEST(RangedArray2DTest, Resize)
{
  RangedArray2D<int> array(1, 4, 1, 5); // 4x5 array
  for (int rowIter = 1; rowIter <= 4; ++rowIter)
  {
    for (int colIter = 1; colIter <= 5; ++colIter)
    {
      array(rowIter, colIter) = rowIter * 100 + colIter;
    }
  }

  // Resize to be larger, keeping data
  array.resize(0, 5, 0, 6, true); // New size 6x7

  // Verify new dimensions
  EXPECT_EQ(6, array.getNumberOfRows());
  EXPECT_EQ(7, array.getNumberOfColumns());
  EXPECT_EQ(0, array.getLowerRow());
  EXPECT_EQ(6, array.getUpperCol());

  // Verify original data is preserved in the correct locations
  for (int rowIter = 0; rowIter <= 3; ++rowIter)
  {
    for (int colIter = 0; colIter <= 4; ++colIter)
    {
      EXPECT_EQ((rowIter + 1) * 100 + (colIter + 1), array(rowIter, colIter));
    }
  }
}

TEST(RangedArray2DTest, ReIndex_UpdateBounds)
{
  RangedArray2D<int> array(1, 5, 1, 10); // 5x10 array

  // Test updating lower bounds
  array.updateLowerRow(0);
  array.updateLowerCol(0);
  EXPECT_EQ(0, array.getLowerRow());
  EXPECT_EQ(4, array.getUpperRow()); // 0 + 5 - 1
  EXPECT_EQ(0, array.getLowerCol());
  EXPECT_EQ(9, array.getUpperCol()); // 0 + 10 - 1
  EXPECT_EQ(5, array.getNumberOfRows());   // Size should not change
  EXPECT_EQ(10, array.getNumberOfColumns());

  // Test updating upper bounds (which shifts the lower bounds)
  array.updateUpperRow(10); // Request upper row to be 10
  array.updateUpperCol(20); // Request upper col to be 20
  EXPECT_EQ(10, array.getUpperRow());
  EXPECT_EQ(20, array.getUpperCol());
  EXPECT_EQ(6, array.getLowerRow());  // Lower is now 10 - 5 + 1
  EXPECT_EQ(11, array.getLowerCol()); // Lower is now 20 - 10 + 1
  EXPECT_EQ(5, array.getNumberOfRows());    // Size should not change
  EXPECT_EQ(10, array.getNumberOfColumns());
}

// --- Iteration ---

TEST(RangedArray2DTest, STLIteration)
{
  RangedArray2D<int> array(1, 2, 1, 3); // 2x3 array
  for (int rowIter = 1; rowIter <= 2; ++rowIter)
  {
    for (int colIter = 1; colIter <= 3; ++colIter)
    {
      array(rowIter, colIter) = rowIter * 10 + colIter; // 11, 12, 13, 21, 22, 23
    }
  }

  // Test range-based for loop
  std::vector<int> expectedValues = {11, 12, 13, 21, 22, 23};
  int              index         = 0;
  for (const auto& aValue : array)
  {
    EXPECT_EQ(expectedValues[index++], aValue);
  }
  EXPECT_EQ(6, index); // Ensure all elements were visited

  const RangedArray2D<int>& constArray = array;
  EXPECT_EQ(array.begin(), constArray.cbegin());
  EXPECT_EQ(array.end(), constArray.cend());
  EXPECT_EQ(102, std::accumulate(constArray.cbegin(), constArray.cend(), 0));

  std::for_each(array.begin(), array.end(), [](int& value) { value += 1; });
  EXPECT_EQ(12, array(1, 1));
  EXPECT_EQ(24, array(2, 3));
}

TEST(RangedArray2DTest, ResizeWithTrim_PreservesElementPositions)
{
  // Fill a 5x4 array with values encoding (row, col) position.
  RangedArray2D<int> array(1, 5, 1, 4);
  for (int row = 1; row <= 5; ++row)
  {
    for (int col = 1; col <= 4; ++col)
    {
      array(row, col) = row * 100 + col;
    }
  }

  // Shrink rows (5x4 -> 3x4): only rows 1-3 should be preserved.
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(1, 3, 1, 4, true);
    EXPECT_EQ(3, copy.getNumberOfRows());
    EXPECT_EQ(4, copy.getNumberOfColumns());
    for (int row = 1; row <= 3; ++row)
    {
      for (int col = 1; col <= 4; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }

  // Shrink columns (5x4 -> 5x2): only cols 1-2 should be preserved.
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(1, 5, 1, 2, true);
    EXPECT_EQ(5, copy.getNumberOfRows());
    EXPECT_EQ(2, copy.getNumberOfColumns());
    for (int row = 1; row <= 5; ++row)
    {
      for (int col = 1; col <= 2; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }

  // Shrink both (5x4 -> 3x2): common sub-matrix [1..3, 1..2].
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(1, 3, 1, 2, true);
    EXPECT_EQ(3, copy.getNumberOfRows());
    EXPECT_EQ(2, copy.getNumberOfColumns());
    for (int row = 1; row <= 3; ++row)
    {
      for (int col = 1; col <= 2; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }

  // Grow both (5x4 -> 7x6): original data preserved, new area is default.
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(1, 7, 1, 6, true);
    EXPECT_EQ(7, copy.getNumberOfRows());
    EXPECT_EQ(6, copy.getNumberOfColumns());
    for (int row = 1; row <= 5; ++row)
    {
      for (int col = 1; col <= 4; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }
}

TEST(RangedArray2DTest, ResizeWithTrim_NonUnitLowerBounds)
{
  // Array with non-1 lower bounds: rows [3..5], cols [10..12].
  RangedArray2D<int> array(3, 5, 10, 12);
  for (int row = 3; row <= 5; ++row)
  {
    for (int col = 10; col <= 12; ++col)
    {
      array(row, col) = row * 100 + col;
    }
  }

  // Shrink rows, keep cols: [3..4, 10..12].
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(3, 4, 10, 12, true);
    EXPECT_EQ(2, copy.getNumberOfRows());
    EXPECT_EQ(3, copy.getNumberOfColumns());
    for (int row = 3; row <= 4; ++row)
    {
      for (int col = 10; col <= 12; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }

  // Grow both: [3..7, 10..14].
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(3, 7, 10, 14, true);
    EXPECT_EQ(5, copy.getNumberOfRows());
    EXPECT_EQ(5, copy.getNumberOfColumns());
    for (int row = 3; row <= 5; ++row)
    {
      for (int col = 10; col <= 12; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }

  // Same dimensions (no-op optimization): [3..5, 10..12].
  {
    RangedArray2D<int> copy(array);
    copy.resizeWithTrim(3, 5, 10, 12, true);
    EXPECT_EQ(3, copy.getNumberOfRows());
    EXPECT_EQ(3, copy.getNumberOfColumns());
    for (int row = 3; row <= 5; ++row)
    {
      for (int col = 10; col <= 12; ++col)
      {
        EXPECT_EQ(row * 100 + col, copy(row, col));
      }
    }
  }
}

TEST(RangedArray2DTest, Resize_FromEmpty)
{
  // Default-constructed (empty) array resized with data copy should not crash.
  RangedArray2D<int> empty;
  EXPECT_EQ(0, empty.getNumberOfRows());
  EXPECT_EQ(0, empty.getNumberOfColumns());

  // Resize with copy (from empty -- nothing to copy, but must not dereference null).
  empty.resize(1, 3, 1, 2, true);
  EXPECT_EQ(3, empty.getNumberOfRows());
  EXPECT_EQ(2, empty.getNumberOfColumns());

  // resizeWithTrim from empty.
  RangedArray2D<int> empty2;
  empty2.resizeWithTrim(1, 2, 1, 4, true);
  EXPECT_EQ(2, empty2.getNumberOfRows());
  EXPECT_EQ(4, empty2.getNumberOfColumns());
}

TEST(RangedArray2DTest, Resize_SameSizeNewBounds)
{
  // When dimensions are unchanged but lower bounds change,
  // the Array1 lower bound must also be updated.
  RangedArray2D<int> array(1, 3, 1, 3);
  for (int row = 1; row <= 3; ++row)
  {
    for (int col = 1; col <= 3; ++col)
    {
      array(row, col) = row * 10 + col;
    }
  }

  // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
  array.resizeWithTrim(5, 7, 10, 12, true);
  EXPECT_EQ(3, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());

  // Data should be preserved with new indices.
  for (int row = 5; row <= 7; ++row)
  {
    for (int col = 10; col <= 12; ++col)
    {
      EXPECT_EQ((row - 4) * 10 + (col - 9), array(row, col));
    }
  }
}

TEST(RangedArray2DTest, Resize_ChangeShapeSameSize)
{
  // This test checks for data scrambling when resizing to a different shape
  // with the same total number of elements.
  RangedArray2D<int> array(1, 4, 1, 6); // 4x6 = 24 elements
  int                expectedValue = 0;
  for (int rowIter = 1; rowIter <= 4; ++rowIter)
  {
    for (int colIter = 1; colIter <= 6; ++colIter)
    {
      array(rowIter, colIter) = expectedValue++;
    }
  }

  // Resize to 6x4 (24 elements), copying data
  array.resize(1, 6, 1, 4, true);

  // Verify new dimensions
  EXPECT_EQ(6, array.getNumberOfRows());
  EXPECT_EQ(4, array.getNumberOfColumns());
  EXPECT_EQ(24, array.getLength());

  // Verify the common 4x4 sub-matrix was not scrambled.
  // This will fail if the copy logic in Resize is incorrect.
  for (int elemInd = array.getArray1().getLower(); elemInd < array.getArray1().getLower() + 16;
       ++elemInd)
  {
    EXPECT_EQ(elemInd - array.getArray1().getLower(), array.getArray1().getValue(elemInd));
  }
}

TEST(RangedArray2DTest, ReIndex_Interference)
{
  // This test explicitly verifies that updateUpperRow modifies the getLowerRow,
  // showing how the separate update methods can interfere with each other.
  RangedArray2D<int> array(1, 10, 1, 1); // A 10x1 array
  const int          initialNbRows = array.getNumberOfRows();

  // 1. User sets a new lower bound.
  array.updateLowerRow(5);
  EXPECT_EQ(5, array.getLowerRow());
  EXPECT_EQ(14, array.getUpperRow()); // Upper bound is now 5 + 10 - 1

  // 2. User then sets a new upper bound, expecting the lower bound to stay at 5.
  array.updateUpperRow(12);

  // 3. Verify the final state.
  EXPECT_EQ(12, array.getUpperRow()); // The upper bound is set as requested.

  // Verify that the lower bound was changed to accommodate the new upper bound,
  // undoing the previous call to updateLowerRow.
  EXPECT_EQ(3, array.getLowerRow()); // Lower bound is now 12 - 10 + 1 = 3
  EXPECT_NE(5, array.getLowerRow()); // It is no longer 5.

  // The total number of rows should never change during these operations.
  EXPECT_EQ(initialNbRows, array.getNumberOfRows());
}

// Helper struct for testing in-place construction with multiple arguments
struct Array2MultiArgType
{
  int    number;
  double decimal;

  Array2MultiArgType()
      : number(0),
        decimal(0.0)
  {
  }

  Array2MultiArgType(int number, double decimal)
      : number(number),
        decimal(decimal)
  {
  }
};

TEST(RangedArray2DTest, EmplaceValue)
{
  RangedArray2D<Array2MultiArgType> array(1, 3, 1, 4);

  // Test emplaceValue with multiple constructor arguments
  Array2MultiArgType& ref1 = array.emplaceValue(1, 1, 42, 3.14);
  EXPECT_EQ(42, ref1.number);
  EXPECT_NEAR(3.14, ref1.decimal, 1e-10);

  Array2MultiArgType& ref2 = array.emplaceValue(2, 3, 100, 2.71);
  EXPECT_EQ(100, ref2.number);
  EXPECT_NEAR(2.71, ref2.decimal, 1e-10);

  // Verify the values are in the array
  EXPECT_EQ(42, array(1, 1).number);
  EXPECT_EQ(100, array(2, 3).number);

  // Verify other elements are default-constructed
  EXPECT_EQ(0, array(1, 2).number);
  EXPECT_EQ(0, array(3, 4).number);
}

TEST(RangedArray2DTest, EmplaceValue_ReplacesExisting)
{
  RangedArray2D<Array2MultiArgType> array(1, 2, 1, 2);

  // Set initial values
  array.emplaceValue(1, 1, 11, 1.1);
  array.emplaceValue(1, 2, 12, 1.2);
  array.emplaceValue(2, 1, 21, 2.1);
  array.emplaceValue(2, 2, 22, 2.2);

  // Replace value at (1, 2)
  Array2MultiArgType& ref = array.emplaceValue(1, 2, 120, 12.0);
  EXPECT_EQ(120, ref.number);
  EXPECT_NEAR(12.0, ref.decimal, 1e-10);

  // Verify other values unchanged
  EXPECT_EQ(11, array(1, 1).number);
  EXPECT_EQ(120, array(1, 2).number);
  EXPECT_EQ(21, array(2, 1).number);
  EXPECT_EQ(22, array(2, 2).number);
}

TEST(RangedArray2DTest, Resize_SameSizeNewBounds_Linear)
{
  // Test resize() (linear copy) with same dimensions but shifted bounds.
  RangedArray2D<int> array(1, 3, 1, 3);
  for (int row = 1; row <= 3; ++row)
  {
    for (int col = 1; col <= 3; ++col)
    {
      array(row, col) = row * 10 + col;
    }
  }

  // Same 3x3 dimensions but shifted bounds: [5..7, 10..12].
  array.resize(5, 7, 10, 12, true);
  EXPECT_EQ(3, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());

  // Data should be preserved with new indices.
  for (int row = 5; row <= 7; ++row)
  {
    for (int col = 10; col <= 12; ++col)
    {
      EXPECT_EQ((row - 4) * 10 + (col - 9), array(row, col));
    }
  }
}

TEST(RangedArray2DTest, Resize_NoCopy)
{
  // Test resize(..., false) re-allocates without copying data.
  RangedArray2D<int> array(1, 3, 1, 4);
  array.init(42);

  // Resize without copy to different dimensions.
  array.resize(1, 5, 1, 2, false);
  EXPECT_EQ(5, array.getNumberOfRows());
  EXPECT_EQ(2, array.getNumberOfColumns());

  // Resize without copy to same dimensions (no-op for allocation, but bounds may differ).
  array.init(7);
  array.resize(10, 14, 20, 21, false);
  EXPECT_EQ(5, array.getNumberOfRows());
  EXPECT_EQ(2, array.getNumberOfColumns());
  EXPECT_EQ(10, array.getLowerRow());
  EXPECT_EQ(20, array.getLowerCol());
}

TEST(RangedArray2DTest, ResizeWithTrim_GrowPreservesOldRegion)
{
  // Verify that the preserved sub-matrix is intact after growing.
  // New (uncopied) elements are uninitialized for POD types, so only
  // the old region is checked.
  RangedArray2D<int> array(1, 2, 1, 2);
  array.init(99);

  // Grow from 2x2 to 4x3.
  array.resizeWithTrim(1, 4, 1, 3, true);
  EXPECT_EQ(4, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());

  // Old 2x2 region should be preserved.
  for (int row = 1; row <= 2; ++row)
  {
    for (int col = 1; col <= 2; ++col)
    {
      EXPECT_EQ(99, array(row, col));
    }
  }
}

// ============================================================================
// Zero-based (size_t) construction mode tests
// ============================================================================

TEST(RangedArray2DTest, SizeConstructor_AllocatesCorrectly)
{
  const size_t       nbRows = 3;
  const size_t       nbCols = 4;
  RangedArray2D<int> array(nbRows, nbCols);

  EXPECT_EQ(nbRows, static_cast<size_t>(array.getNumberOfRows()));
  EXPECT_EQ(nbCols, static_cast<size_t>(array.getNumberOfColumns()));
  EXPECT_EQ(nbRows * nbCols, array.size());
  EXPECT_EQ(0, array.getLowerRow());
  EXPECT_EQ(0, array.getLowerCol());
  EXPECT_EQ(static_cast<int>(nbRows) - 1, array.getUpperRow());
  EXPECT_EQ(static_cast<int>(nbCols) - 1, array.getUpperCol());
  EXPECT_TRUE(array.isDeletable());
}

TEST(RangedArray2DTest, SizeConstructor_AtAccess)
{
  const size_t       nbRows = 3;
  const size_t       nbCols = 5;
  RangedArray2D<int> array(nbRows, nbCols);

  for (size_t row = 0; row < nbRows; ++row)
  {
    for (size_t col = 0; col < nbCols; ++col)
    {
      array.changeAt(row, col) = static_cast<int>(row * 100 + col);
    }
  }

  for (size_t row = 0; row < nbRows; ++row)
  {
    for (size_t col = 0; col < nbCols; ++col)
    {
      EXPECT_EQ(static_cast<int>(row * 100 + col), array.at(row, col));
    }
  }
}

TEST(RangedArray2DTest, SizeConstructor_LegacyOperatorZeroBased)
{
  // When getLowerRow/Col == 0, operator()(row, col) is also 0-based
  RangedArray2D<int> array(static_cast<size_t>(2), static_cast<size_t>(3));
  array(0, 0) = 1;
  array(0, 1) = 2;
  array(1, 2) = 9;

  EXPECT_EQ(1, array.at(0, 0));
  EXPECT_EQ(2, array.at(0, 1));
  EXPECT_EQ(9, array.at(1, 2));
}

TEST(RangedArray2DTest, SizeConstructor_BufferReuse_NotOwner)
{
  int                buf[6] = {1, 2, 3, 4, 5, 6};
  RangedArray2D<int> array(buf, 2, 3);

  EXPECT_FALSE(array.isDeletable());
  EXPECT_EQ(2, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());
  EXPECT_EQ(0, array.getLowerRow());
  EXPECT_EQ(0, array.getLowerCol());
}

TEST(RangedArray2DTest, SizeConstructor_BufferReuse_DataPreserved)
{
  // Row-major layout: buf[row * nbCols + col]
  int                buf[6] = {10, 20, 30, 40, 50, 60};
  RangedArray2D<int> array(buf, 2, 3);

  EXPECT_EQ(10, array.at(0, 0));
  EXPECT_EQ(20, array.at(0, 1));
  EXPECT_EQ(30, array.at(0, 2));
  EXPECT_EQ(40, array.at(1, 0));
  EXPECT_EQ(50, array.at(1, 1));
  EXPECT_EQ(60, array.at(1, 2));
}

TEST(RangedArray2DTest, SizeConstructor_Resize_Grow)
{
  RangedArray2D<int> array(static_cast<size_t>(2), static_cast<size_t>(2));
  array.init(7);

  array.resize(static_cast<size_t>(3), static_cast<size_t>(3), true);

  EXPECT_EQ(3, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());
  // Original 2x2 values (linear copy) should be preserved in first 4 elements
  EXPECT_EQ(7, array.at(0, 0));
  EXPECT_EQ(7, array.at(0, 1));
}

TEST(RangedArray2DTest, SizeConstructor_Resize_NoData)
{
  RangedArray2D<int> array(static_cast<size_t>(3), static_cast<size_t>(4));
  array.init(5);

  array.resize(static_cast<size_t>(2), static_cast<size_t>(2), false);

  EXPECT_EQ(2, array.getNumberOfRows());
  EXPECT_EQ(2, array.getNumberOfColumns());
  EXPECT_EQ(0, array.getLowerRow());
  EXPECT_EQ(0, array.getLowerCol());
  EXPECT_TRUE(array.isDeletable());
}

TEST(RangedArray2DTest, SizeConstructor_ResizeWithTrim_GrowPreserves)
{
  RangedArray2D<int> array(static_cast<size_t>(2), static_cast<size_t>(2));
  array.init(42);

  array.resizeWithTrim(static_cast<size_t>(3), static_cast<size_t>(3), true);

  EXPECT_EQ(3, array.getNumberOfRows());
  EXPECT_EQ(3, array.getNumberOfColumns());
  // Original 2x2 corner should be preserved
  for (size_t row = 0; row < 2; ++row)
  {
    for (size_t col = 0; col < 2; ++col)
    {
      EXPECT_EQ(42, array.at(row, col));
    }
  }
}

//==================================================================================================

TEST(ArrayRangeTest, WideSignedBoundsPreserveRebaseArithmetic)
{
  const int         min = std::numeric_limits<int>::min();
  const int         max = std::numeric_limits<int>::max();
  RangedArray<char> line(min, min + 2);
  line.init(7);
  EXPECT_EQ(line.getUpper(), min + 2);
  line.updateUpperBound(max);
  EXPECT_EQ(line.getLower(), max - 2);
  EXPECT_EQ(line.getUpper(), max);
  EXPECT_EQ(line.getValue(max), 7);
  line.updateUpperBound(min + 2);
  EXPECT_EQ(line.getLower(), min);
  EXPECT_EQ(line.getValue(min + 2), 7);

  const int           row = min / 2 - 1;
  RangedArray2D<char> shiftedGrid(row, row, max - 1, max);
  shiftedGrid.init(9);
  EXPECT_EQ(shiftedGrid.size(), size_t(2));
  EXPECT_EQ(shiftedGrid.getUpperRow(), row);
  EXPECT_EQ(shiftedGrid.getUpperCol(), max);
  EXPECT_EQ(shiftedGrid.getValue(row, max), 9);
  EXPECT_EQ(RangedArray2D<char>::getBeginPosition(row, row, max - 1, max), -4);
  EXPECT_EQ(RangedArray2D<char>::getLastPosition(row, row, max - 1, max), -3);

  RangedArray2D<char> grid(0, 2, 0, 1);
  grid.init(7);
  grid.updateUpperRow(min + 2);
  grid.updateUpperCol(max);
  EXPECT_EQ(grid.getLowerRow(), min);
  EXPECT_EQ(grid.getLowerCol(), max - 1);
  EXPECT_EQ(grid.getValue(min + 2, max), 7);
  grid.updateUpperRow(max);
  grid.updateUpperCol(min + 1);
  EXPECT_EQ(grid.getLowerRow(), max - 2);
  EXPECT_EQ(grid.getLowerCol(), min);
  EXPECT_EQ(grid.getValue(max, min), 7);
}

//==================================================================================================

TEST(ArrayRangeTest, EmptyStorageCopyAndMovePreserveDimensions)
{
  for (const bool isEmptyRow : {false, true})
  {
    const size_t             rows = isEmptyRow ? 0 : 3;
    const size_t             cols = isEmptyRow ? 3 : 0;
    const RangedArray2D<int> source(rows, cols);
    EXPECT_EQ(source.getUpperRow(), isEmptyRow ? -1 : 2);
    EXPECT_EQ(source.getUpperCol(), isEmptyRow ? 2 : -1);
    RangedArray2D<int> copy(source);
    EXPECT_EQ(copy.getRowSize(), rows);
    EXPECT_EQ(copy.getColSize(), cols);
    RangedArray2D<int> moved(std::move(copy));
    EXPECT_EQ(moved.getRowSize(), rows);
    EXPECT_EQ(moved.getColSize(), cols);
  }
}
