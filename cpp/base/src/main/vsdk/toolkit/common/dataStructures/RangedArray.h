#ifndef __RANGED_ARRAY__
#define __RANGED_ARRAY__

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>
#include <type_traits>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/OutOfMemoryError.h"

/**
Tells if the default constructor of a type does nothing (internal to
`RangedArray`). It is `std::is_trivially_default_constructible`, which the
library of the minimalistic kernel has not.
*/
template <class U>
class _RangedArrayTrivialConstruction {
public:
    static constexpr bool value = __is_trivially_constructible(U);
};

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
 * a zero-based array (getLower()==0). In this mode at()/changeAt() and STL iterators are the
 * preferred access path - they address elements directly without any offset subtraction.
 * Buffer-reuse variants do NOT own the memory and will not free it on destruction.
 * @code
 * int aBuffer[100];
 * RangedArray<int> aZero(100);      // allocates, lower=0
 * RangedArray<int> aWrap(aBuffer, 100); // wraps aBuffer, lower=0, not owner
 * for (size_t i = 0; i < aWrap.size(); ++i)
 *   aWrap.at(i) = static_cast<int>(i);
 * @endcode
 */
template <class TheItemType>
class RangedArray {
public:
    /** With true, the indices and the sizes are checked, and a wrong one
    throws an exception. It is false because the check is a good part of the
    time of an access: this constant alone activates it. */
    static constexpr bool CHECKED = false;

    // Define various type aliases for convenience
    using value_type = TheItemType;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using pointer = TheItemType*;
    using const_pointer = const TheItemType*;
    using reference = TheItemType&;
    using const_reference = const TheItemType&;

    using iterator = pointer;
    using const_iterator = const_pointer;

public:
    /** Return the flat storage pointer. */
    pointer getData() noexcept { return data(); }

    /** Return the flat storage pointer. */
    const_pointer getData() const noexcept { return data(); }

    const_iterator begin() const noexcept { return data(); }

    iterator begin() noexcept { return data(); }

    const_iterator cbegin() const noexcept { return data(); }

    iterator end() noexcept { return sizeValue == 0 ? data() : data() + sizeValue; }

    const_iterator end() const noexcept { return sizeValue == 0 ? data() : data() + sizeValue; }

    const_iterator cend() const noexcept { return sizeValue == 0 ? data() : data() + sizeValue; }

public:
    /** Return the number of elements in the array. */
    size_t size() const noexcept { return sizeValue; }

    /**
     * Return the number of elements as the legacy integer length.
     * @pre size() fits int; use size() for larger arrays.
     */
    int getLength() const noexcept { return static_cast<int>(sizeValue); }

    /** Return TRUE when the array is empty. */
    bool isEmpty() const noexcept { return sizeValue == 0; }

    /** Return the inclusive lower bound. */
    int getLower() const noexcept { return lowerBound; }

    /**
     * Return the inclusive upper bound.
     * For size-based arrays the signed bound must be representable as int.
     */
    int getUpper() const noexcept { return static_cast<int>(static_cast<size_t>(lowerBound) + sizeValue - 1); }

    /** Return TRUE when this array owns its storage. */
    bool isDeletable() const noexcept { return isOwner; }

    /** Compute the number of elements in an inclusive integer range. */
    static size_t getRangeSize(const int lower, const int upper)
    {
        return static_cast<size_t>(upper) - static_cast<size_t>(lower) + 1;
    }

public:
    // Constructors
    RangedArray() noexcept = default;

    explicit RangedArray(const int lower, const int upper)
        : lowerBound(lower), sizeValue(getRangeSize(lower, upper)), pointerValue(nullptr), isOwner(false)
    {
        allocateAndConstruct();
    }

    explicit RangedArray(const_reference begin, const int lower, const int upper, const bool useBuffer = true)
        : lowerBound(lower), sizeValue(getRangeSize(lower, upper)), pointerValue(nullptr), isOwner(false)
    {
        if (useBuffer) {
            setStorage(const_cast<pointer>(&begin), sizeValue, lowerBound, false);
            return;
        }
        allocateAndConstruct();
    }

    /**
     * Zero-based constructor from first element reference.
     * When useBuffer is true, wraps contiguous storage starting at begin.
     * Otherwise allocates own storage of size elements.
     */
    explicit RangedArray(const_reference begin, const size_t size, const bool useBuffer)
        : lowerBound(0), sizeValue(size), pointerValue(nullptr), isOwner(false)
    {
        if (useBuffer) {
            setStorage(const_cast<pointer>(&begin), sizeValue, lowerBound, false);
            return;
        }
        allocateAndConstruct();
    }

    /**
     * Zero-based constructor: allocates size elements with lower bound 0.
     * Use at()/changeAt() or STL iterators for optimal access (no offset subtraction).
     */
    explicit RangedArray(const size_t size) : lowerBound(0), sizeValue(size), pointerValue(nullptr), isOwner(false)
    {
        allocateAndConstruct();
    }

    /**
     * Zero-based buffer-reuse constructor: wraps an existing C array of size elements.
     * The array does NOT own the buffer and will NOT free it on destruction.
     * Use at()/changeAt() or STL iterators for optimal access (no offset subtraction).
     */
    explicit RangedArray(pointer begin, const size_t size)
        : lowerBound(0), sizeValue(size), pointerValue(begin), isOwner(false)
    {}

    /** @return an array whose elements are copies of the value */
    static RangedArray filled(const int lower, const int upper, const_reference value)
    {
        RangedArray array(lower, upper);
        array.init(value);
        return array;
    }

    /** Copy constructor */
    RangedArray(const RangedArray& other)
        : lowerBound(other.lowerBound), sizeValue(other.sizeValue), pointerValue(nullptr), isOwner(false)
    {
        pointer aPointer = allocateRaw();
        if (aPointer == nullptr) {
            return;
        }
        copyConstruct(static_cast<const_pointer>(other.pointerValue), sizeValue);
    }

    /** Move constructor */
    RangedArray(RangedArray&& other) noexcept
        : lowerBound(other.lowerBound),
          sizeValue(other.sizeValue),
          pointerValue(other.pointerValue),
          isOwner(other.isOwner)
    {
        other.lowerBound = 1;
        other.sizeValue = 0;
        other.pointerValue = nullptr;
        other.isOwner = false;
    }

    virtual ~RangedArray()
    {
        if (isOwner) {
            destroy(data(), 0, sizeValue);
        }
        releaseStorage();
    }

    /** Initialise the items with value */
    void init(const_reference value)
    {
        for (size_t iter = 0; iter < sizeValue; iter++) {
            data()[iter] = value;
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
    RangedArray& assign(const RangedArray& other)
    {
        if (&other == this) {
            return *this;
        }
        assignInternal(static_cast<const_pointer>(other.pointerValue), other.sizeValue, other.lowerBound);
        return *this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same length as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    RangedArray& copyValues(const RangedArray& other)
    {
        if (&other == this) {
            return *this;
        }
        if (CHECKED && (sizeValue != other.sizeValue)) {
            throw java::IllegalArgumentException("RangedArray::copyValues");
        }
        const size_t commonSize = smaller(sizeValue, other.sizeValue);
        copyAssign(data(), static_cast<const_pointer>(other.pointerValue), commonSize);
        return *this;
    }

    /**
     * Move assignment.
     * This array will borrow all the data from other.
     * The moved object will keep pointer to the memory buffer and
     * range, but it will not free the buffer on destruction.
     */
    RangedArray& move(RangedArray&& other) noexcept
    {
        if (&other == this) {
            return *this;
        }
        if (isOwner) {
            destroy(data(), 0, sizeValue);
        }
        releaseStorage();
        lowerBound = other.lowerBound;
        sizeValue = other.sizeValue;
        pointerValue = other.pointerValue;
        isOwner = other.isOwner;

        other.lowerBound = 1;
        other.sizeValue = 0;
        other.pointerValue = nullptr;
        other.isOwner = false;
        return *this;
    }

    RangedArray& move(RangedArray& other) noexcept { return move(static_cast<RangedArray&&>(other)); }

    /** Assignment operator; @sa assign() */
    RangedArray& operator=(const RangedArray& other) { return assign(other); }

    /** Move assignment operator; @sa move() */
    RangedArray& operator=(RangedArray&& other) noexcept { return move(static_cast<RangedArray&&>(other)); }

    /** @return first element */
    const_reference getFirst() const noexcept { return data()[0]; }

    /** @return first element */
    reference changeFirst() noexcept { return data()[0]; }

    /** @return last element */
    const_reference getLast() const noexcept { return data()[sizeValue - 1]; }

    /** @return last element */
    reference changeLast() noexcept { return data()[sizeValue - 1]; }

    /** Constant value access */
    const_reference getValue(const int index) const { return data()[offsetOf(index, "RangedArray::getValue")]; }

    /** operator() - alias to Value */
    const_reference operator()(const int index) const { return getValue(index); }

    /** operator[] - alias to Value */
    const_reference operator[](const int index) const { return getValue(index); }

    /** Variable value access */
    reference changeValue(const int index) { return data()[offsetOf(index, "RangedArray::changeValue")]; }

    /** operator() - alias to changeValue */
    reference operator()(const int index) { return changeValue(index); }

    /** operator[] - alias to changeValue */
    reference operator[](const int index) { return changeValue(index); }

    /**
     * 0-based checked access independent of getLower()/getUpper().
     * @param[in] index 0-based index in [0, size()-1]
     */
    const_reference at(const size_t index) const { return atInternal(index); }

    /**
     * 0-based checked mutable access independent of getLower()/getUpper().
     * @param[in] index 0-based index in [0, size()-1]
     */
    reference changeAt(const size_t index) { return atInternal(index); }

    /** Set value */
    void setValue(const int index, const value_type& item) { data()[offsetOf(index, "RangedArray::setValue")] = item; }

    /** Set value */
    void setValue(const int index, value_type&& item)
    {
        data()[offsetOf(index, "RangedArray::setValue")] = static_cast<value_type&&>(item);
    }

    /**
     * Emplace value at the specified index, constructing it in-place
     * @param index index at which to emplace the value
     * @param args arguments forwarded to TheItemType constructor
     * @return reference to the newly constructed item
     */
    template <typename... Args>
    reference emplaceValue(const int index, Args&&... args)
    {
        const size_t pos = offsetOf(index, "RangedArray::emplaceValue");
        data()[pos] = value_type(static_cast<Args&&>(args)...);
        return data()[pos];
    }

    /** Changes the lowest bound. Do not move data */
    void updateLowerBound(const int lower) noexcept { lowerBound = lower; }

    /** Changes the upper bound. Do not move data */
    void updateUpperBound(const int upper) noexcept
    {
        lowerBound = static_cast<int>(static_cast<size_t>(upper) - sizeValue + 1);
    }

    /**
     * Resizes the array to specified bounds.
     * No re-allocation will be done if length of array does not change,
     * but existing values will not be discarded if toCopyData set to FALSE.
     * @param lower new lower bound of array
     * @param upper new upper bound of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const int lower, const int upper, const bool toCopyData)
    {
        resizeImpl(getRangeSize(lower, upper), lower, toCopyData);
    }

    /**
     * Resizes the array to size elements, keeping the lower bound unchanged.
     * @param size new number of elements
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const size_t size, const bool toCopyData) { resizeImpl(size, lowerBound, toCopyData); }

protected:
    /** Check an integer index and return its zero-based offset. */
    size_t offsetOf(const int index, const char* message) const
    {
        const size_t offset = static_cast<size_t>(index) - static_cast<size_t>(lowerBound);
        if (CHECKED && (index < lowerBound || offset >= sizeValue)) {
            throw java::IndexOutOfBoundsException(message);
        }
        return offset;
    }

    static size_t smaller(const size_t a, const size_t b) noexcept { return a < b ? a : b; }

    /** @return memory without initial values, for elements of itemSize bytes */
    /// OWN (return): new block; released with `deallocate`.
    static void* allocate(const size_t size, const size_t itemSize)
    {
        void* block = std::malloc(size * itemSize);
        if (block == nullptr) {
            throw java::OutOfMemoryError("RangedArray::allocate");
        }
        return block;
    }

    /** Changes the size of a block and keeps its bytes. */
    /// OWN: `block`: replaced by the returned one, which the caller releases with `deallocate`.
    static void* reallocate(void* block, const size_t size, const size_t itemSize)
    {
        void* newBlock = std::realloc(block, size * itemSize);
        if (newBlock == nullptr) {
            throw java::OutOfMemoryError("RangedArray::reallocate");
        }
        return newBlock;
    }

    /// OWN: `block`: block of `allocate`, or null; released here.
    static void deallocate(void* block) noexcept { std::free(block); }

    /** Replace raw storage state. */
    void setStorage(void* pointer, const size_t size, const int lowerBound, const bool isOwner) noexcept
    {
        pointerValue = pointer;
        sizeValue = size;
        this->lowerBound = lowerBound;
        this->isOwner = isOwner;
    }

    /** Release owned storage and reset the array state. */
    void releaseStorage() noexcept
    {
        if (isOwner && pointerValue != nullptr) {
            deallocate(pointerValue);
        }
        lowerBound = 1;
        sizeValue = 0;
        pointerValue = nullptr;
        isOwner = false;
    }

    /**
     * Core resize implementation used by all public resize() overloads.
     * @param newSize new number of elements
     * @param newLower new lower bound value to store
     * @param toCopyData whether to preserve existing elements
     */
    void resizeImpl(const size_t newSize, const int newLower, const bool toCopyData)
    {
        if (newSize == sizeValue) {
            lowerBound = newLower;
            return;
        }
        const pointer prevPtr = data();
        const size_t prevSize = sizeValue;

        if (std::is_trivially_copyable<TheItemType>::value && isOwner && toCopyData) {
            if (newSize == 0) {
                releaseStorage();
                setStorage(nullptr, 0, newLower, false);
                return;
            }
            pointerValue = reallocate(pointerValue, newSize, sizeof(TheItemType));
            sizeValue = newSize;
            lowerBound = newLower;
            isOwner = true;
            construct(prevSize, newSize);
            return;
        }

        pointer newPtr = nullptr;
        if (newSize != 0) {
            newPtr = static_cast<pointer>(allocate(newSize, sizeof(TheItemType)));
            if (toCopyData) {
                const size_t minSize = smaller(newSize, prevSize);
                copyConstruct(newPtr, prevPtr, minSize);
                construct(minSize, newSize, newPtr);
            } else {
                construct(0, newSize, newPtr);
            }
        }

        if (isOwner) {
            destroy(prevPtr, 0, prevSize);
        }
        releaseStorage();
        setStorage(newPtr, newSize, newLower, newPtr != nullptr);
    }

protected:
    const_reference atInternal(const size_t index) const
    {
        if (CHECKED && (index >= sizeValue)) {
            throw java::IndexOutOfBoundsException("RangedArray::at");
        }
        return data()[index];
    }

    reference atInternal(const size_t index)
    {
        if (CHECKED && (index >= sizeValue)) {
            throw java::IndexOutOfBoundsException("RangedArray::at");
        }
        return data()[index];
    }

    template <typename U = TheItemType>
    typename std::enable_if<_RangedArrayTrivialConstruction<U>::value, void>::type construct(
        const size_t, const size_t)
    {
        // Do nothing for the existing storage.
    }

    template <typename U = TheItemType>
    typename std::enable_if<!_RangedArrayTrivialConstruction<U>::value, void>::type construct(
        const size_t from, const size_t to)
    {
        construct(from, to, data());
    }

    template <typename U = TheItemType>
    typename std::enable_if<_RangedArrayTrivialConstruction<U>::value, void>::type construct(
        const size_t, const size_t, pointer)
    {}

    template <typename U = TheItemType>
    typename std::enable_if<!_RangedArrayTrivialConstruction<U>::value, void>::type construct(
        const size_t from, const size_t to, pointer thePointer)
    {
        for (size_t ind = from; ind < to; ind++) {
            ::new (static_cast<void*>(thePointer + ind)) TheItemType();
        }
    }

    template <typename U = TheItemType>
    typename std::enable_if<std::is_trivially_destructible<U>::value, void>::type destroy(
        pointer, const size_t, const size_t)
    {
        // Do nothing
    }

    template <typename U = TheItemType>
    typename std::enable_if<!std::is_trivially_destructible<U>::value, void>::type destroy(
        pointer what, const size_t from, const size_t to)
    {
        for (size_t ind = from; ind < to; ind++) {
            (what + ind)->~TheItemType();
        }
    }

    void assignInternal(const const_pointer from, const size_t size, const int lower)
    {
        if (size == sizeValue) {
            copyAssign(data(), from, size);
            lowerBound = lower;
            return;
        }
        pointer newPointer = nullptr;
        if (size != 0) {
            newPointer = static_cast<pointer>(allocate(size, sizeof(TheItemType)));
            copyConstruct(newPointer, from, size);
        }

        if (isOwner) {
            destroy(data(), 0, sizeValue);
        }
        releaseStorage();
        setStorage(newPointer, size, lower, newPointer != nullptr);
    }

    template <typename U = TheItemType>
    typename std::enable_if<std::is_trivially_copyable<U>::value, void>::type copyAssign(
        pointer target, const_pointer from, const size_t count)
    {
        if (count != 0) {
            std::memmove(static_cast<void*>(target), static_cast<const void*>(from), count * sizeof(TheItemType));
        }
    }

    template <typename U = TheItemType>
    typename std::enable_if<!std::is_trivially_copyable<U>::value, void>::type copyAssign(
        pointer target, const_pointer from, const size_t count)
    {
        for (size_t ind = 0; ind < count; ind++) {
            target[ind] = from[ind];
        }
    }

    void copyConstruct(const_pointer from, const size_t count) { copyConstruct(data(), from, count); }

    template <typename U = TheItemType>
    typename std::enable_if<std::is_trivially_copyable<U>::value, void>::type copyConstruct(
        pointer target, const_pointer from, const size_t count)
    {
        if (count != 0) {
            std::memcpy(static_cast<void*>(target), static_cast<const void*>(from), count * sizeof(TheItemType));
        }
    }

    template <typename U = TheItemType>
    typename std::enable_if<!std::is_trivially_copyable<U>::value, void>::type copyConstruct(
        pointer target, const_pointer from, const size_t count)
    {
        for (size_t ind = 0; ind < count; ind++) {
            ::new (static_cast<void*>(target + ind)) TheItemType(from[ind]);
        }
    }

private:
    pointer data() noexcept { return static_cast<pointer>(pointerValue); }

    const_pointer data() const noexcept { return static_cast<const_pointer>(pointerValue); }

    pointer allocateRaw()
    {
        if (sizeValue == 0) {
            return nullptr;
        }
        pointer aPointer = static_cast<pointer>(allocate(sizeValue, sizeof(TheItemType)));
        pointerValue = aPointer;
        isOwner = true;
        return aPointer;
    }

    void allocateAndConstruct()
    {
        pointer aPointer = allocateRaw();
        if (aPointer == nullptr) {
            return;
        }
        construct(0, sizeValue);
    }

private:
    int lowerBound = 1;
    size_t sizeValue = 0;
    /// OWN: when `isOwner`, deleted in `releaseStorage`; if not, storage of the caller, which must
    /// outlive this array.
    void* pointerValue = nullptr;
    bool isOwner = false;
};

template <class TheItemType>
constexpr bool RangedArray<TheItemType>::CHECKED;

#endif
