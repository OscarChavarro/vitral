#ifndef __COUNTING_ARRAY_ALLOCATOR__
#define __COUNTING_ARRAY_ALLOCATOR__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"

/**
Support for the tests of the classes whose arrays can be moved to a given
allocator: it uses the heap, and remembers what it was asked for. An object without
data has no array in Java and an empty one in C++, which is not counted.
*/
class CountingArrayAllocator : public ArrayAllocator {
  private:
    int allocations;
    long int lastLength;

    template <class T>
    void record(java::ArrayList<T> &outArray, long int length)
    {
        if ( length != 0 ) {
            allocations++;
            lastLength = length;
        }
        outArray = java::ArrayList<T>();
        for ( long int i = 0; i < length; i++ ) {
            outArray.add(T());
        }
    }

  public:
    CountingArrayAllocator() : allocations(0), lastLength(0) {}

    /// @return the number of arrays created
    int getAllocations() const { return allocations; }

    /// @return the number of elements of the last array
    long int getLastLength() const { return lastLength; }

    void allocateFloat64(java::ArrayList<double> &outArray, long int length) override { record(outArray, length); }
    void allocateFloat32(java::ArrayList<float> &outArray, long int length) override { record(outArray, length); }
    void allocateInt32(java::ArrayList<int> &outArray, long int length) override { record(outArray, length); }
    void allocateUint8(java::ArrayList<char> &outArray, long int length) override { record(outArray, length); }
    void allocateUint32(java::ArrayList<unsigned int> &outArray, long int length) override { record(outArray, length); }
    void allocateUint8Buffer(java::ArrayList<char> &outArray, long int length) override { record(outArray, length); }
};

#endif
