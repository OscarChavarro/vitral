#ifndef __RANGED_ARRAY_2D__
#define __RANGED_ARRAY_2D__

#include <cstddef>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"

// *********************************************** Template for Array2 class
/**
 * Purpose:   The class Array2 represents bi-dimensional arrays
 *            of fixed size known at run time.
 *            The ranges of indices are user defined.
 *
 *            Class allocates one 1D array storing full data (all Rows and Columns)
 *            and extra 1D array storing pointers to each Row.
 *
 * Warning:   Programs clients of such class must be independent
 *            of the range of the first element. Then, a C++ for
 *            loop must be written like this
 *
 *            for (i = A.getLowerRow(); i <= A.getUpperRow(); i++)
 *              for (j = A.getLowerCol(); j <= A.getUpperCol(); j++)
 *
 * Zero-based (size_t) construction mode:
 *   RangedArray2D(size_t theNbRows, size_t theNbCols) creates a zero-based array
 *   (getLowerRow()==0, getLowerCol()==0). In this mode at()/changeAt() and STL iterators are
 *   the preferred access path -- they address elements directly without any offset subtraction.
 *   Buffer-reuse variant RangedArray2D(pointer, size_t, size_t) wraps an existing
 *   flat row-major buffer and does NOT own the memory.
 */
template <class TheItemType>
class RangedArray2D : public RangedArray<TheItemType> {
public:
    /** Memory allocation */

public:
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

    static size_t getArraySize(const size_t nbRows, const size_t nbCols) { return nbRows * nbCols; }

    static size_t getRangeSize(const int lower, const int upper)
    {
        return RangedArray<TheItemType>::getRangeSize(lower, upper);
    }

    static int getUpperForSize(const int lower, const size_t size)
    {
        return static_cast<int>(static_cast<size_t>(lower) + size - 1);
    }

private:
    static RangedArray<TheItemType>&& moveArray(
        RangedArray<TheItemType>& other, const size_t expectedSize)
    {
        if (RangedArray<TheItemType>::CHECKED && (other.size() != expectedSize)) {
            throw java::IllegalArgumentException("RangedArray2D: array size does not match dimensions");
        }
        return static_cast<RangedArray<TheItemType>&&>(other);
    }

    size_t offsetOf(const int row, const int col, const char* message) const
    {
        const size_t rowOffset = static_cast<size_t>(row) - static_cast<size_t>(lowerRow);
        const size_t colOffset = static_cast<size_t>(col) - static_cast<size_t>(lowerCol);
        if (RangedArray<TheItemType>::CHECKED && (row < lowerRow || col < lowerCol || rowOffset >= sizeRow || colOffset >= sizeCol)) {
            throw java::IndexOutOfBoundsException(message);
        }
        return rowOffset * sizeCol + colOffset;
    }

public:
    /** Return the flat storage pointer. */
    pointer getData() noexcept { return RangedArray<TheItemType>::getData(); }

    /** Return the flat storage pointer. */
    const_pointer getData() const noexcept { return RangedArray<TheItemType>::getData(); }

    static int getBeginPosition(int rowLower, int /*theRowUpper*/, int colLower, int colUpper) noexcept
    {
        return static_cast<int>(
            static_cast<size_t>(rowLower) * getRangeSize(colLower, colUpper) + static_cast<size_t>(colLower));
    }

    static int getLastPosition(int rowLower, int rowUpper, int colLower, int colUpper) noexcept
    {
        return getUpperForSize(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getArraySize(getRangeSize(rowLower, rowUpper), getRangeSize(colLower, colUpper)));
    }

public:
    // ---------- PUBLIC METHODS ------------

    /**
     * Empty constructor; should be used with caution.
     * @sa methods resize() and move().
     */
    RangedArray2D() noexcept : RangedArray<TheItemType>(), lowerRow(1), sizeRow(0), lowerCol(1), sizeCol(0) {}

    /** Construct with signed bounds. The associated flat signed interval must fit int. */
    RangedArray2D(const int rowLower, const int rowUpper, const int colLower, const int colUpper)
        : RangedArray<TheItemType>(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
              getLastPosition(rowLower, rowUpper, colLower, colUpper)),
          lowerRow(rowLower),
          sizeRow(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          sizeCol(getRangeSize(colLower, colUpper))
    {}

    /** @return an array whose elements are copies of the value */
    static RangedArray2D filled(
        const int rowLower, const int rowUpper, const int colLower, const int colUpper, const TheItemType& value)
    {
        RangedArray2D array(rowLower, rowUpper, colLower, colUpper);
        array.init(value);
        return array;
    }

    /** Copy constructor */
    RangedArray2D(const RangedArray2D& other)
        : RangedArray<TheItemType>(other),
          lowerRow(other.getLowerRow()),
          sizeRow(other.getRowSize()),
          lowerCol(other.getLowerCol()),
          sizeCol(other.getColSize())
    {}

    /** Move constructor */
    RangedArray2D(RangedArray2D&& other) noexcept
        : RangedArray<TheItemType>(static_cast<RangedArray<TheItemType>&&>(other)),
          lowerRow(other.getLowerRow()),
          sizeRow(other.getRowSize()),
          lowerCol(other.getLowerCol()),
          sizeCol(other.getColSize())
    {
        other.lowerRow = 1;
        other.sizeRow = 0;
        other.lowerCol = 1;
        other.sizeCol = 0;
    }

    /**
     * Move constructor reshaping one-dimensional storage into a two-dimensional array.
     * Ownership of other's buffer is transferred without moving individual elements.
     * @param other source array; its size must match the requested dimensions
     * @param rowLower lower row bound
     * @param rowUpper upper row bound
     * @param colLower lower column bound
     * @param colUpper upper column bound
     */
    RangedArray2D(RangedArray<TheItemType>&& other, const int rowLower, const int rowUpper, const int colLower,
        const int colUpper)
        : RangedArray<TheItemType>(
              moveArray(other, getArraySize(getRangeSize(rowLower, rowUpper), getRangeSize(colLower, colUpper)))),
          lowerRow(rowLower),
          sizeRow(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          sizeCol(getRangeSize(colLower, colUpper))
    {
        RangedArray<TheItemType>::updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
    }

    /**
     * Move constructor reshaping one-dimensional storage into a zero-based two-dimensional array.
     * Ownership of other's buffer is transferred without moving individual elements.
     * @param other source array; its size must equal nbRows * nbCols
     * @param nbRows number of rows
     * @param nbCols number of columns
     */
    RangedArray2D(RangedArray<TheItemType>&& other, const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(moveArray(other, getArraySize(nbRows, nbCols))),
          lowerRow(0),
          sizeRow(nbRows),
          lowerCol(0),
          sizeCol(nbCols)
    {
        RangedArray<TheItemType>::updateLowerBound(0);
    }

    /** C array-based constructor */
    explicit RangedArray2D(
        const TheItemType& begin, const int rowLower, const int rowUpper, const int colLower, const int colUpper)
        : RangedArray<TheItemType>(begin, getBeginPosition(rowLower, rowUpper, colLower, colUpper),
              getLastPosition(rowLower, rowUpper, colLower, colUpper), true),
          lowerRow(rowLower),
          sizeRow(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          sizeCol(getRangeSize(colLower, colUpper))
    {}

    /**
     * Zero-based constructor: allocates nbRows x nbCols elements with lower bounds 0.
     * Use at()/changeAt() or STL iterators for optimal access (no offset subtraction).
     * Legacy signed bound accessors require their result to fit int.
     */
    explicit RangedArray2D(const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(getArraySize(nbRows, nbCols)),
          lowerRow(0),
          sizeRow(nbRows),
          lowerCol(0),
          sizeCol(nbCols)
    {}

    /**
     * Zero-based buffer-reuse constructor: wraps an existing flat row-major C array.
     * The array does NOT own the buffer and will NOT free it on destruction.
     * Use at()/changeAt() or STL iterators for optimal access (no offset subtraction).
     */
    explicit RangedArray2D(pointer begin, const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(begin, getArraySize(nbRows, nbCols)),
          lowerRow(0),
          sizeRow(nbRows),
          lowerCol(0),
          sizeCol(nbCols)
    {}

    /** Size (number of items). */
    size_t size() const noexcept { return RangedArray<TheItemType>::size(); }

    /** Returns true when the array has no items. */
    bool isEmpty() const noexcept { return RangedArray<TheItemType>::isEmpty(); }

    /**
     * Returns number of rows
     * @pre getRowSize() fits int; use getRowSize() for larger dimensions.
     */
    int getNumberOfRows() const noexcept { return static_cast<int>(sizeRow); }

    /** Returns number of rows as an unsigned size. */
    size_t getRowSize() const noexcept { return sizeRow; }

    /**
     * Returns number of columns
     * @pre getColSize() fits int; use getColSize() for larger dimensions.
     */
    int getNumberOfColumns() const noexcept { return static_cast<int>(sizeCol); }

    /** Returns number of columns as an unsigned size. */
    size_t getColSize() const noexcept { return sizeCol; }

    /** Returns length of the row, i.e. number of columns */
    int getRowLength() const noexcept { return getNumberOfColumns(); }

    /** Returns length of the column, i.e. number of rows */
    int getColLength() const noexcept { return getNumberOfRows(); }

    /** Return the explicit read-only one-dimensional view of the row-major storage. */
    const RangedArray<TheItemType>& getArray1() const noexcept
    {
        return static_cast<const RangedArray<TheItemType>&>(*this);
    }

    /** Initialize all elements. */
    void init(const_reference value) { RangedArray<TheItemType>::init(value); }

    /** Return whether the flat view owns its storage. */
    bool isDeletable() const noexcept { return RangedArray<TheItemType>::isDeletable(); }

    /** getLowerRow */
    int getLowerRow() const noexcept { return lowerRow; }

    /** getUpperRow */
    int getUpperRow() const noexcept { return getUpperForSize(lowerRow, sizeRow); }

    /** getLowerCol */
    int getLowerCol() const noexcept { return lowerCol; }

    /** getUpperCol */
    int getUpperCol() const noexcept { return getUpperForSize(lowerCol, sizeCol); }

    /** Updates lower row */
    void updateLowerRow(const int lowerRow) noexcept { this->lowerRow = lowerRow; }

    /** Updates lower column */
    void updateLowerCol(const int lowerCol) noexcept { this->lowerCol = lowerCol; }

    /** Updates upper row */
    void updateUpperRow(const int upperRow) noexcept
    {
        lowerRow = static_cast<int>(static_cast<size_t>(upperRow) - sizeRow + 1);
    }

    /** Updates upper column */
    void updateUpperCol(const int upperCol) noexcept
    {
        lowerCol = static_cast<int>(static_cast<size_t>(upperCol) - sizeCol + 1);
    }

    /**
     * Replaces this array by a copy of other array.
     * Row and column bounds are copied from other.
     */
    RangedArray2D& assign(const RangedArray2D& other)
    {
        if (&other == this) {
            return *this;
        }
        RangedArray<TheItemType>::assign(other);
        lowerRow = other.lowerRow;
        sizeRow = other.sizeRow;
        lowerCol = other.lowerCol;
        sizeCol = other.sizeCol;
        return *this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same dimensions as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    RangedArray2D& copyValues(const RangedArray2D& other)
    {
        if (&other == this) {
            return *this;
        }
        if (RangedArray<TheItemType>::CHECKED && (sizeRow != other.sizeRow || sizeCol != other.sizeCol)) {
            throw java::IllegalArgumentException("RangedArray2D::copyValues");
        }
        RangedArray<TheItemType>::copyValues(other);
        return *this;
    }

    /**
     * Move assignment.
     * This array will borrow all the data from other.
     * The moved object will be left uninitialized and should not be used anymore.
     */
    RangedArray2D& move(RangedArray2D&& other) noexcept
    {
        if (&other == this) {
            return *this;
        }
        RangedArray<TheItemType>::move(static_cast<RangedArray<TheItemType>&&>(other));
        lowerRow = other.lowerRow;
        sizeRow = other.sizeRow;
        lowerCol = other.lowerCol;
        sizeCol = other.sizeCol;
        other.lowerRow = 1;
        other.sizeRow = 0;
        other.lowerCol = 1;
        other.sizeCol = 0;
        return *this;
    }

    /**
     * Move assignment.
     * This array will borrow all the data from other.
     * The moved object will be left uninitialized and should not be used anymore.
     */
    RangedArray2D& move(RangedArray2D& other) noexcept { return move(static_cast<RangedArray2D&&>(other)); }

    /** Assignment operator */
    RangedArray2D& operator=(const RangedArray2D& other) { return assign(other); }

    /** Move assignment operator; @sa move() */
    RangedArray2D& operator=(RangedArray2D&& other) noexcept { return move(static_cast<RangedArray2D&&>(other)); }

    /** Constant value access */
    const_reference getValue(const int row, const int col) const
    {
        return getData()[offsetOf(row, col, "RangedArray2D::getValue")];
    }

    /** operator() - alias to changeValue */
    const_reference operator()(const int row, const int col) const
    {
        return getData()[offsetOf(row, col, "RangedArray2D::operator()")];
    }

    /** Variable value access */
    reference changeValue(const int row, const int col)
    {
        return getData()[offsetOf(row, col, "RangedArray2D::changeValue")];
    }

    /** operator() - alias to changeValue */
    reference operator()(const int row, const int col) { return changeValue(row, col); }

    /** setValue */
    void setValue(const int row, const int col, const TheItemType& item)
    {
        getData()[offsetOf(row, col, "RangedArray2D::setValue")] = item;
    }

    /** setValue */
    void setValue(const int row, const int col, TheItemType&& item)
    {
        getData()[offsetOf(row, col, "RangedArray2D::setValue")] = static_cast<TheItemType&&>(item);
    }

    /** 0-based checked access to the flat row-major storage. */
    const_reference at(const size_t index) const { return RangedArray<TheItemType>::at(index); }

    /** 0-based checked mutable access to the flat row-major storage. */
    reference changeAt(const size_t index) { return RangedArray<TheItemType>::changeAt(index); }

    /**
     * 0-based checked access independent of getLowerRow()/getLowerCol().
     * @param[in] row 0-based row index in [0, getNumberOfRows()-1]
     * @param[in] col 0-based column index in [0, getNumberOfColumns()-1]
     */
    const_reference at(const size_t row, const size_t col) const
    {
        if (RangedArray<TheItemType>::CHECKED && (row >= sizeRow || col >= sizeCol)) {
            throw java::IndexOutOfBoundsException("RangedArray2D::at");
        }
        return getData()[row * sizeCol + col];
    }

    /**
     * 0-based checked mutable access independent of getLowerRow()/getLowerCol().
     * @param[in] row 0-based row index in [0, getNumberOfRows()-1]
     * @param[in] col 0-based column index in [0, getNumberOfColumns()-1]
     */
    reference changeAt(const size_t row, const size_t col)
    {
        if (RangedArray<TheItemType>::CHECKED && (row >= sizeRow || col >= sizeCol)) {
            throw java::IndexOutOfBoundsException("RangedArray2D::changeAt");
        }
        return getData()[row * sizeCol + col];
    }

    /**
     * Emplace value at the specified row and column, constructing it in-place
     * @param row row index at which to emplace the value
     * @param col column index at which to emplace the value
     * @param args arguments forwarded to TheItemType constructor
     * @return reference to the newly constructed item
     */
    template <typename... Args>
    reference emplaceValue(const int row, const int col, Args&&... args)
    {
        const size_t pos = offsetOf(row, col, "RangedArray2D::emplaceValue");
        RangedArray<TheItemType>::changeAt(pos) = value_type(static_cast<Args&&>(args)...);
        return RangedArray<TheItemType>::changeAt(pos);
    }

    /**
     * Resizes the array to specified bounds.
     * When toCopyData is false, the array is re-allocated without preserving data.
     * When toCopyData is true, copies elements in linear (row-major) order.
     * No re-allocation is done if dimensions are unchanged.
     * @param rowLower new lower Row of array
     * @param rowUpper new upper Row of array
     * @param colLower new lower Column of array
     * @param colUpper new upper Column of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(int rowLower, int rowUpper, int colLower, int colUpper, bool toCopyData)
    {
        if (!toCopyData) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeImpl<false>(rowLower, rowUpper, colLower, colUpper);
    }

    /**
     * Resizes the array preserving 2D element layout.
     * When toCopyData is false, the array is re-allocated without preserving data.
     * When toCopyData is true, copies min(oldNbRows,newNbRows) x min(oldNbCols,newNbCols)
     * elements from the top-left corner of the old array to the top-left corner of the new,
     * preserving relative (row, col) offsets from lower bounds. Trimming or growing as needed.
     * No re-allocation is done if dimensions are unchanged.
     * @param rowLower new lower Row of array
     * @param rowUpper new upper Row of array
     * @param colLower new lower Column of array
     * @param colUpper new upper Column of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resizeWithTrim(int rowLower, int rowUpper, int colLower, int colUpper, bool toCopyData)
    {
        if (!toCopyData) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeImpl<true>(rowLower, rowUpper, colLower, colUpper);
    }

    /**
     * Zero-based Resize: resizes to nbRows x nbCols, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const size_t nbRows, const size_t nbCols, const bool toCopyData)
    {
        if (nbRows == 0 || nbCols == 0) {
            RangedArray<TheItemType>::resize(0, false);
            sizeRow = nbRows;
            sizeCol = nbCols;
            return;
        }
        resize(lowerRow, getUpperForSize(lowerRow, nbRows), lowerCol, getUpperForSize(lowerCol, nbCols), toCopyData);
    }

    /**
     * Zero-based resizeWithTrim: resizes preserving 2D layout, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    void resizeWithTrim(const size_t nbRows, const size_t nbCols, const bool toCopyData)
    {
        if (nbRows == 0 || nbCols == 0) {
            RangedArray<TheItemType>::resize(0, false);
            sizeRow = nbRows;
            sizeCol = nbCols;
            return;
        }
        resizeWithTrim(
            lowerRow, getUpperForSize(lowerRow, nbRows), lowerCol, getUpperForSize(lowerCol, nbCols), toCopyData);
    }

protected:
    /** Resize without copying data. */
    void resizeNoData(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        if (RangedArray<TheItemType>::CHECKED && (rowUpper < rowLower || colUpper < colLower)) {
            throw java::IllegalArgumentException("RangedArray2D::resize");
        }
        RangedArray<TheItemType>::resize(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getLastPosition(rowLower, rowUpper, colLower, colUpper), false);
        sizeRow = getRangeSize(rowLower, rowUpper);
        sizeCol = getRangeSize(colLower, colUpper);
        lowerRow = rowLower;
        lowerCol = colLower;
    }

    /**
     * Internal resize with data copy.
     * @tparam thePreserve2D if true, copies the common sub-matrix preserving
     *   2D element positions (row, col); if false, copies elements in linear order.
     */
    template <bool thePreserve2D>
    void resizeImpl(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        if (RangedArray<TheItemType>::CHECKED && (rowUpper < rowLower || colUpper < colLower)) {
            throw java::IllegalArgumentException("RangedArray2D::resize");
        }
        const size_t newNbRows = getRangeSize(rowLower, rowUpper);
        const size_t newNbCols = getRangeSize(colLower, colUpper);
        if (sizeRow == newNbRows && sizeCol == newNbCols) {
            RangedArray<TheItemType>::updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
            lowerRow = rowLower;
            lowerCol = colLower;
            return;
        }
        if (sizeRow == 0 || sizeCol == 0) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        const size_t nbRowsToCopy = RangedArray<TheItemType>::smaller(sizeRow, newNbRows);
        const size_t nbColsToCopy = RangedArray<TheItemType>::smaller(sizeCol, newNbCols);
        const size_t oldStride = thePreserve2D ? sizeCol : nbColsToCopy;

        RangedArray2D<TheItemType> replacement(rowLower, rowUpper, colLower, colUpper);
        TheItemType* oldPointer = getData();
        for (size_t rowIter = 0; rowIter < nbRowsToCopy; ++rowIter) {
            for (size_t colIter = 0; colIter < nbColsToCopy; ++colIter) {
                replacement.changeAt(rowIter, colIter) = static_cast<TheItemType&&>(oldPointer[rowIter * oldStride + colIter]);
            }
        }
        move(static_cast<RangedArray2D&&>(replacement));
    }

private:
    // ---------- PROTECTED FIELDS -----------
    int lowerRow;
    size_t sizeRow;
    int lowerCol;
    size_t sizeCol;
};

#endif
