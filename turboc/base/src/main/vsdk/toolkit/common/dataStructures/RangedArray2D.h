#ifndef __RANGED_ARRAY_2D__
#define __RANGED_ARRAY_2D__

#include <stddef.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/OutOfMemoryError.h"

#include "vsdk/toolkit/common/VSDK.h"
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
 *   (getLowerRow()==0, getLowerCol()==0). In this mode at()/changeAt() and begin()/end() are
 *   the preferred access path -- they address elements directly without any offset subtraction.
 *   Buffer-reuse variant RangedArray2D(pointer, size_t, size_t) wraps an existing
 *   flat row-major buffer and does NOT own the memory.
 */
template <class TheItemType>
class RangedArray2D : public RangedArray<TheItemType> {
public:
    static size_t getArraySize(const size_t nbRows, const size_t nbCols)
    {
#ifdef __TURBOC__
        // The product could pass the range of size_t there
        if ((unsigned long)nbRows * nbCols > 65000UL) {
            throw OutOfMemoryError("RangedArray2D::getArraySize");
        }
#endif
        return nbRows * nbCols;
    }

    static size_t getRangeSize(const int lower, const int upper)
    {
        return RangedArray<TheItemType>::getRangeSize(lower, upper);
    }

    static int getUpperForSize(const int lower, const size_t size)
    {
        return (int)((size_t)lower + size - 1);
    }

private:
    static void checkMovedSize(const size_t size, const size_t expectedSize)
    {
        if (RangedArray<TheItemType>::CHECKED && (size != expectedSize)) {
            throw IllegalArgumentException("RangedArray2D: array size does not match dimensions");
        }
    }

    size_t offsetOf(const int row, const int col, const char* message) const
    {
        const size_t rowOffset = (size_t)row - (size_t)lowerRow;
        const size_t colOffset = (size_t)col - (size_t)lowerCol;
        if (RangedArray<TheItemType>::CHECKED &&
            (row < lowerRow || col < lowerCol || rowOffset >= rowSize || colOffset >= colSize)) {
            throw IndexOutOfBoundsException(message);
        }
        return rowOffset * colSize + colOffset;
    }

public:
    /** Return the flat storage pointer. */
    TheItemType* getData() { return RangedArray<TheItemType>::getData(); }

    /** Return the flat storage pointer. */
    const TheItemType* getData() const { return RangedArray<TheItemType>::getData(); }

    static int getBeginPosition(int rowLower, int /*theRowUpper*/, int colLower, int colUpper)
    {
        return (int)((size_t)rowLower * getRangeSize(colLower, colUpper) + (size_t)colLower);
    }

    static int getLastPosition(int rowLower, int rowUpper, int colLower, int colUpper)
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
    RangedArray2D() : RangedArray<TheItemType>(), lowerRow(1), rowSize(0), lowerCol(1), colSize(0) {}

    /** Construct with signed bounds. The associated flat signed interval must fit int. */
    RangedArray2D(const int rowLower, const int rowUpper, const int colLower, const int colUpper)
        : RangedArray<TheItemType>(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
              getLastPosition(rowLower, rowUpper, colLower, colUpper)),
          lowerRow(rowLower),
          rowSize(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          colSize(getRangeSize(colLower, colUpper))
    {}

    /** @return an array whose elements are copies of the value */
    static RangedArray2D<TheItemType> filled(
        const int rowLower, const int rowUpper, const int colLower, const int colUpper, const TheItemType& value)
    {
        RangedArray2D<TheItemType> array(rowLower, rowUpper, colLower, colUpper);
        array.init(value);
        return array;
    }

    /** Copy constructor */
    RangedArray2D(const RangedArray2D<TheItemType>& other)
        : RangedArray<TheItemType>(other),
          lowerRow(other.getLowerRow()),
          rowSize(other.getRowSize()),
          lowerCol(other.getLowerCol()),
          colSize(other.getColSize())
    {}

    /**
     * Constructor reshaping one-dimensional storage into a two-dimensional array.
     * The storage of other is transferred without copying its elements, and other is left empty.
     * @param other source array; its size must match the requested dimensions
     * @param rowLower lower row bound
     * @param rowUpper upper row bound
     * @param colLower lower column bound
     * @param colUpper upper column bound
     */
    RangedArray2D(RangedArray<TheItemType>& other, const int rowLower, const int rowUpper, const int colLower,
        const int colUpper)
        : RangedArray<TheItemType>(),
          lowerRow(rowLower),
          rowSize(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          colSize(getRangeSize(colLower, colUpper))
    {
        checkMovedSize(other.size(), getArraySize(rowSize, colSize));
        RangedArray<TheItemType>::move(other);
        RangedArray<TheItemType>::updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
    }

    /**
     * Constructor reshaping one-dimensional storage into a zero-based two-dimensional array.
     * The storage of other is transferred without copying its elements, and other is left empty.
     * @param other source array; its size must equal nbRows * nbCols
     * @param nbRows number of rows
     * @param nbCols number of columns
     */
    RangedArray2D(RangedArray<TheItemType>& other, const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(),
          lowerRow(0),
          rowSize(nbRows),
          lowerCol(0),
          colSize(nbCols)
    {
        checkMovedSize(other.size(), getArraySize(nbRows, nbCols));
        RangedArray<TheItemType>::move(other);
        RangedArray<TheItemType>::updateLowerBound(0);
    }

    /** C array-based constructor */
    RangedArray2D(
        const TheItemType& begin, const int rowLower, const int rowUpper, const int colLower, const int colUpper)
        : RangedArray<TheItemType>(begin, getBeginPosition(rowLower, rowUpper, colLower, colUpper),
              getLastPosition(rowLower, rowUpper, colLower, colUpper), TRUE),
          lowerRow(rowLower),
          rowSize(getRangeSize(rowLower, rowUpper)),
          lowerCol(colLower),
          colSize(getRangeSize(colLower, colUpper))
    {}

    /**
     * Zero-based constructor: allocates nbRows x nbCols elements with lower bounds 0.
     * Use at()/changeAt() or begin()/end() for optimal access (no offset subtraction).
     * Legacy signed bound accessors require their result to fit int.
     */
    RangedArray2D(const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(getArraySize(nbRows, nbCols)),
          lowerRow(0),
          rowSize(nbRows),
          lowerCol(0),
          colSize(nbCols)
    {}

    /**
     * Zero-based buffer-reuse constructor: wraps an existing flat row-major C array.
     * The array does NOT own the buffer and will NOT free it on destruction.
     * Use at()/changeAt() or begin()/end() for optimal access (no offset subtraction).
     */
    RangedArray2D(TheItemType* begin, const size_t nbRows, const size_t nbCols)
        : RangedArray<TheItemType>(begin, getArraySize(nbRows, nbCols)),
          lowerRow(0),
          rowSize(nbRows),
          lowerCol(0),
          colSize(nbCols)
    {}

    /** Size (number of items). */
    size_t size() const { return RangedArray<TheItemType>::size(); }

    /** Returns TRUE when the array has no items. */
    BOOLEAN isEmpty() const { return RangedArray<TheItemType>::isEmpty(); }

    /**
     * Returns number of rows
     * @pre getRowSize() fits int; use getRowSize() for larger dimensions.
     */
    int getNumberOfRows() const { return (int)rowSize; }

    /** Returns number of rows as an unsigned size. */
    size_t getRowSize() const { return rowSize; }

    /**
     * Returns number of columns
     * @pre getColSize() fits int; use getColSize() for larger dimensions.
     */
    int getNumberOfColumns() const { return (int)colSize; }

    /** Returns number of columns as an unsigned size. */
    size_t getColSize() const { return colSize; }

    /** Returns length of the row, i.e. number of columns */
    int getRowLength() const { return getNumberOfColumns(); }

    /** Returns length of the column, i.e. number of rows */
    int getColLength() const { return getNumberOfRows(); }

    /** Return the explicit read-only one-dimensional view of the row-major storage. */
    const RangedArray<TheItemType>& getArray1() const
    {
        return *this;
    }

    /** Initialize all elements. */
    void init(const TheItemType& value) { RangedArray<TheItemType>::init(value); }

    /** Return whether the flat view owns its storage. */
    BOOLEAN isDeletable() const { return RangedArray<TheItemType>::isDeletable(); }

    /** getLowerRow */
    int getLowerRow() const { return lowerRow; }

    /** getUpperRow */
    int getUpperRow() const { return getUpperForSize(lowerRow, rowSize); }

    /** getLowerCol */
    int getLowerCol() const { return lowerCol; }

    /** getUpperCol */
    int getUpperCol() const { return getUpperForSize(lowerCol, colSize); }

    /** Updates lower row */
    void updateLowerRow(const int lowerRow) { this->lowerRow = lowerRow; }

    /** Updates lower column */
    void updateLowerCol(const int lowerCol) { this->lowerCol = lowerCol; }

    /** Updates upper row */
    void updateUpperRow(const int upperRow)
    {
        lowerRow = (int)((size_t)upperRow - rowSize + 1);
    }

    /** Updates upper column */
    void updateUpperCol(const int upperCol)
    {
        lowerCol = (int)((size_t)upperCol - colSize + 1);
    }

    /**
     * Replaces this array by a copy of other array.
     * Row and column bounds are copied from other.
     */
    RangedArray2D<TheItemType>& assign(const RangedArray2D<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        RangedArray<TheItemType>::assign(other);
        lowerRow = other.lowerRow;
        rowSize = other.rowSize;
        lowerCol = other.lowerCol;
        colSize = other.colSize;
        return *this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same dimensions as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    RangedArray2D<TheItemType>& copyValues(const RangedArray2D<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        if (RangedArray<TheItemType>::CHECKED && (rowSize != other.rowSize || colSize != other.colSize)) {
            throw IllegalArgumentException("RangedArray2D::copyValues");
        }
        RangedArray<TheItemType>::copyValues(other);
        return *this;
    }

    /**
     * Move assignment.
     * This array takes the storage of other, which is left empty.
     */
    RangedArray2D<TheItemType>& move(RangedArray2D<TheItemType>& other)
    {
        if (&other == this) {
            return *this;
        }
        RangedArray<TheItemType>::move(other);
        lowerRow = other.lowerRow;
        rowSize = other.rowSize;
        lowerCol = other.lowerCol;
        colSize = other.colSize;
        other.lowerRow = 1;
        other.rowSize = 0;
        other.lowerCol = 1;
        other.colSize = 0;
        return *this;
    }

    /** Assignment operator */
    RangedArray2D<TheItemType>& operator=(const RangedArray2D<TheItemType>& other) { return assign(other); }

    /** Constant value access */
    const TheItemType& getValue(const int row, const int col) const
    {
        return getData()[offsetOf(row, col, "RangedArray2D::getValue")];
    }

    /** operator() - alias to changeValue */
    const TheItemType& operator()(const int row, const int col) const
    {
        return getData()[offsetOf(row, col, "RangedArray2D::operator()")];
    }

    /** Variable value access */
    TheItemType& changeValue(const int row, const int col)
    {
        return getData()[offsetOf(row, col, "RangedArray2D::changeValue")];
    }

    /** operator() - alias to changeValue */
    TheItemType& operator()(const int row, const int col) { return changeValue(row, col); }

    /** setValue */
    void setValue(const int row, const int col, const TheItemType& item)
    {
        getData()[offsetOf(row, col, "RangedArray2D::setValue")] = item;
    }

    /** 0-based checked access to the flat row-major storage. */
    const TheItemType& at(const size_t index) const { return RangedArray<TheItemType>::at(index); }

    /** 0-based checked mutable access to the flat row-major storage. */
    TheItemType& changeAt(const size_t index) { return RangedArray<TheItemType>::changeAt(index); }

    /**
     * 0-based checked access independent of getLowerRow()/getLowerCol().
     * @param[in] row 0-based row index in [0, getNumberOfRows()-1]
     * @param[in] col 0-based column index in [0, getNumberOfColumns()-1]
     */
    const TheItemType& at(const size_t row, const size_t col) const
    {
        if (RangedArray<TheItemType>::CHECKED && (row >= rowSize || col >= colSize)) {
            throw IndexOutOfBoundsException("RangedArray2D::at");
        }
        return getData()[row * colSize + col];
    }

    /**
     * 0-based checked mutable access independent of getLowerRow()/getLowerCol().
     * @param[in] row 0-based row index in [0, getNumberOfRows()-1]
     * @param[in] col 0-based column index in [0, getNumberOfColumns()-1]
     */
    TheItemType& changeAt(const size_t row, const size_t col)
    {
        if (RangedArray<TheItemType>::CHECKED && (row >= rowSize || col >= colSize)) {
            throw IndexOutOfBoundsException("RangedArray2D::changeAt");
        }
        return getData()[row * colSize + col];
    }

    /**
     * Resizes the array to specified bounds.
     * When toCopyData is FALSE, the array is re-allocated without preserving data.
     * When toCopyData is TRUE, copies elements in linear (row-major) order.
     * No re-allocation is done if dimensions are unchanged.
     * @param rowLower new lower Row of array
     * @param rowUpper new upper Row of array
     * @param colLower new lower Column of array
     * @param colUpper new upper Column of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(int rowLower, int rowUpper, int colLower, int colUpper, BOOLEAN toCopyData)
    {
        if (!toCopyData) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeImpl(rowLower, rowUpper, colLower, colUpper, FALSE);
    }

    /**
     * Resizes the array preserving 2D element layout.
     * When toCopyData is FALSE, the array is re-allocated without preserving data.
     * When toCopyData is TRUE, copies min(oldNbRows,newNbRows) x min(oldNbCols,newNbCols)
     * elements from the top-left corner of the old array to the top-left corner of the new,
     * preserving relative (row, col) offsets from lower bounds. Trimming or growing as needed.
     * No re-allocation is done if dimensions are unchanged.
     * @param rowLower new lower Row of array
     * @param rowUpper new upper Row of array
     * @param colLower new lower Column of array
     * @param colUpper new upper Column of array
     * @param toCopyData flag to copy existing data into new array
     */
    void resizeWithTrim(int rowLower, int rowUpper, int colLower, int colUpper, BOOLEAN toCopyData)
    {
        if (!toCopyData) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeImpl(rowLower, rowUpper, colLower, colUpper, TRUE);
    }

    /**
     * Zero-based Resize: resizes to nbRows x nbCols, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    void resize(const size_t nbRows, const size_t nbCols, const BOOLEAN toCopyData)
    {
        if (nbRows == 0 || nbCols == 0) {
            RangedArray<TheItemType>::resize((size_t)0, FALSE);
            rowSize = nbRows;
            colSize = nbCols;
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
    void resizeWithTrim(const size_t nbRows, const size_t nbCols, const BOOLEAN toCopyData)
    {
        if (nbRows == 0 || nbCols == 0) {
            RangedArray<TheItemType>::resize((size_t)0, FALSE);
            rowSize = nbRows;
            colSize = nbCols;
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
            throw IllegalArgumentException("RangedArray2D::resize");
        }
        RangedArray<TheItemType>::resize(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getLastPosition(rowLower, rowUpper, colLower, colUpper), FALSE);
        rowSize = getRangeSize(rowLower, rowUpper);
        colSize = getRangeSize(colLower, colUpper);
        lowerRow = rowLower;
        lowerCol = colLower;
    }

    /**
     * Internal resize with data copy.
     * @param preserve2D if TRUE, copies the common sub-matrix preserving
     *   2D element positions (row, col); if FALSE, copies elements in linear order.
     */
    void resizeImpl(int rowLower, int rowUpper, int colLower, int colUpper, BOOLEAN preserve2D)
    {
        if (RangedArray<TheItemType>::CHECKED && (rowUpper < rowLower || colUpper < colLower)) {
            throw IllegalArgumentException("RangedArray2D::resize");
        }
        const size_t newNbRows = getRangeSize(rowLower, rowUpper);
        const size_t newNbCols = getRangeSize(colLower, colUpper);
        if (rowSize == newNbRows && colSize == newNbCols) {
            RangedArray<TheItemType>::updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
            lowerRow = rowLower;
            lowerCol = colLower;
            return;
        }
        if (rowSize == 0 || colSize == 0) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        const size_t nbRowsToCopy = RangedArray<TheItemType>::smaller(rowSize, newNbRows);
        const size_t nbColsToCopy = RangedArray<TheItemType>::smaller(colSize, newNbCols);
        const size_t oldStride = preserve2D ? colSize : nbColsToCopy;

        RangedArray2D<TheItemType> replacement(rowLower, rowUpper, colLower, colUpper);
        TheItemType* oldPointer = getData();
        for (size_t rowIter = 0; rowIter < nbRowsToCopy; ++rowIter) {
            for (size_t colIter = 0; colIter < nbColsToCopy; ++colIter) {
                replacement.changeAt(rowIter, colIter) = oldPointer[rowIter * oldStride + colIter];
            }
        }
        move(replacement);
    }

private:
    // ---------- PROTECTED FIELDS -----------
    int lowerRow;
    size_t rowSize;
    int lowerCol;
    size_t colSize;
};

#endif
