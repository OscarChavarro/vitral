#ifndef __JAVA_ARRAYS_TXX__
#define __JAVA_ARRAYS_TXX__

#include "java/util/ArrayList.txx"
#include "java/util/Arrays.h"
#include "java/util/Comparator.h"

namespace java {

/**
The natural order of `Arrays.sort` as an ordering predicate (internal to it).
Almost all the numbers are different, so they are compared first.
*/
template <class T>
class _ArraysOrder {
  public:
    static bool goesBefore(const T &a, const T &b) { return _naturalOrderLess(a, b); }
};

template <>
class _ArraysOrder<double> {
  public:
    static bool goesBefore(double a, double b) { return a < b || (!(a > b) && isBefore(a, b)); }

  private:
    static bool isBefore(double a, double b);
};

template <>
class _ArraysOrder<float> {
  public:
    static bool goesBefore(float a, float b) { return _ArraysOrder<double>::goesBefore(a, b); }
};

template <class T, class C>
void
Arrays::insertionSort(T *elementsRef, long count, const C &goesBefore) {
    for ( long i = 1; i < count; i++ ) {
        if ( !goesBefore(elementsRef[i], elementsRef[i - 1]) ) {
            continue;
        }
        T element = elementsRef[i];
        long j = i;
        do {
            elementsRef[j] = elementsRef[j - 1];
            j--;
        } while ( j > 0 && goesBefore(element, elementsRef[j - 1]) );
        elementsRef[j] = element;
    }
}

/**
As `ArrayList::sort`: the first half is copied to the buffer, and an element
of the second one goes before only when it is strictly smaller.
*/
template <class T, class C>
void
Arrays::mergeSort(T *elementsRef, long count, T *bufferRef, const C &goesBefore) {
    if ( count < INSERTION_SORT_THRESHOLD ) {
        insertionSort(elementsRef, count, goesBefore);
        return;
    }
    const long middle = count / 2;
    mergeSort(elementsRef, middle, bufferRef, goesBefore);
    mergeSort(elementsRef + middle, count - middle, bufferRef, goesBefore);
    if ( !goesBefore(elementsRef[middle], elementsRef[middle - 1]) ) {
        return;
    }
    for ( long i = 0; i < middle; i++ ) {
        bufferRef[i] = elementsRef[i];
    }
    long left = 0;
    long right = middle;
    long target = 0;
    while ( left < middle && right < count ) {
        if ( goesBefore(elementsRef[right], bufferRef[left]) ) {
            elementsRef[target++] = elementsRef[right++];
        }
        else {
            elementsRef[target++] = bufferRef[left++];
        }
    }
    while ( left < middle ) {
        elementsRef[target++] = bufferRef[left++];
    }
}

template <class T, class C>
void
Arrays::sortElements(T *elementsRef, long count, const C &goesBefore) {
    if ( count < INSERTION_SORT_THRESHOLD ) {
        insertionSort(elementsRef, count, goesBefore);
        return;
    }
    /// OWN: workspace of the merges; deleted at the end of this function.
    T *buffer = new T[count / 2];
    try {
        mergeSort(elementsRef, count, buffer, goesBefore);
    }
    catch ( ... ) {
        // The comparator can throw
        delete[] buffer;
        throw;
    }
    delete[] buffer;
}

template <class T>
void
Arrays::sort(T *arrayRef, long fromIndex, long toIndex) {
    checkRange(fromIndex, toIndex);
    sortElements(arrayRef + fromIndex, toIndex - fromIndex,
        [](const T &a, const T &b) { return _ArraysOrder<T>::goesBefore(a, b); });
}

template <class T, class C>
void
Arrays::sort(T *arrayRef, long fromIndex, long toIndex, const C &comparator) {
    checkRange(fromIndex, toIndex);
    sortElements(arrayRef + fromIndex, toIndex - fromIndex,
        [&comparator](const T &a, const T &b) { return _goesBefore(_compareWith(comparator, a, b)); });
}

template <class T>
void
Arrays::sort(T *arrayRef, long fromIndex, long toIndex, decltype(nullptr)) {
    sort(arrayRef, fromIndex, toIndex);
}

template <class T, class V>
void
Arrays::fill(T *arrayRef, long fromIndex, long toIndex, const V &value) {
    checkRange(fromIndex, toIndex);
    for ( long i = fromIndex; i < toIndex; i++ ) {
        arrayRef[i] = value;
    }
}

}

#endif
