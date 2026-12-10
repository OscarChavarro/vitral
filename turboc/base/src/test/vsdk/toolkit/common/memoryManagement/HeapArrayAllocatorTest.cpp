#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"

/*
C++ port note: the length of the buffer is a `long` (256 * 256 * 4 + 3
passes the 16 bit `int` of Turbo C++).
*/

TEST(HeapArrayAllocatorTest, TheArraysComeFilledWithZeros)
{
    // 1. Arrange: arrays that had other values
    HeapArrayAllocator *allocator = HeapArrayAllocator::getInstance();
    const long bufferLength = 256L * 256L * 4L + 3L;
    ArrayList<char> bytes;
    bytes.add('x');
    ArrayList<double> doubles;
    doubles.add(2.5);
    ArrayList<int> ints;
    ArrayList<unsigned int> unsignedInts;
    ArrayList<float> floats;
    ArrayList<char> buffer;
    long i;

    // Action
    allocator->allocateUint8(bytes, 5);
    allocator->allocateFloat64(doubles, 3);
    allocator->allocateInt32(ints, 4);
    allocator->allocateUint32(unsignedInts, 2);
    allocator->allocateFloat32(floats, 6);
    allocator->allocateUint8Buffer(buffer, bufferLength);

    // Assert
    ASSERT_EQ(5, bytes.size());
    for ( i = 0; i < bytes.size(); i++ ) {
        EXPECT_EQ(0, bytes.get(i));
    }
    ASSERT_EQ(3, doubles.size());
    EXPECT_EQ(0.0, doubles.get(0));
    EXPECT_EQ(0.0, doubles.get(2));
    ASSERT_EQ(4, ints.size());
    EXPECT_EQ(0, ints.get(3));
    ASSERT_EQ(2, unsignedInts.size());
    EXPECT_EQ(0u, unsignedInts.get(1));
    ASSERT_EQ(6, floats.size());
    EXPECT_EQ(0.0f, floats.get(5));
    ASSERT_EQ(bufferLength, buffer.size());
    for ( i = 0; i < buffer.size(); i++ ) {
        ASSERT_EQ(0, buffer.get(i));
    }
}

TEST(HeapArrayAllocatorTest, ANegativeOrZeroLengthGivesAnEmptyArray)
{
    // 1. Arrange
    HeapArrayAllocator *allocator = HeapArrayAllocator::getInstance();
    ArrayList<char> bytes;
    bytes.add('x');
    ArrayList<int> ints;
    ints.add(7);

    // Action
    allocator->allocateUint8Buffer(bytes, -4);
    allocator->allocateInt32(ints, 0);

    // Assert
    EXPECT_EQ(0, bytes.size());
    EXPECT_EQ(0, ints.size());
}

VITRAL_TEST_MAIN()
