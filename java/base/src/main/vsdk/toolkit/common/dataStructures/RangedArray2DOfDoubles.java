package vsdk.toolkit.common.dataStructures;

import java.io.Serial;

/**
 * The class RangedArray2DOfDoubles represents bi-dimensional arrays of doubles
 * of fixed size known at run time.
 * The ranges of indices are user defined.
 *
 * The elements are in one array, row by row, which is the one of the superclass.
 *
 * Warning: Programs clients of such class must be independent
 * of the range of the first element. Then, a for
 * loop must be written like this
 * <pre>
 * for ( int i = a.getLowerRow(); i <= a.getUpperRow(); i++ )
 *     for ( int j = a.getLowerCol(); j <= a.getUpperCol(); j++ )
 * </pre>
 *
 * Zero-based construction mode:
 * RangedArray2DOfDoubles(int nbRows, int nbCols) creates a zero-based array
 * (getLowerRow()==0, getLowerCol()==0). In this mode at()/setAt() are
 * the preferred access path -- they address elements directly without any offset subtraction.
 * RangedArray2DOfDoubles(double[], int, int) is a view of an existing
 * row-major array and does NOT own the memory.
 */
public class RangedArray2DOfDoubles extends RangedArrayOfDoubles {
    @Serial
    private static final long serialVersionUID = 20270101L;

    private int lowerRow = 1;
    private int numberOfRows = 0;
    private int lowerCol = 1;
    private int numberOfColumns = 0;

    /**
     * Empty constructor; should be used with caution.
     * @see #resize(int, int, int, int, boolean)
     * @see #move(RangedArray2DOfDoubles)
     */
    public RangedArray2DOfDoubles()
    {
    }

    /** Construct with bounds. */
    public RangedArray2DOfDoubles(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        super(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getLastPosition(rowLower, rowUpper, colLower, colUpper));
        setDimensions(rowLower, getRangeSize(rowLower, rowUpper), colLower, getRangeSize(colLower, colUpper));
    }

    /** Copy constructor: the new array has its own storage, also if the other one is a view. */
    public RangedArray2DOfDoubles(RangedArray2DOfDoubles other)
    {
        super(other);
        setDimensions(other.lowerRow, other.numberOfRows, other.lowerCol, other.numberOfColumns);
    }

    /**
     * Takes the storage of a one-dimensional array, which becomes empty, as the one of a two-dimensional array.
     * @param other source array; its size must match the requested dimensions
     * @param rowLower lower row bound
     * @param rowUpper upper row bound
     * @param colLower lower column bound
     * @param colUpper upper column bound
     */
    public RangedArray2DOfDoubles(RangedArrayOfDoubles other, int rowLower, int rowUpper, int colLower, int colUpper)
    {
        moveArray(other, getRangeSize(rowLower, rowUpper) * getRangeSize(colLower, colUpper));
        setDimensions(rowLower, getRangeSize(rowLower, rowUpper), colLower, getRangeSize(colLower, colUpper));
        updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
    }

    /**
     * Takes the storage of a one-dimensional array, which becomes empty, as the one of a zero-based two-dimensional
     * array.
     * @param other source array; its size must equal nbRows * nbCols
     * @param nbRows number of rows
     * @param nbCols number of columns
     */
    public RangedArray2DOfDoubles(RangedArrayOfDoubles other, int nbRows, int nbCols)
    {
        moveArray(other, nbRows * nbCols);
        setDimensions(0, nbRows, 0, nbCols);
        updateLowerBound(0);
    }

    /** View of the row-major storage of the caller, which starts at the element `dataOffset`. */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public RangedArray2DOfDoubles(double[] dataRef, int dataOffset, int rowLower, int rowUpper, int colLower,
        int colUpper)
    {
        super(dataRef, dataOffset, getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getLastPosition(rowLower, rowUpper, colLower, colUpper));
        setDimensions(rowLower, getRangeSize(rowLower, rowUpper), colLower, getRangeSize(colLower, colUpper));
    }

    /**
     * Zero-based constructor: creates nbRows x nbCols elements with lower bounds 0.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    public RangedArray2DOfDoubles(int nbRows, int nbCols)
    {
        super(nbRows * nbCols);
        setDimensions(0, nbRows, 0, nbCols);
    }

    /**
     * Zero-based view of an existing row-major Java array.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public RangedArray2DOfDoubles(double[] dataRef, int nbRows, int nbCols)
    {
        super(dataRef, nbRows * nbCols);
        setDimensions(0, nbRows, 0, nbCols);
    }

    /** @return an array whose elements are equal to the value */
    public static RangedArray2DOfDoubles filled(int rowLower, int rowUpper, int colLower, int colUpper, double value)
    {
        RangedArray2DOfDoubles array = new RangedArray2DOfDoubles(rowLower, rowUpper, colLower, colUpper);
        array.init(value);
        return array;
    }

    private void moveArray(RangedArrayOfDoubles other, int expectedSize)
    {
        if ( CHECKED && other.size() != expectedSize ) {
            throw new IllegalArgumentException("RangedArray2D: array size does not match dimensions");
        }
        super.move(other);
    }

    private void setDimensions(int newLowerRow, int newSizeRow, int newLowerCol, int newSizeCol)
    {
        lowerRow = newLowerRow;
        numberOfRows = newSizeRow;
        lowerCol = newLowerCol;
        numberOfColumns = newSizeCol;
    }

    private int offsetOf(int row, int col, String message)
    {
        int rowOffset = row - lowerRow;
        int colOffset = col - lowerCol;
        if ( CHECKED && (row < lowerRow || col < lowerCol || rowOffset < 0 || colOffset < 0 ||
                rowOffset >= numberOfRows || colOffset >= numberOfColumns) ) {
            throw new IndexOutOfBoundsException(message);
        }
        return rowOffset * numberOfColumns + colOffset;
    }

    private static int getUpperForSize(int lower, int size)
    {
        return lower + size - 1;
    }

    public static int getBeginPosition(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        return rowLower * getRangeSize(colLower, colUpper) + colLower;
    }

    public static int getLastPosition(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        return getUpperForSize(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getRangeSize(rowLower, rowUpper) * getRangeSize(colLower, colUpper));
    }

    /** Position in getData() of the element of a row and a column. */
    public int getPosition(int row, int col)
    {
        return getPosition(getLower()) + offsetOf(row, col, "RangedArray2D::getPosition");
    }

    /** Returns number of rows */
    public int getNumberOfRows()
    {
        return numberOfRows;
    }

    /** Returns number of rows */
    public int getRowSize()
    {
        return getNumberOfRows();
    }

    /** Returns number of columns */
    public int getNumberOfColumns()
    {
        return numberOfColumns;
    }

    /** Returns number of columns */
    public int getColSize()
    {
        return getNumberOfColumns();
    }

    /** Returns length of the row, i.e. number of columns */
    public int getRowLength()
    {
        return getNumberOfColumns();
    }

    /** Returns length of the column, i.e. number of rows */
    public int getColLength()
    {
        return getNumberOfRows();
    }

    /** Return this array as the one-dimensional array of its row-major storage. */
    public RangedArrayOfDoubles getArray1()
    {
        return this;
    }

    public int getLowerRow()
    {
        return lowerRow;
    }

    public int getUpperRow()
    {
        return getUpperForSize(lowerRow, numberOfRows);
    }

    public int getLowerCol()
    {
        return lowerCol;
    }

    public int getUpperCol()
    {
        return getUpperForSize(lowerCol, numberOfColumns);
    }

    /** Updates lower row */
    public void updateLowerRow(int value)
    {
        lowerRow = value;
    }

    /** Updates lower column */
    public void updateLowerCol(int value)
    {
        lowerCol = value;
    }

    /** Updates upper row */
    public void updateUpperRow(int value)
    {
        lowerRow = value - numberOfRows + 1;
    }

    /** Updates upper column */
    public void updateUpperCol(int value)
    {
        lowerCol = value - numberOfColumns + 1;
    }

    /**
     * Replaces this array by a copy of other array.
     * Row and column bounds are copied from other.
     */
    public RangedArray2DOfDoubles assign(RangedArray2DOfDoubles other)
    {
        if ( other == this ) {
            return this;
        }
        super.assign(other);
        setDimensions(other.lowerRow, other.numberOfRows, other.lowerCol, other.numberOfColumns);
        return this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same dimensions as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    public RangedArray2DOfDoubles copyValues(RangedArray2DOfDoubles other)
    {
        if ( other == this ) {
            return this;
        }
        if ( CHECKED && (numberOfRows != other.numberOfRows || numberOfColumns != other.numberOfColumns) ) {
            throw new IllegalArgumentException("RangedArray2D::copyValues");
        }
        super.copyValues(other);
        return this;
    }

    /**
     * Takes the storage and the bounds of other array, which becomes empty.
     */
    public RangedArray2DOfDoubles move(RangedArray2DOfDoubles other)
    {
        if ( other == this ) {
            return this;
        }
        super.move(other);
        setDimensions(other.lowerRow, other.numberOfRows, other.lowerCol, other.numberOfColumns);
        other.setDimensions(1, 0, 1, 0);
        return this;
    }

    public double getValue(int row, int col)
    {
        return at(offsetOf(row, col, "RangedArray2D::getValue"));
    }

    public void setValue(int row, int col, double value)
    {
        setAt(offsetOf(row, col, "RangedArray2D::setValue"), value);
    }

    /**
     * 0-based access independent of getLowerRow()/getLowerCol().
     * @param row 0-based row index in [0, getNumberOfRows()-1]
     * @param col 0-based column index in [0, getNumberOfColumns()-1]
     */
    public double at(int row, int col)
    {
        checkPosition(row, col, "RangedArray2D::at");
        return at(row * numberOfColumns + col);
    }

    /**
     * 0-based change independent of getLowerRow()/getLowerCol().
     * @param row 0-based row index in [0, getNumberOfRows()-1]
     * @param col 0-based column index in [0, getNumberOfColumns()-1]
     */
    public void setAt(int row, int col, double value)
    {
        checkPosition(row, col, "RangedArray2D::setAt");
        setAt(row * numberOfColumns + col, value);
    }

    private void checkPosition(int row, int col, String message)
    {
        if ( CHECKED && (row < 0 || col < 0 || row >= numberOfRows || col >= numberOfColumns) ) {
            throw new IndexOutOfBoundsException(message);
        }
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
    public void resize(int rowLower, int rowUpper, int colLower, int colUpper, boolean toCopyData)
    {
        if ( !toCopyData ) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeWithData(false, rowLower, rowUpper, colLower, colUpper);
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
    public void resizeWithTrim(int rowLower, int rowUpper, int colLower, int colUpper, boolean toCopyData)
    {
        if ( !toCopyData ) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        resizeWithData(true, rowLower, rowUpper, colLower, colUpper);
    }

    /**
     * Resizes to nbRows x nbCols, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    @Override
    public void resize(int nbRows, int nbCols, boolean toCopyData)
    {
        if ( nbRows == 0 || nbCols == 0 ) {
            resize(0, false);
            numberOfRows = nbRows;
            numberOfColumns = nbCols;
            return;
        }
        resize(lowerRow, getUpperForSize(lowerRow, nbRows), lowerCol, getUpperForSize(lowerCol, nbCols), toCopyData);
    }

    /**
     * Resizes preserving 2D layout, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    public void resizeWithTrim(int nbRows, int nbCols, boolean toCopyData)
    {
        if ( nbRows == 0 || nbCols == 0 ) {
            resize(0, false);
            numberOfRows = nbRows;
            numberOfColumns = nbCols;
            return;
        }
        resizeWithTrim(
            lowerRow, getUpperForSize(lowerRow, nbRows), lowerCol, getUpperForSize(lowerCol, nbCols), toCopyData);
    }

    private void resizeNoData(int rowLower, int rowUpper, int colLower, int colUpper)
    {
        if ( CHECKED && (rowUpper < rowLower || colUpper < colLower) ) {
            throw new IllegalArgumentException("RangedArray2D::resize");
        }
        super.resize(getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            getLastPosition(rowLower, rowUpper, colLower, colUpper), false);
        setDimensions(rowLower, getRangeSize(rowLower, rowUpper), colLower, getRangeSize(colLower, colUpper));
    }

    /**
     * @param preserve2D if true, copies the common sub-matrix preserving
     *   2D element positions (row, col); if false, copies elements in linear order.
     */
    private void resizeWithData(boolean preserve2D, int rowLower, int rowUpper, int colLower, int colUpper)
    {
        if ( CHECKED && (rowUpper < rowLower || colUpper < colLower) ) {
            throw new IllegalArgumentException("RangedArray2D::resize");
        }
        int newNbRows = getRangeSize(rowLower, rowUpper);
        int newNbCols = getRangeSize(colLower, colUpper);
        if ( numberOfRows == newNbRows && numberOfColumns == newNbCols ) {
            updateLowerBound(getBeginPosition(rowLower, rowUpper, colLower, colUpper));
            lowerRow = rowLower;
            lowerCol = colLower;
            return;
        }
        if ( numberOfRows == 0 || numberOfColumns == 0 ) {
            resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        int nbRowsToCopy = Math.min(numberOfRows, newNbRows);
        int nbColsToCopy = Math.min(numberOfColumns, newNbCols);
        int oldStride = preserve2D ? numberOfColumns : nbColsToCopy;

        RangedArray2DOfDoubles replacement = new RangedArray2DOfDoubles(rowLower, rowUpper, colLower, colUpper);
        for ( int row = 0; row < nbRowsToCopy; ++row ) {
            for ( int col = 0; col < nbColsToCopy; ++col ) {
                replacement.setAt(row, col, at(row * oldStride + col));
            }
        }
        move(replacement);
    }
}
