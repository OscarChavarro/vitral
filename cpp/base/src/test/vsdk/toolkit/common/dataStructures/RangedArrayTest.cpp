#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <random>
#include <vector>
#include <utility>

TEST(RangedArrayTest, DefaultConstructor)
{
  RangedArray<int> array;

  EXPECT_EQ(0, array.getLength());
  EXPECT_TRUE(array.isEmpty());
  EXPECT_EQ(1, array.getLower());
  EXPECT_EQ(0, array.getUpper());
}

TEST(RangedArrayTest, EmptyRanges)
{
  RangedArray<int> array;

  EXPECT_EQ(array.begin(), array.end());
  EXPECT_EQ(array.cbegin(), array.cend());

  int count = 0;
  for (const int value : array)
  {
    (void)value;
    ++count;
  }
  EXPECT_EQ(0, count);
}

TEST(RangedArrayTest, ConstructorWithBounds)
{
  // Test constructor with explicit bounds
  RangedArray<int> array(1, 5);
  EXPECT_EQ(5u, array.size());
  EXPECT_EQ(1, array.getLower());
  EXPECT_EQ(5, array.getUpper());
}

TEST(RangedArrayTest, ConstructorWithSizeTUpperUsesBounds)
{
  const size_t     upper = 3;
  RangedArray<int> array(1, upper);

  EXPECT_TRUE(array.isDeletable());
  EXPECT_EQ(3u, array.size());
  EXPECT_EQ(1, array.getLower());
  EXPECT_EQ(3, array.getUpper());

  array.changeValue(1) = 10;
  array.changeValue(2) = 20;
  array.changeValue(3) = 30;

  EXPECT_EQ(10, array.getValue(1));
  EXPECT_EQ(20, array.getValue(2));
  EXPECT_EQ(30, array.getValue(3));
}

TEST(RangedArrayTest, ReferenceSizeConstructorRequiresExplicitBufferPolicy)
{
  int buffer[3] = {1, 2, 3};

  RangedArray<int> view(buffer[0], size_t(3), true);
  EXPECT_FALSE(view.isDeletable());
  EXPECT_EQ(0, view.getLower());
  EXPECT_EQ(2, view.getUpper());
  EXPECT_EQ(buffer, &view.changeFirst());
  view.changeAt(1) = 20;
  EXPECT_EQ(20, buffer[1]);

  RangedArray<int> owned(buffer[0], size_t(3), false);
  EXPECT_TRUE(owned.isDeletable());
  EXPECT_EQ(0, owned.getLower());
  EXPECT_EQ(2, owned.getUpper());
  EXPECT_NE(buffer, &owned.changeFirst());
}

TEST(RangedArrayTest, ConstructorWithNegativeBounds)
{
  // Test constructor with negative bounds
  RangedArray<int> array(-3, 2);
  EXPECT_EQ(6u, array.size());
  EXPECT_EQ(-3, array.getLower());
  EXPECT_EQ(2, array.getUpper());
}

TEST(RangedArrayTest, AssignmentValue)
{
  RangedArray<int> array(1, 5);

  // Initialize array
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    array(i) = i * 10;
  }

  // Verify values
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    EXPECT_EQ(i * 10, array(i));
  }

  // Test Value vs operator()
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    EXPECT_EQ(array.getValue(i), array(i));
  }
}

TEST(RangedArrayTest, CopyConstructor)
{
  RangedArray<int> array1(1, 5);

  // Initialize array
  for (int i = array1.getLower(); i <= array1.getUpper(); i++)
  {
    array1(i) = i * 10;
  }

  // Copy construct
  RangedArray<int> array2(array1);

  // Verify copy
  EXPECT_EQ(array1.getLength(), array2.getLength());
  EXPECT_EQ(array1.getLower(), array2.getLower());
  EXPECT_EQ(array1.getUpper(), array2.getUpper());

  for (int i = array1.getLower(); i <= array1.getUpper(); i++)
  {
    EXPECT_EQ(array1(i), array2(i));
  }

  // Modify original to ensure deep copy
  array1(3) = 999;
  EXPECT_NE(array1(3), array2(3));
}

TEST(RangedArrayTest, ValueAccess)
{
  RangedArray<int> array(1, 5);

  // Set values
  for (int i = 1; i <= 5; i++)
  {
    array.setValue(i, i * 10);
  }

  // Check values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, array.getValue(i));
    EXPECT_EQ(i * 10, array(i)); // Using operator()
  }
}

TEST(RangedArrayTest, ChangeValueAccess)
{
  RangedArray<int> array(1, 5);

  // Set values using changeValue
  for (int i = 1; i <= 5; i++)
  {
    array.changeValue(i) = i * 10;
  }

  // Check values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, array(i));
  }

  // Modify values through references
  for (int i = 1; i <= 5; i++)
  {
    array.changeValue(i) += 5;
  }

  // Check modified values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10 + 5, array(i));
  }
}

TEST(RangedArrayTest, AssignmentOperator)
{
  RangedArray<int> array1(1, 5);

  // Initialize array
  for (int i = array1.getLower(); i <= array1.getUpper(); i++)
  {
    array1(i) = i * 10;
  }

  // Test assignment
  RangedArray<int> array2(11, 15);
  array2 = array1;

  // Verify assignment result
  EXPECT_EQ(array1.getLength(), array2.getLength());
  EXPECT_EQ(array1.getLower(), array2.getLower());
  EXPECT_EQ(array1.getUpper(), array2.getUpper());

  for (int i = array1.getLower(); i <= array1.getUpper(); i++)
  {
    EXPECT_EQ(array1(i), array2(i));
  }
}

TEST(RangedArrayTest, AssignmentOperatorDifferentSize)
{
  RangedArray<int> array1(5, 8);
  for (int index = array1.getLower(); index <= array1.getUpper(); ++index)
  {
    array1(index) = index * 10;
  }

  RangedArray<int> array2(1, 2);
  array2 = array1;

  EXPECT_EQ(4, array2.getLength());
  EXPECT_EQ(5, array2.getLower());
  EXPECT_EQ(8, array2.getUpper());
  for (int index = array1.getLower(); index <= array1.getUpper(); ++index)
  {
    EXPECT_EQ(array1(index), array2(index));
  }
}

TEST(RangedArrayTest, AssignmentOperatorReusesSameSizeOwnedStorage)
{
  RangedArray<int> array(1, 6);
  int*             initialPointer = &array.changeFirst();

  RangedArray<int> source(20, 25);
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    source(index) = index * 10;
  }

  array = source;

  EXPECT_EQ(initialPointer, &array.changeFirst());
  EXPECT_EQ(20, array.getLower());
  EXPECT_EQ(25, array.getUpper());
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    EXPECT_EQ(source(index), array(index));
  }
}

TEST(RangedArrayTest, AssignmentOperatorReusesSameSizeExternalBuffer)
{
  int buffer[3] = {0, 0, 0};

  RangedArray<int> array(buffer, 3);
  RangedArray<int> source(7, 9);
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    source(index) = index * 10;
  }

  array = source;

  EXPECT_FALSE(array.isDeletable());
  EXPECT_EQ(7, array.getLower());
  EXPECT_EQ(9, array.getUpper());
  EXPECT_EQ(70, buffer[0]);
  EXPECT_EQ(80, buffer[1]);
  EXPECT_EQ(90, buffer[2]);
}

TEST(RangedArrayTest, AssignmentOperatorDetachesDifferentSizeExternalBuffer)
{
  int buffer[3] = {1, 2, 3};

  RangedArray<int> array(buffer, 3);
  RangedArray<int> source(7, 10);
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    source(index) = index * 10;
  }

  array = source;

  EXPECT_TRUE(array.isDeletable());
  EXPECT_NE(buffer, &array.changeFirst());
  EXPECT_EQ(7, array.getLower());
  EXPECT_EQ(10, array.getUpper());
  EXPECT_EQ(1, buffer[0]);
  EXPECT_EQ(2, buffer[1]);
  EXPECT_EQ(3, buffer[2]);
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    EXPECT_EQ(source(index), array(index));
  }
}

TEST(RangedArrayTest, AssignmentOperatorEmptySource)
{
  RangedArray<int> array(1, 5);
  RangedArray<int> empty;

  array = empty;

  EXPECT_EQ(0, array.getLength());
  EXPECT_EQ(1, array.getLower());
  EXPECT_TRUE(array.isEmpty());
}

TEST(RangedArrayTest, CopyValuesPreservesBounds)
{
  RangedArray<int> source(1, 5);
  for (int index = source.getLower(); index <= source.getUpper(); ++index)
  {
    source(index) = index * 10;
  }

  RangedArray<int> array(11, 15);
  array.copyValues(source);

  EXPECT_EQ(11, array.getLower());
  EXPECT_EQ(15, array.getUpper());
  for (int index = 0; index < array.getLength(); ++index)
  {
    EXPECT_EQ(source(source.getLower() + index), array(array.getLower() + index));
  }
}

TEST(RangedArrayTest, CopyValuesDifferentSize)
{
  [[maybe_unused]] RangedArray<int> array(1, 5);
  [[maybe_unused]] RangedArray<int> source(1, 4);
  if (RangedArray<int>::CHECKED)
  {
    EXPECT_THROW(array.copyValues(source), java::IllegalArgumentException);
  }
}

TEST(RangedArrayTest, Move)
{
  RangedArray<int> array1(1, 5);

  // Initialize array
  for (int i = array1.getLower(); i <= array1.getUpper(); i++)
  {
    array1(i) = i * 10;
  }

  // Test Move method
  RangedArray<int> array2(11, 15);
  array2.move(array1);

  // Verify move result
  EXPECT_EQ(5, array2.getLength());
  EXPECT_EQ(1, array2.getLower());
  EXPECT_EQ(5, array2.getUpper());

  // Original array is not keep referencing the same data
  EXPECT_EQ(array1.getLength(), 0);
  EXPECT_EQ(array1.getLower(), 1);
}

TEST(RangedArrayTest, Init)
{
  RangedArray<int> array(1, 5);

  // Test Init method
  array.init(42);

  // Verify all values initialized
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    EXPECT_EQ(42, array(i));
  }
}

TEST(RangedArrayTest, SetValue)
{
  RangedArray<int> array(1, 5);

  // Test setValue method
  array.setValue(3, 123);

  // Verify value set
  EXPECT_EQ(123, array(3));
}

TEST(RangedArrayTest, FirstLast)
{
  RangedArray<int> array(5, 10);

  array(5)  = 55;
  array(10) = 1010;

  // Test First and Last methods
  EXPECT_EQ(55, array.getFirst());
  EXPECT_EQ(1010, array.getLast());

  // Change First and Last
  array.changeFirst() = 555;
  array.changeLast()  = 10101;

  EXPECT_EQ(555, array.getFirst());
  EXPECT_EQ(10101, array.getLast());
}

TEST(RangedArrayTest, STLIteration)
{
  RangedArray<int> array(1, 5);
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    array(i) = i * 10;
  }

  // Test STL-style iteration
  int index = 1;
  for (const auto& val : array)
  {
    EXPECT_EQ(index * 10, val);
    index++;
  }

  const RangedArray<int>& constArray = array;
  EXPECT_EQ(constArray.begin(), constArray.cbegin());
  EXPECT_EQ(constArray.end(), constArray.cend());

  const auto found = std::find(constArray.cbegin(), constArray.cend(), 30);
  ASSERT_NE(constArray.cend(), found);
  EXPECT_EQ(30, *found);
}

TEST(RangedArrayTest, Resize)
{
  RangedArray<int> array(1, 5);
  for (int i = array.getLower(); i <= array.getUpper(); i++)
  {
    array(i) = i * 10;
  }

  // Test Resize method - increasing size
  array.resize(1, 10, true);

  // Check new size
  EXPECT_EQ(10, array.getLength());
  EXPECT_EQ(1, array.getLower());
  EXPECT_EQ(10, array.getUpper());

  // Verify original data preserved
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, array(i));
  }

  // Test Resize method - decreasing size
  RangedArray<int> array2(1, 10);
  for (int i = array2.getLower(); i <= array2.getUpper(); i++)
  {
    array2(i) = i * 10;
  }

  array2.resize(1, 5, true);

  // Check new size
  EXPECT_EQ(5, array2.getLength());
  EXPECT_EQ(1, array2.getLower());
  EXPECT_EQ(5, array2.getUpper());

  // Verify original data preserved
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, array2(i));
  }
}

TEST(RangedArrayTest, ChangeValue)
{
  RangedArray<int> array(1, 5);
  array.init(42);

  // Test changeValue method
  array.changeValue(3) = 123;

  // Verify value changed
  EXPECT_EQ(123, array(3));

  // Verify other values unchanged
  EXPECT_EQ(42, array(1));
  EXPECT_EQ(42, array(2));
  EXPECT_EQ(42, array(4));
  EXPECT_EQ(42, array(5));
}

TEST(RangedArrayTest, IteratorAccess)
{
  RangedArray<int> array(1, 5);
  for (int i = 1; i <= 5; i++)
  {
    array(i) = i * 10;
  }

  // Test iteration using STL-compatible iterators
  int index = 1;
  for (auto it = array.begin(); it != array.end(); ++it, ++index)
  {
    EXPECT_EQ(index * 10, *it);
  }

  // Test range-based for loop
  index = 1;
  for (const auto& value : array)
  {
    EXPECT_EQ(index * 10, value);
    index++;
  }
}

TEST(RangedArrayTest, STLAlgorithmCompatibility_MinMax)
{
  const int        size = 100;
  RangedArray<int> array(1, size);
  std::vector<int> vector;

  std::mt19937                       generator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> distribution(0, RAND_MAX);
  for (int idx = 1; idx <= size; ++idx)
  {
    int val       = distribution(generator);
    array(idx) = val;
    vector.push_back(val);
  }

  auto minOCCT = std::min_element(array.begin(), array.end());
  auto minStd  = std::min_element(vector.begin(), vector.end());

  auto maxOCCT = std::max_element(array.begin(), array.end());
  auto maxStd  = std::max_element(vector.begin(), vector.end());

  EXPECT_EQ(*minOCCT, *minStd);
  EXPECT_EQ(*maxOCCT, *maxStd);
}

TEST(RangedArrayTest, STLAlgorithmCompatibility_Replace)
{
  const int        size = 100;
  RangedArray<int> array(1, size);
  std::vector<int> vector;

  std::mt19937                       generator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> distribution(0, RAND_MAX);
  for (int idx = 1; idx <= size; ++idx)
  {
    int val       = distribution(generator);
    array(idx) = val;
    vector.push_back(val);
  }

  int targetValue = vector.back();
  int newValue    = -1;

  std::replace(array.begin(), array.end(), targetValue, newValue);
  std::replace(vector.begin(), vector.end(), targetValue, newValue);

  EXPECT_TRUE(std::equal(array.begin(), array.end(), vector.begin()));
}

TEST(RangedArrayTest, STLAlgorithmCompatibility_Sort)
{
  const int        size = 100;
  RangedArray<int> array(1, size);
  std::vector<int> vector;

  std::mt19937                       generator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> distribution(0, RAND_MAX);
  for (int idx = 1; idx <= size; ++idx)
  {
    int val       = distribution(generator);
    array(idx) = val;
    vector.push_back(val);
  }

  std::sort(array.begin(), array.end());
  std::sort(vector.begin(), vector.end());

  EXPECT_TRUE(std::equal(array.begin(), array.end(), vector.begin()));
}

// Helper struct for testing in-place construction with multiple arguments
struct Array1MultiArgType
{
  int    number;
  double decimal;

  Array1MultiArgType()
      : number(0),
        decimal(0.0)
  {
  }

  Array1MultiArgType(int number, double decimal)
      : number(number),
        decimal(decimal)
  {
  }
};

TEST(RangedArrayTest, EmplaceValue)
{
  RangedArray<Array1MultiArgType> array(1, 5);

  // Test emplaceValue with multiple constructor arguments
  Array1MultiArgType& ref1 = array.emplaceValue(1, 42, 3.14);
  EXPECT_EQ(42, ref1.number);
  EXPECT_NEAR(3.14, ref1.decimal, 1e-10);

  Array1MultiArgType& ref2 = array.emplaceValue(3, 100, 2.71);
  EXPECT_EQ(100, ref2.number);
  EXPECT_NEAR(2.71, ref2.decimal, 1e-10);

  // Verify the values are in the array
  EXPECT_EQ(42, array(1).number);
  EXPECT_EQ(100, array(3).number);

  // Verify other elements are default-constructed
  EXPECT_EQ(0, array(2).number);
  EXPECT_EQ(0, array(4).number);
  EXPECT_EQ(0, array(5).number);
}

TEST(RangedArrayTest, EmplaceValue_ReplacesExisting)
{
  RangedArray<Array1MultiArgType> array(1, 3);

  // Set initial values
  array.emplaceValue(1, 10, 1.0);
  array.emplaceValue(2, 20, 2.0);
  array.emplaceValue(3, 30, 3.0);

  // Replace value at index 2
  Array1MultiArgType& ref = array.emplaceValue(2, 200, 20.0);
  EXPECT_EQ(200, ref.number);
  EXPECT_NEAR(20.0, ref.decimal, 1e-10);

  // Verify other values unchanged
  EXPECT_EQ(10, array(1).number);
  EXPECT_EQ(200, array(2).number);
  EXPECT_EQ(30, array(3).number);
}

// ============================================================================
// Zero-based (size_t) construction mode tests
// ============================================================================

TEST(RangedArrayTest, SizeConstructor_AllocatesCorrectly)
{
  const size_t     size = 10;
  RangedArray<int> array(size);

  EXPECT_EQ(size, array.size());
  EXPECT_EQ(0, array.getLower());
  EXPECT_EQ(static_cast<int>(size) - 1, array.getUpper());
  EXPECT_FALSE(array.isEmpty());
  EXPECT_TRUE(array.isDeletable());
}

TEST(RangedArrayTest, SizeConstructor_ZeroSize)
{
  RangedArray<int> array(static_cast<size_t>(0));

  EXPECT_EQ(0u, array.size());
  EXPECT_TRUE(array.isEmpty());
}

TEST(RangedArrayTest, SizeConstructor_AtAccess)
{
  const size_t     size = 5;
  RangedArray<int> array(size);

  for (size_t i = 0; i < size; ++i)
  {
    array.changeAt(i) = static_cast<int>(i * 10);
  }

  for (size_t i = 0; i < size; ++i)
  {
    EXPECT_EQ(static_cast<int>(i * 10), array.at(i));
  }
}

TEST(RangedArrayTest, SizeConstructor_IteratorAccess)
{
  const size_t     size = 6;
  RangedArray<int> array(size);

  int fill = 0;
  for (auto& val : array)
  {
    val = fill++;
  }

  int check = 0;
  for (const auto& val : array)
  {
    EXPECT_EQ(check++, val);
  }
  EXPECT_EQ(static_cast<int>(size), check);
}

TEST(RangedArrayTest, SizeConstructor_LegacyValueOperator)
{
  // When lower==0, operator[](i) should also work 0-based
  const size_t     size = 4;
  RangedArray<int> array(size);
  for (size_t i = 0; i < size; ++i)
  {
    array[static_cast<int>(i)] = static_cast<int>(i + 100);
  }
  for (size_t i = 0; i < size; ++i)
  {
    EXPECT_EQ(static_cast<int>(i + 100), array[static_cast<int>(i)]);
  }
}

TEST(RangedArrayTest, SizeConstructor_BufferReuse_NotOwner)
{
  int              buf[8] = {10, 20, 30, 40, 50, 60, 70, 80};
  RangedArray<int> array(buf, 8);

  EXPECT_FALSE(array.isDeletable());
  EXPECT_EQ(8u, array.size());
  EXPECT_EQ(0, array.getLower());
  EXPECT_EQ(7, array.getUpper());
}

TEST(RangedArrayTest, SizeConstructor_BufferReuse_DataPreserved)
{
  int              buf[5] = {1, 2, 3, 4, 5};
  RangedArray<int> array(buf, 5);

  for (size_t i = 0; i < 5; ++i)
  {
    EXPECT_EQ(static_cast<int>(i + 1), array.at(i));
  }
}

TEST(RangedArrayTest, SizeConstructor_BufferReuse_WritesGoToBuffer)
{
  int buf[4] = {0, 0, 0, 0};
  {
    RangedArray<int> array(buf, 4);
    for (size_t i = 0; i < 4; ++i)
    {
      array.changeAt(i) = static_cast<int>(i + 7);
    }
  }
  // After array goes out of scope, buffer should still hold written values
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(i + 7, buf[i]);
  }
}

TEST(RangedArrayTest, SizeConstructor_StdVectorBufferReuse)
{
  std::vector<int> vector = {1, 2, 3, 4};
  RangedArray<int> array(vector.data(), vector.size());

  EXPECT_FALSE(array.isDeletable());
  EXPECT_EQ(vector.size(), array.size());
  array.changeAt(2) = 30;
  EXPECT_EQ(30, vector[2]);
}

TEST(RangedArrayTest, SizeConstructor_Resize_Grow)
{
  RangedArray<int> array(static_cast<size_t>(3));
  array.changeAt(0) = 10;
  array.changeAt(1) = 20;
  array.changeAt(2) = 30;

  array.resize(static_cast<size_t>(5), true);

  EXPECT_EQ(5u, array.size());
  EXPECT_EQ(10, array.at(0));
  EXPECT_EQ(20, array.at(1));
  EXPECT_EQ(30, array.at(2));
}

TEST(RangedArrayTest, SizeConstructor_Resize_Shrink)
{
  RangedArray<int> array(static_cast<size_t>(5));
  for (size_t i = 0; i < 5; ++i)
  {
    array.changeAt(i) = static_cast<int>(i);
  }

  array.resize(static_cast<size_t>(3), true);

  EXPECT_EQ(3u, array.size());
  EXPECT_EQ(0, array.at(0));
  EXPECT_EQ(1, array.at(1));
  EXPECT_EQ(2, array.at(2));
}

TEST(RangedArrayTest, SizeConstructor_Resize_NoData)
{
  RangedArray<int> array(static_cast<size_t>(4));
  array.changeAt(0) = 99;

  array.resize(static_cast<size_t>(6), false);

  EXPECT_EQ(6u, array.size());
  EXPECT_TRUE(array.isDeletable());
}

TEST(RangedArrayTest, SizeConstructor_MoveSemantics)
{
  RangedArray<int> anSrc(static_cast<size_t>(3));
  anSrc.changeAt(0) = 1;
  anSrc.changeAt(1) = 2;
  anSrc.changeAt(2) = 3;

  RangedArray<int> anDst(std::move(anSrc));

  EXPECT_EQ(3u, anDst.size());
  EXPECT_EQ(1, anDst.at(0));
  EXPECT_EQ(2, anDst.at(1));
  EXPECT_EQ(3, anDst.at(2));
  EXPECT_EQ(0u, anSrc.size());
  EXPECT_TRUE(anSrc.isEmpty());
}

//==================================================================================================

TEST(ArrayRangeTest, InclusiveIntegerBounds)
{
  const int min = std::numeric_limits<int>::min();
  const int max = std::numeric_limits<int>::max();
  EXPECT_EQ(RangedArray<int>::getRangeSize(min, min + 2), size_t(3));
  EXPECT_EQ(RangedArray<int>::getRangeSize(max - 2, max), size_t(3));
  EXPECT_EQ(RangedArray<int>::getRangeSize(-2, 2), size_t(5));
  EXPECT_EQ(RangedArray<int>::getRangeSize(5, 4), size_t(0));
}
