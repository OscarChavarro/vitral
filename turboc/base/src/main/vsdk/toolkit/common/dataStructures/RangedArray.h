#ifndef __RANGED_ARRAY__
#define __RANGED_ARRAY__

#include <stddef.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/OutOfMemoryError.h"

#include "vsdk/toolkit/common/VSDK.h"

/**
@return a new array of `size` elements, or NULL when there is no memory for
it or it does not fit in one block of Turbo C++ 3.0 (64 KB). The first
argument only selects `T` (legacy compilers lack explicit template arguments
for functions, see `newArrayListStorage`).
*/
/// OWN (return): new array; the caller deletes it.
template <class T>
T*
newRangedArrayStorage(T*, size_t size)
{
#ifdef __TURBOC__
    if ((unsigned long)size * sizeof(T) > 65000UL) {
        return NULL;
    }
#endif
    return new T[size];
}

/**
 * The class RangedArray represents unidimensional arrays of fixed size known at run time.
 * The range of the index is user defined.
 * An array1 can be constructed with a "C array".
 * This functionality is useful to call methods expecting an Array1.
 * It allows to carry the bounds inside the arrays.
 *
 * Examples:
 * @code
 * Item tab[100]; // an example with a C array
 * RangedArray<Item> ttab (tab[0], 1, 100);
 *
 * RangedArray<Item> tttab (ttab(10), 10, 20); // a slice of ttab
 * @endcode
 * If you want to reindex an array from 1 to Length do:
 * @code
 * RangedArray<Item> tab1 (tab (tab.getLower()), 1, tab.getLength());
 * @endcode
 * Warning: Programs client of such a class must be independent of the range of the first element.
 * Then, a for loop must be written like this
 * @code
 * for (i = A.getLower(); i <= A.getUpper(); i++)
 * @endcode
 *
 * Zero-based (size_t) construction mode:
 * Use RangedArray(size_t theSize) or RangedArray(pointer, size_t) to create
 * a zero-based array (getLower()==0). In this mode at()/changeAt() and the pointers of begin()/end() are the
 * preferred access path - they address elements directly without any offset subtraction.
 * Buffer-reuse variants do NOT own the memory and will not free it on destruction.
 * @code
 * int aBuffer[100];
 * RangedArray<int> aZero(100);      // allocates, lower=0
 * RangedArray<int> aWrap(aBuffer, 100); // wraps aBuffer, lower=0, not owner
 * for (size_t i = 0; i < aWrap.size(); ++i)
 *   aWrap.at(i) = (int)i;
 * @endcode
 *
 * C++ port note: a copy of an array, also of one that wraps storage of another
 * object, has its own storage. `move` is the way to give the storage of an
 * array to another one without copying it. The numbers of a new array are zero.
 */
template <class TheItemType>
class RangedArray {
public:
    /** With 1, the indices and the sizes are checked, and a wrong one
    throws an exception. It is 0 because the check is a good part of the
    time of an access: this constant alone activates it. */
    enum { CHECKED = 0 };

public:
    /** Return the flat storage pointer. */
    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    TheItemType* getData() { return data; }

    /** Return the flat storage pointer. */
    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    const TheItemType* getData() const { return data; }

    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    const TheItemType* begin() const { return data; }

    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    TheItemType* begin() { return data; }

    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    TheItemType* end() { return data + sizeValue; }

    /// BORROW (return): owned by this object, or by who gave it; the caller does not delete it.
    const TheItemType* end() const { return data + sizeValue; }

public:
    /** Return the number of elements in the array. */
    size_t size() const { return sizeValue; }

    /**
     * Return the number of elements as the legacy integer length.
     * @pre size() fits int; use size() for larger arrays.
     */
    int getLength() const { return (int)sizeValue; }

    /** Return TRUE when the array is empty. */
    BOOLEAN isEmpty() const { return sizeValue == 0; }

    /** Return the inclusive lower bound. */
    int getLower() const { return lower; }

    /**
     * Return the inclusive upper bound.
     * For size-based arrays the signed bound must be representable as int.
     */
    int getUpper() const { return (int)((size_t)lower + sizeValue - 1); }

    /** Return TRUE when this array owns its storage. */
    BOOLEAN isDeletable() const { return isOwner; }

    /** Compute the number of elements in an inclusive integer range. */
    static size_t getRangeSize(const int lower, const int upper) { return (size_t)upper - (size_t)lower + 1; }

public:
    // Constructors
    RangedArray() : lower(1), sizeValue(0), data(NULL), isOwner(FALSE) {}

    RangedArray(const int lower, const int upper)
        : lower(lower), sizeValue(0), data(NULL), isOwner(FALSE)
    {
        allocateAndConstruct(getRangeSize(lower, upper));
    }

    RangedArray(const TheItemType& begin, const int lower, const int upper, const BOOLEAN useBuffer = TRUE)
        : lower(lower), sizeValue(0), data(NULL), isOwner(FALSE)
    {
        if (useBuffer) {
            setStorage((TheItemType*)&begin, getRangeSize(lower, upper), lower, FALSE);
        } else {
            allocateAndConstruct(getRangeSize(lower, upper));
        }
    }

    /**
     * Zero-based constructor from first element reference.
     * When useBuffer is true, wraps contiguous storage starting at begin.
     * Otherwise allocates own storage of size elements.
     */
    RangedArray(const TheItemType& begin, const size_t size, const BOOLEAN useBuffer)
        : lower(0), sizeValue(0), data(NULL), isOwner(FALSE)
    {
        if (useBuffer) {
            setStorage((TheItemType*)&begin, size, lower, FALSE);
        } else {
            allocateAndConstruct(size);
        }
    }

    /**
     * Zero-based constructor: allocates size elements with lower bound 0.
     * Use at()/changeAt() or begin()/end() for optimal access (no offset subtraction).
     */
    explicit RangedArray(const size_t size) : lower(0), sizeValue(0), data(NULL), isOwner(FALSE)
    {
        allocateAndConstruct(size);
    }

    /**
     * Zero-based buffer-reuse constructor: wraps an existing C array of size elements.
     * The array does NOT own the buffer and will NOT free it on destruction.
     * Use at()/changeAt() or begin()/end() for optimal access (no offset subtraction).
     */
    /// BORROW: `begin`: the caller deletes it, after this array.
    RangedArray(TheItemType* begin, const size_t size)
        : lower(0), sizeValue(size), data(begin), isOwner(FALSE)
    {}

    /** @return an array whose elements are copies of the value */
    static RangedArray<TheItemType> filled(const int lower, const int upper, const TheItemType& value)
    {
        RangedArray<TheItemType> array(lower, upper);
        array.init(value);
        return array;
    }

    /** Copy constructor */
    RangedArray(const RangedArray<TheItemType>& other)
        : lower(other.lower), sizeValue(0), data(NULL), isOwner(FALSE)
    {
        allocateRaw(other.sizeValue);
        copyItems(data, other.data, sizeValue);
    }

    virtual ~RangedArray() { releaseStorage(); }

    /** Initialise the items with value */
    void init(const TheItemType& value)
    {
        for (size_t iter = 0; iter < sizeValue; iter++) {
            data[iter] = value;
        }
    }

    /**
     * Replaces this array by a copy of other array.
     * Bounds and length are copied from other.
     * When this array wraps an external (non-owned) buffer:
     *  - if other has the same length, values are copied in place into the
     *    external buffer and ownership is unchanged;
     *  - if other has a different length, this array detaches from the
     *    external buffer and allocates a fresh owned buffer.
     * Use copyValues() to preserve this array's bounds.
     */
    RangedArray<TheItemType>& assign(const RangedArray<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        if (other.sizeValue == sizeValue) {
            copyItems(data, other.data, sizeValue);
            lower = other.lower;
            return *this;
        }
        RangedArray<TheItemType> replacement(other);
        return move(replacement);
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same length as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    RangedArray<TheItemType>& copyValues(const RangedArray<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        if (CHECKED && (sizeValue != other.sizeValue)) {
            throw IllegalArgumentException("RangedArray::copyValues");
        }
        copyItems(data, other.data, smaller(sizeValue, other.sizeValue));
        return *this;
    }

    /**
     * Move assignment.
     * This array takes the storage of other, which is left empty. If other only wrapped
     * its storage, this array wraps it too.
     */
    RangedArray<TheItemType>& move(RangedArray<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        releaseStorage();
        setStorage(other.data, other.sizeValue, other.lower, other.isOwner);
        other.setStorage(NULL, 0, 1, FALSE);
        return *this;
    }

    /** Assignment operator; @sa assign() */
    RangedArray<TheItemType>& operator=(const RangedArray<TheItemType>& other) { return assign(other); }

    /** @return first element */
    const TheItemType& getFirst() const { return data[0]; }

    /** @return first element */
    TheItemType& changeFirst() { return data[0]; }

    /** @return last element */
    const TheItemType& getLast() const { return data[sizeValue - 1]; }

    /** @return last element */
    TheItemType& changeLast() { return data[sizeValue - 1]; }

    /** Constant value access */
    const TheItemType& getValue(const int index) const
    {
        return data[offsetOf(index, "RangedArray::getValue")];
    }

    /** operator() - alias to Value */
    const TheItemType& operator()(const int index) const { return getValue(index); }

    /** operator[] - alias to Value */
    const TheItemType& operator[](const int index) const { return getValue(index); }

    /** Variable value access */
    TheItemType& changeValue(const int index) { return data[offsetOf(index, "RangedArray::changeValue")]; }

    /** operator() - alias to changeValue */
    TheItemType& operator()(const int index) { return changeValue(index); }

    /** operator[] - alias to changeValue */
    TheItemType& operator[](const int index) { return changeValue(index); }

    /**
     * 0-based checked access independent of getLower()/getUpper().
     * @param[in] index 0-based index in [0, size()-1]
     */
    const TheItemType& at(const size_t index) const
    {
        checkPosition(index);
        return data[index];
    }

    /**
     * 0-based checked mutable access independent of getLower()/getUpper().
     * @param[in] index 0-based index in [0, size()-1]
     */
    TheItemType& changeAt(const size_t index)
    {
        checkPosition(index);
        return data[index];
    }

    /** Set value */
    void setValue(const int index, const TheItemType& item)
    {
        data[offsetOf(index, "RangedArray::setValue")] = item;
    }

    /** Changes the lowest bound. Do not move data */
    void updateLowerBound(const int lower) { this->lower = lower; }

    /** Changes the upper bound. Do not move data */
    void updateUpperBound(const int upper) { lower = (int)((size_t)upper - sizeValue + 1); }

    /**
     * Resizes the array to specified bounds.
     * No re-allocation will be done if length of array does not change,
     * but existing values will not be discarded if toCopyData set to FALSE.
     * @param lower new lower bound of array
     * @param upper new upper bound of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const int lower, const int upper, const BOOLEAN toCopyData)
    {
        resizeImpl(getRangeSize(lower, upper), lower, toCopyData);
    }

    /**
     * Resizes the array to size elements, keeping the lower bound unchanged.
     * @param size new number of elements
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const size_t size, const BOOLEAN toCopyData) { resizeImpl(size, lower, toCopyData); }

protected:
    /** Check an integer index and return its zero-based offset. */
    /// BORROW: `message`: valid during the call; never deleted here.
    size_t offsetOf(const int index, const char* message) const
    {
        const size_t offset = (size_t)index - (size_t)lower;
        if (CHECKED && (index < lower || offset >= sizeValue)) {
            throw IndexOutOfBoundsException(message);
        }
        return offset;
    }

    /** Check a zero-based index. */
    void checkPosition(const size_t index) const
    {
        if (CHECKED && (index >= sizeValue)) {
            throw IndexOutOfBoundsException("RangedArray::at");
        }
    }

    static size_t smaller(const size_t a, const size_t b) { return a < b ? a : b; }

    /** Replace raw storage state. */
    /// OWN: `pointer`: kept and deleted by this object if `isOwner`; if not, the caller deletes it, after this array.
    void setStorage(TheItemType* pointer, const size_t size, const int lower, const BOOLEAN isOwner)
    {
        data = pointer;
        sizeValue = size;
        this->lower = lower;
        this->isOwner = isOwner;
    }

    /** Release owned storage and reset the array state. */
    void releaseStorage()
    {
        if (isOwner && data != NULL) {
            delete[] data;
        }
        setStorage(NULL, 0, 1, FALSE);
    }

    /**
     * Core resize implementation used by all public resize() overloads.
     * @param newSize new number of elements
     * @param newLower new lower bound value to store
     * @param toCopyData whether to preserve existing elements
     */
    void resizeImpl(const size_t newSize, const int newLower, const BOOLEAN toCopyData)
    {
        if (newSize == sizeValue) {
            lower = newLower;
            return;
        }
        RangedArray<TheItemType> replacement(newSize);
        if (toCopyData) {
            copyItems(replacement.data, data, smaller(newSize, sizeValue));
        }
        replacement.lower = newLower;
        move(replacement);
    }

    /** Copies elements, in the order that also serves for two parts of the same storage. */
    /// BORROW: `target`, `from`: valid during the call; never deleted here.
    static void copyItems(TheItemType* target, const TheItemType* from, const size_t count)
    {
        size_t ind;
        if (target <= from) {
            for (ind = 0; ind < count; ind++) {
                target[ind] = from[ind];
            }
        } else {
            for (ind = count; ind > 0; ind--) {
                target[ind - 1] = from[ind - 1];
            }
        }
    }

private:
    /** Gives storage to an array that has none. */
    void allocateRaw(const size_t size)
    {
        if (size == 0) {
            return;
        }
        data = newRangedArrayStorage((TheItemType*)NULL, size);
        if (data == NULL) {
            throw OutOfMemoryError("RangedArray::allocate");
        }
        sizeValue = size;
        isOwner = TRUE;
    }

    void allocateAndConstruct(const size_t size)
    {
        allocateRaw(size);
        init(vsdkDefaultValue((TheItemType*)NULL));
    }

private:
    int lower;
    size_t sizeValue;
    /// OWN: when `isOwner`, deleted in `releaseStorage`; if not, storage of the caller, which must
    /// outlive this array.
    TheItemType* data;
    BOOLEAN isOwner;
};

#endif
