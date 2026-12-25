#ifndef __JAVA_ARRAYS__
#define __JAVA_ARRAYS__

namespace java {

/**
Emulation of `java.util.Arrays`: static operations on arrays.

C++ port note: an array is the address of its first element and its length is
not known, so only the methods with a range are here, and an index over the
end is not found (Java throws `ArrayIndexOutOfBoundsException`).
*/
class Arrays final {
  private:
    [[noreturn]] static void throwWrongRange(long fromIndex, long toIndex);

    static void
    checkRange(long fromIndex, long toIndex)
    {
        if ( fromIndex > toIndex || fromIndex < 0 ) {
            throwWrongRange(fromIndex, toIndex);
        }
    }

    // A smaller range is sorted by insertion, as in the JDK
    static const long INSERTION_SORT_THRESHOLD = 44;

    // The parameters `elementsRef` and `bufferRef` are BORROW: valid during the call
    template <class T, class C>
    static void insertionSort(T *elementsRef, long count, const C &goesBefore);
    template <class T, class C>
    static void mergeSort(T *elementsRef, long count, T *bufferRef, const C &goesBefore);
    template <class T, class C>
    static void sortElements(T *elementsRef, long count, const C &goesBefore);

  public:
    /**
    Sorts the elements from `fromIndex` to `toIndex`, without the last one, in
    ascending order: the primitive types by their value, with -0.0 before 0.0
    and NaN at the end, as Java `Double.compareTo`; the objects with their
    `compareTo` or their `operator<`, and the equal ones keep their order.
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    template <class T>
    static void sort(T *arrayRef, long fromIndex, long toIndex);

    /**
    Stable, as in Java.
    @param comparator as the one of `ArrayList::sort`: a `Comparator`, a
    function with its convention or a C++ ordering predicate; `nullptr` is the
    natural order
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    template <class T, class C>
    static void sort(T *arrayRef, long fromIndex, long toIndex, const C &comparator);
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    template <class T>
    static void sort(T *arrayRef, long fromIndex, long toIndex, decltype(nullptr));

    /**
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when `fromIndex < 0`
    */
    /// BORROW: `arrayRef`: valid during the call; never deleted here.
    template <class T, class V>
    static void fill(T *arrayRef, long fromIndex, long toIndex, const V &value);
};

}

#include "java/util/Arrays.txx"

#endif
