#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Arrays.h"

template <class T>
BOOLEAN
Arrays<T>::goesBefore(const Comparator<T> *comparatorRef, const T &a, const T &b) {
    if ( comparatorRef == NULL ) {
        return vsdkGoesBefore(a, b);
    }
    return comparatorRef->compare(a, b) < 0;
}

template <class T>
void
Arrays<T>::insertionSort(T *elementsRef, long count, const Comparator<T> *comparatorRef) {
    for ( long i = 1; i < count; i++ ) {
        if ( !goesBefore(comparatorRef, elementsRef[i], elementsRef[i - 1]) ) {
            continue;
        }
        T element = elementsRef[i];
        long j = i;
        do {
            elementsRef[j] = elementsRef[j - 1];
            j--;
        } while ( j > 0 && goesBefore(comparatorRef, element, elementsRef[j - 1]) );
        elementsRef[j] = element;
    }
}

/**
As `ArrayList::sort`: the first half is copied to the buffer, and an element
of the second one goes before only when it is strictly smaller.
*/
template <class T>
void
Arrays<T>::mergeSort(T *elementsRef, long count, T *bufferRef,
                     const Comparator<T> *comparatorRef) {
    if ( count < INSERTION_SORT_THRESHOLD ) {
        insertionSort(elementsRef, count, comparatorRef);
        return;
    }
    const long middle = count / 2;
    mergeSort(elementsRef, middle, bufferRef, comparatorRef);
    mergeSort(elementsRef + middle, count - middle, bufferRef, comparatorRef);
    if ( !goesBefore(comparatorRef, elementsRef[middle], elementsRef[middle - 1]) ) {
        return;
    }
    for ( long i = 0; i < middle; i++ ) {
        bufferRef[i] = elementsRef[i];
    }
    long left = 0;
    long right = middle;
    long target = 0;
    while ( left < middle && right < count ) {
        if ( goesBefore(comparatorRef, elementsRef[right], bufferRef[left]) ) {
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

template <class T>
void
Arrays<T>::sortElements(T *elementsRef, long count, const Comparator<T> *comparatorRef) {
    if ( count < INSERTION_SORT_THRESHOLD ) {
        insertionSort(elementsRef, count, comparatorRef);
        return;
    }
    /// OWN: workspace of the merges; deleted at the end of this function.
    T *buffer = new T[(size_t)(count / 2)];
    try {
        mergeSort(elementsRef, count, buffer, comparatorRef);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        // The comparator can throw
        delete[] buffer;
        throw;
    }
#endif
    delete[] buffer;
}

template <class T>
void
Arrays<T>::sort(T *arrayRef, long fromIndex, long toIndex) {
    vsdkCheckArrayRange(fromIndex, toIndex);
    sortElements(arrayRef + fromIndex, toIndex - fromIndex, (const Comparator<T> *)NULL);
}

template <class T>
void
Arrays<T>::sort(T *arrayRef, long fromIndex, long toIndex, const Comparator<T> &comparator) {
    vsdkCheckArrayRange(fromIndex, toIndex);
    sortElements(arrayRef + fromIndex, toIndex - fromIndex, &comparator);
}

template <class T>
void
Arrays<T>::fill(T *arrayRef, long fromIndex, long toIndex, const T &value) {
    vsdkCheckArrayRange(fromIndex, toIndex);
    for ( long i = fromIndex; i < toIndex; i++ ) {
        arrayRef[i] = value;
    }
}
