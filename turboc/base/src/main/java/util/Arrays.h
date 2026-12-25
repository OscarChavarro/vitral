#ifndef __ARRAYS__
#define __ARRAYS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Comparator.h"

/**
Natural order of `Arrays.sort` (internal to it): `_naturalOrderLess`, and the
one of Java `Double.compareTo` for the numbers with decimals, where -0.0 goes
before 0.0 and NaN is the last one.
*/
#ifdef __TURBOC__
template <class T> BOOLEAN
vsdkGoesBefore(T a, T b)
{
    return _naturalOrderLess(a, b);
}
#else
template <class T> inline BOOLEAN
vsdkGoesBefore(const T &a, const T &b)
{
    return _naturalOrderLess(a, b);
}
#endif

BOOLEAN vsdkGoesBefore(const double &a, const double &b);
BOOLEAN vsdkGoesBefore(const float &a, const float &b);

/**
@throws IllegalArgumentException when `fromIndex > toIndex`
@throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
*/
void vsdkCheckArrayRange(long fromIndex, long toIndex);

/**
Emulation of `java.util.Arrays`: static operations on arrays.

C++ port notes: legacy compilers have no member templates, so the class itself
is a template on the element type, i.e. `Arrays<int>::fill(array, 0, 9, 1)`.
An array is the address of its first element and its length is not known, so
only the methods with a range are here, and an index over the end is not found
(Java throws `ArrayIndexOutOfBoundsException`).
*/
template <class T>
class Arrays {
  private:
    enum { INSERTION_SORT_THRESHOLD = 44 };

    // The comparator is null for the natural order. All the pointers are
    // BORROW: valid during the call
    static BOOLEAN goesBefore(const Comparator<T> *comparatorRef, const T &a, const T &b);
    static void insertionSort(T *elementsRef, long count, const Comparator<T> *comparatorRef);
    static void mergeSort(T *elementsRef, long count, T *bufferRef,
                          const Comparator<T> *comparatorRef);
    static void sortElements(T *elementsRef, long count, const Comparator<T> *comparatorRef);

  public:
    /**
    Sorts the elements from `fromIndex` to `toIndex`, without the last one, in
    ascending order, and the equal ones keep their order. The numbers with
    decimals are compared as by Java `Double.compareTo`.
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    static void sort(T *arrayRef, long fromIndex, long toIndex);

    /**
    As the other one, in the order of the comparator.
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    static void sort(T *arrayRef, long fromIndex, long toIndex, const Comparator<T> &comparator);

    /**
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    static void fill(T *arrayRef, long fromIndex, long toIndex, const T &value);
};

#include "java/util/Arrays.txx"

#endif
