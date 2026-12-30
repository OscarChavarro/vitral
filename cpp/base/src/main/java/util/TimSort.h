#ifndef __JAVA_TIM_SORT__
#define __JAVA_TIM_SORT__

#include "java/lang/IllegalArgumentException.h"
#include "java/util/Comparator.h"

namespace java {

/**
Port of `java.util.TimSort` of the JDK (internal to `ArrayList.sort` and
`Arrays.sort`, as in Java): a stable merge sort that takes advantage of the
parts already sorted.

It makes the same comparisons as Java, in the same order, so that also a
comparator that is not consistent (some of Vitral have equal elements that do
not compare as equal) gives the order of a Java program.
@tparam C a `Comparator<T>`, a function `(const T &a, const T &b) -> int`, or a
C++ ordering predicate `(const T &a, const T &b) -> bool`
*/
template <class T, class C>
class TimSort {
  private:
    static const long MIN_MERGE = 32;
    static const long MIN_GALLOP = 7;
    // Enough for 2^31 elements, as in Java
    static const int MAX_RUNS = 49;

    /// BORROW: elements to sort, of the caller; valid during the sort; never deleted here.
    T *aRef;
    /// BORROW: comparator of the caller; valid during the sort; never deleted here.
    const C &comparator;
    long minGallop;
    /// OWN: workspace of the merges, or null; deleted in `ensureCapacity` and in the destructor.
    T *tmp;
    long tmpCapacity;
    int stackSize;
    long runBase[MAX_RUNS];
    long runLen[MAX_RUNS];

    /// BORROW: `aRef`: elements of the caller; valid during the sort; never deleted here.
    TimSort(T *aRef, const C &comparator) :
        aRef(aRef), comparator(comparator), minGallop(MIN_GALLOP), tmp(nullptr), tmpCapacity(0), stackSize(0)
    {
    }

    ~TimSort() { delete[] tmp; }

    TimSort(const TimSort &other);
    TimSort &operator=(const TimSort &other);

    // `compare(a, b) > 0`, that a predicate only tells with the arguments
    // in the other order
    static bool isPositive(int comparison, const C &, const T &, const T &) { return comparison > 0; }
    static bool
    isPositive(bool isLess, const C &comparator, const T &a, const T &b)
    {
        return !isLess && _goesBefore(_compareWith(comparator, b, a));
    }

    /// compare(a, b) < 0
    bool isBefore(const T &a, const T &b) const { return _goesBefore(_compareWith(comparator, a, b)); }
    /// compare(a, b) > 0
    bool
    isAfter(const T &a, const T &b) const
    {
        return isPositive(_compareWith(comparator, a, b), comparator, a, b);
    }

    static long minRunLength(long n);
    void binarySort(long lo, long hi, long start);
    long countRunAndMakeAscending(long lo, long hi);
    void pushRun(long base, long length);
    void mergeCollapse();
    void mergeForceCollapse();
    void mergeAt(int i);
    void ensureCapacity(long count);

    /// BORROW: `elementsRef`: valid during the call; never deleted here.
    long gallopLeft(const T &key, const T *elementsRef, long len, long hint) const;
    /// BORROW: `elementsRef`: valid during the call; never deleted here.
    long gallopRight(const T &key, const T *elementsRef, long len, long hint) const;
    void mergeLo(long base1, long len1, long base2, long len2);
    void mergeHi(long base1, long len1, long base2, long len2);

    /// BORROW: `sourceRef`, `targetRef`: valid during the call; never deleted here.
    static void copyForward(const T *sourceRef, T *targetRef, long count);
    /// BORROW: `sourceRef`, `targetRef`: valid during the call; never deleted here.
    static void copyBackward(const T *sourceRef, T *targetRef, long count);

  public:
    /**
    Sorts the elements from `lo` to `hi` (not included).
    @throws IllegalArgumentException when a comparator that is not consistent
    makes the merge impossible, as in Java
    */
    /// BORROW: `aRef`: elements of the caller; valid during the call; never deleted here.
    static void sort(T *aRef, long lo, long hi, const C &comparator);
};

}

#include "java/util/TimSort.txx"

#endif
