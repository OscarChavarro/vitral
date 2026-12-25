#ifndef __ARRAY_LIST_TXX__
#define __ARRAY_LIST_TXX__

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/Comparator.h"
#include "java/util/Objects.h"
namespace java {

/**
Result of a Java comparator (`int`, negative when the first argument goes
before the second one) or of a C++ ordering predicate (`bool`, "is less").
*/
inline bool
_goesBefore(int comparison)
{
    return comparison < 0;
}

inline bool
_goesBefore(bool isLess)
{
    return isLess;
}

template <class T>
ArrayList<T>::ArrayList() {
    // As Java's ArrayList: no storage until the first add (an element type
    // may itself hold an ArrayList of its own type), then capacity 10
    maxSize = 0;
    defaultCapacity = true;
    init();
}

template <class T>
ArrayList<T>::ArrayList(long initialCapacity) {
    if ( initialCapacity < 0 ) {
        throw IllegalArgumentException(
            String("Illegal Capacity: ") + String::valueOf(initialCapacity));
    }
    maxSize = initialCapacity;
    defaultCapacity = false;
    init();
}

/**
As `java.util.ArrayList`: grows by half of the capacity, so that adding n
elements takes O(n) time, and at least to `minCapacity`.
*/
template <class T>
long int
ArrayList<T>::newCapacity(long int minCapacity) const {
    if ( maxSize == 0 && defaultCapacity ) {
        return minCapacity > 10 ? minCapacity : 10;
    }
    const long int grown = maxSize + maxSize / 2;
    return minCapacity > grown ? minCapacity : grown;
}

template <class T>
ArrayList<T>::~ArrayList() {
    dispose();
}

template <class T>
void
ArrayList<T>::dispose() {
    if ( Data ) {
        delete[] Data;
        Data = nullptr;
    }
    currentSize = 0;
    maxSize = 0;
}

template <class T>
ArrayList<T>::ArrayList(const ArrayList<T>& other)
    : currentSize(other.currentSize)
    , maxSize(other.currentSize)
    , Data(nullptr)
    , defaultCapacity(false)
{
    if (maxSize > 0) {
        Data = new T[maxSize];
        for (long int i = 0; i < currentSize; i++) {
            Data[i] = other.Data[i];
        }
    }
}

template <class T> ArrayList<T>&
ArrayList<T>::operator=(const ArrayList<T>& other)
{
    if (this == &other) return *this;
    delete[] Data;
    currentSize = other.currentSize;
    maxSize = other.currentSize;
    Data = nullptr;
    if (maxSize > 0) {
        Data = new T[maxSize];
        for (long int i = 0; i < currentSize; i++) {
            Data[i] = other.Data[i];
        }
    }
    return *this;
}

template <class T>
ArrayList<T>::ArrayList(ArrayList<T>&& other) noexcept
    : currentSize(other.currentSize)
    , maxSize(other.maxSize)
    , Data(other.Data)
    , defaultCapacity(other.defaultCapacity)
{
    other.Data = nullptr;
    other.currentSize = 0;
    other.maxSize = 0;
}

template <class T> ArrayList<T>&
ArrayList<T>::operator=(ArrayList<T>&& other) noexcept
{
    if (this == &other) return *this;
    delete[] Data;
    currentSize = other.currentSize;
    maxSize = other.maxSize;
    Data = other.Data;
    other.Data = nullptr;
    other.currentSize = 0;
    other.maxSize = 0;
    return *this;
}

template <class T> bool
ArrayList<T>::add(T voxelData)
{
    if ( currentSize >= maxSize ) {
        grow(currentSize + 1);
    }
    Data[currentSize] = voxelData;
    currentSize++;
    return true;
}

template <class T> long int
ArrayList<T>::size() const {
    return currentSize;
}

template <class T> T &
ArrayList<T>::get(long int i) {
    return Data[Objects::checkIndex(i, currentSize)];
}

template <class T> const T &
ArrayList<T>::get(long int i) const {
    return Data[Objects::checkIndex(i, currentSize)];
}

template <class T> void
ArrayList<T>::ensureCapacity(long int minCapacity) {
    if ( minCapacity > maxSize ) {
        grow(minCapacity);
    }
}

template <class T> void
ArrayList<T>::grow(long int minCapacity) {
    const long int capacity = newCapacity(minCapacity);
    /// OWN: handed to `Data`.
    T* newData = new T[capacity];
    // The array and the size in local variables: a store of a char may
    // change any memory, so the fields would be read again for each element
    /// BORROW: `Data`; valid in this function; never deleted here.
    const T *oldDataRef = Data;
    const long int count = currentSize;
    for (long int i = 0; i < count; i++) {
        newData[i] = oldDataRef[i];
    }
    delete[] Data;
    Data = newData;
    maxSize = capacity;
}

/**
As `java.util.List.add(int, E)`: inserts `elem` at `pos` and shifts the
elements from `pos` on one place to the right. `pos == size()` appends.
@throws IndexOutOfBoundsException when `pos < 0` or `pos > size()`; the
list is left unchanged
*/
template <class T> void
ArrayList<T>::add(long int pos, T elem)
{
    if ( pos < 0 || pos > currentSize ) {
        throw IndexOutOfBoundsException(
            String("Index: ") + String::valueOf(pos) + ", Size: " + String::valueOf(currentSize));
    }
    // Grows (when full) with the same policy as add(T), which copies `elem`
    // before any storage is released
    add(elem);
    for ( long int i = currentSize - 1; i > pos; i-- ) {
        Data[i] = Data[i - 1];
    }
    Data[pos] = elem;
}

/**
As `java.util.List.remove(int)`: removes the element at `pos` and shifts the
following ones one place to the left.
@throws IndexOutOfBoundsException when `pos < 0` or `pos >= size()`; the
list is left unchanged
*/
template <class T> T
ArrayList<T>::remove(long int pos)
{
    T removed(static_cast<T &&>(Data[Objects::checkIndex(pos, currentSize)]));
    for ( long i = pos; i < size()-1; i++ ) {
        Data[i] = Data[i+1];
    }
    currentSize--;
    return removed;
}

template <class T>
template <class U>
typename _ArrayListElementRemoval<U>::type
ArrayList<T>::remove(const typename _ArrayListElementRemoval<U>::element &data)
{
    long int i;
    for ( i = 0; i < size(); i++ ) {
        if ( Objects::equals(Data[i], data) ) {
            remove(i);
            return true;
        }
    }
    return false;
}

template <class T> T
ArrayList<T>::set(long int pos, T elem) {
    T previous(static_cast<T &&>(Data[Objects::checkIndex(pos, currentSize)]));
    Data[pos] = static_cast<T &&>(elem);
    return previous;
}

template <class T> void
ArrayList<T>::clear() {
    currentSize = 0;
}

template <class T> bool
ArrayList<T>::isEmpty() const {
    return currentSize == 0;
}

template <class T> long int
ArrayList<T>::indexOf(const T &elem) const {
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( Objects::equals(Data[i], elem) ) {
            return i;
        }
    }
    return -1;
}

template <class T> bool
ArrayList<T>::contains(const T &elem) const {
    return indexOf(elem) >= 0;
}

template <class T> bool
ArrayList<T>::addAll(const ArrayList<T> &other) {
    const long int count = other.currentSize;
    if ( count == 0 ) {
        return false;
    }
    const long int needed = currentSize + count;
    ensureCapacity(needed);
    // Read after ensureCapacity: when other is this list, its elements are
    // copied after themselves, into the free part of the same array. The
    // arrays in local variables, as in ensureCapacity
    /// BORROW: storage of the other list; valid in this function; never deleted here.
    const T *sourceRef = other.Data;
    /// BORROW: free part of the storage of this list; valid in this function; never deleted here.
    T *targetRef = Data + currentSize;
    for ( long int i = 0; i < count; i++ ) {
        targetRef[i] = sourceRef[i];
    }
    currentSize = needed;
    return true;
}

template <class T> bool
ArrayList<T>::equals(const ArrayList<T> &other) const {
    if ( currentSize != other.currentSize ) {
        return false;
    }
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( !Objects::equals(Data[i], other.Data[i]) ) {
            return false;
        }
    }
    return true;
}

template <class T>
template <class C>
void
ArrayList<T>::mergeSort(T *bufferRef, long int from, long int to, const C &comparator)
{
    if ( to - from < 2 ) {
        return;
    }
    long int middle = from + (to - from) / 2;
    mergeSort(bufferRef, from, middle, comparator);
    mergeSort(bufferRef, middle, to, comparator);
    // Only "goes before" questions are asked (as the C++ ordering
    // predicates do), so both kinds of comparators give the same result
    if ( !_goesBefore(_compareWith(comparator, Data[middle], Data[middle - 1])) ) {
        return;
    }
    long int i;
    for ( i = from; i < middle; i++ ) {
        bufferRef[i] = Data[i];
    }
    long int left = from;
    long int right = middle;
    long int target = from;
    while ( left < middle && right < to ) {
        // Takes the right element only when strictly smaller: stable
        if ( _goesBefore(_compareWith(comparator, Data[right], bufferRef[left])) ) {
            Data[target++] = Data[right++];
        }
        else {
            Data[target++] = bufferRef[left++];
        }
    }
    while ( left < middle ) {
        Data[target++] = bufferRef[left++];
    }
}

template <class T>
void
ArrayList<T>::sort(decltype(nullptr)) {
    sort(_NaturalOrderComparator<T>());
}

template <class T>
template <class C>
void
ArrayList<T>::sort(const C &comparator) {
    if ( currentSize < 2 ) {
        return;
    }
    /// OWN: workspace of the merges; deleted at the end of this function.
    T *buffer = new T[currentSize];
    try {
        mergeSort(buffer, 0, currentSize, comparator);
    }
    catch ( ... ) {
        // The comparator can throw
        delete[] buffer;
        throw;
    }
    delete[] buffer;
}

template <class T>
Iterator<T>
ArrayList<T>::iterator() const
{
    class ArrayListIterator : public Iterator<T> {
      public:
        /// BORROW: `listRef`: list traversed; must outlive the iterator; never deleted here.
        explicit ArrayListIterator(const ArrayList<T> *listRef)
        {
            this->sourceRef = listRef;
            this->sizeOf = &ArrayListIterator::count;
            this->elementAt = &ArrayListIterator::at;
        }

        /// BORROW: `listRef`: valid during the call; never deleted here.
        static long
        count(const void *listRef)
        {
            return static_cast<const ArrayList<T> *>(listRef)->size();
        }

        /// BORROW: `listRef`: valid during the call; never deleted here.
        static const T &
        at(const void *listRef, long index)
        {
            return static_cast<const ArrayList<T> *>(listRef)->get(index);
        }
    };
    return ArrayListIterator(this);
}

}

#endif
