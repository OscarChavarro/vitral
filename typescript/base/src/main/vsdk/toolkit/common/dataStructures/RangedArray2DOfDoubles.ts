import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../java/lang/IndexOutOfBoundsException.js";
import { RangedArrayOfDoubles } from "./RangedArrayOfDoubles.js";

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
 * ```
 * for (let i = a.getLowerRow(); i <= a.getUpperRow(); i++)
 *     for (let j = a.getLowerCol(); j <= a.getUpperCol(); j++)
 * ```
 *
 * Zero-based construction mode:
 * `new RangedArray2DOfDoubles(nbRows, nbCols)` creates a zero-based array
 * (getLowerRow() and getLowerCol() are 0). In this mode at()/setAt() are
 * the preferred access path -- they address elements directly without any offset subtraction.
 * `new RangedArray2DOfDoubles(data, nbRows, nbCols)` is a view of existing
 * row-major storage and does NOT own the memory.
 */
export class RangedArray2DOfDoubles extends RangedArrayOfDoubles {
    private lowerRow = 1;
    private numberOfRows = 0;
    private lowerCol = 1;
    private numberOfColumns = 0;

    /**
     * Empty constructor; should be used with caution.
     * @see resize
     * @see move
     */
    public constructor();
    /** Construct with bounds. */
    public constructor(rowLower: number, rowUpper: number, colLower: number, colUpper: number);
    /** Copy constructor: the new array has its own storage, also if the other one is a view. */
    public constructor(other: RangedArray2DOfDoubles);
    /**
     * Takes the storage of a one-dimensional array, which becomes empty, as the one of a two-dimensional array.
     * @param other source array; its size must match the requested dimensions
     * @param rowLower lower row bound
     * @param rowUpper upper row bound
     * @param colLower lower column bound
     * @param colUpper upper column bound
     */
    public constructor(
        other: RangedArrayOfDoubles,
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
    );
    /**
     * Takes the storage of a one-dimensional array, which becomes empty, as the one of a zero-based two-dimensional
     * array.
     * @param other source array; its size must equal nbRows * nbCols
     * @param nbRows number of rows
     * @param nbCols number of columns
     */
    public constructor(other: RangedArrayOfDoubles, nbRows: number, nbCols: number);
    /** View of the row-major storage of the caller, which starts at the element `dataOffset`. */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public constructor(
        dataRef: Float64Array,
        dataOffset: number,
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
    );
    /**
     * Zero-based constructor: creates nbRows x nbCols elements with lower bounds 0.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    public constructor(nbRows: number, nbCols: number);
    /**
     * Zero-based view of existing row-major storage.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public constructor(dataRef: Float64Array, nbRows: number, nbCols: number);
    public constructor(
        first?: number | Float64Array | RangedArrayOfDoubles,
        second?: number,
        third?: number,
        fourth?: number,
        fifth?: number,
        sixth?: number,
    ) {
        super();
        if (first === undefined) {
            return;
        }
        if (typeof first === "number") {
            if (third === undefined || fourth === undefined) {
                super.move(new RangedArrayOfDoubles(first * second!));
                this.setDimensions(0, first, 0, second!);
                return;
            }
            super.move(
                new RangedArrayOfDoubles(
                    RangedArray2DOfDoubles.getBeginPosition(first, second!, third, fourth),
                    RangedArray2DOfDoubles.getLastPosition(first, second!, third, fourth),
                ),
            );
            this.setBounds(first, second!, third, fourth);
        } else if (!(first instanceof RangedArrayOfDoubles)) {
            if (fourth === undefined || fifth === undefined || sixth === undefined) {
                super.move(new RangedArrayOfDoubles(first, second! * third!));
                this.setDimensions(0, second!, 0, third!);
                return;
            }
            super.move(
                new RangedArrayOfDoubles(
                    first,
                    second!,
                    RangedArray2DOfDoubles.getBeginPosition(third!, fourth, fifth, sixth),
                    RangedArray2DOfDoubles.getLastPosition(third!, fourth, fifth, sixth),
                ),
            );
            this.setBounds(third!, fourth, fifth, sixth);
        } else if (second === undefined || third === undefined) {
            this.assign(first as RangedArray2DOfDoubles);
        } else if (fourth === undefined || fifth === undefined) {
            this.moveArray(first, second * third);
            this.setDimensions(0, second, 0, third);
            this.updateLowerBound(0);
        } else {
            this.moveArray(
                first,
                RangedArray2DOfDoubles.getRangeSize(second, third) * RangedArray2DOfDoubles.getRangeSize(fourth, fifth),
            );
            this.setBounds(second, third, fourth, fifth);
            this.updateLowerBound(RangedArray2DOfDoubles.getBeginPosition(second, third, fourth, fifth));
        }
    }

    /** @return an array whose elements are equal to the value */
    public static override filled(lower: number, upper: number, value: number): RangedArrayOfDoubles;
    public static override filled(
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
        value: number,
    ): RangedArray2DOfDoubles;
    public static override filled(
        rowLower: number,
        rowUpper: number,
        third: number | number,
        colUpper?: number,
        value?: number,
    ): RangedArrayOfDoubles {
        if (colUpper === undefined) {
            return RangedArrayOfDoubles.filled(rowLower, rowUpper, third as number);
        }
        const array = new RangedArray2DOfDoubles(rowLower, rowUpper, third as number, colUpper);
        array.init(value as number);
        return array;
    }

    private moveArray(other: RangedArrayOfDoubles, expectedSize: number): void {
        if (RangedArrayOfDoubles.CHECKED && other.size() !== expectedSize) {
            throw new IllegalArgumentException("RangedArray2D: array size does not match dimensions");
        }
        super.move(other);
    }

    private setDimensions(newLowerRow: number, newSizeRow: number, newLowerCol: number, newSizeCol: number): void {
        this.lowerRow = newLowerRow;
        this.numberOfRows = newSizeRow;
        this.lowerCol = newLowerCol;
        this.numberOfColumns = newSizeCol;
    }

    private setBounds(rowLower: number, rowUpper: number, colLower: number, colUpper: number): void {
        this.setDimensions(
            rowLower,
            RangedArray2DOfDoubles.getRangeSize(rowLower, rowUpper),
            colLower,
            RangedArray2DOfDoubles.getRangeSize(colLower, colUpper),
        );
    }

    private offsetOfCell(row: number, col: number, message: string): number {
        const rowOffset = row - this.lowerRow;
        const colOffset = col - this.lowerCol;
        if (
            RangedArrayOfDoubles.CHECKED &&
            (rowOffset < 0 || colOffset < 0 || rowOffset >= this.numberOfRows || colOffset >= this.numberOfColumns)
        ) {
            throw new IndexOutOfBoundsException(message);
        }
        return rowOffset * this.numberOfColumns + colOffset;
    }

    private static getUpperForSize(lower: number, size: number): number {
        return lower + size - 1;
    }

    public static getBeginPosition(rowLower: number, _rowUpper: number, colLower: number, colUpper: number): number {
        return rowLower * RangedArray2DOfDoubles.getRangeSize(colLower, colUpper) + colLower;
    }

    public static getLastPosition(rowLower: number, rowUpper: number, colLower: number, colUpper: number): number {
        return RangedArray2DOfDoubles.getUpperForSize(
            RangedArray2DOfDoubles.getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            RangedArray2DOfDoubles.getRangeSize(rowLower, rowUpper) *
                RangedArray2DOfDoubles.getRangeSize(colLower, colUpper),
        );
    }

    /** Position in getData() of the element of an index, or of a row and a column. */
    public override getPosition(index: number): number;
    public override getPosition(row: number, col: number): number;
    public override getPosition(row: number, col?: number): number {
        if (col === undefined) {
            return super.getPosition(row);
        }
        return super.getPosition(this.getLower()) + this.offsetOfCell(row, col, "RangedArray2D.getPosition");
    }

    /** Returns number of rows */
    public getNumberOfRows(): number {
        return this.numberOfRows;
    }

    /** Returns number of rows */
    public getRowSize(): number {
        return this.getNumberOfRows();
    }

    /** Returns number of columns */
    public getNumberOfColumns(): number {
        return this.numberOfColumns;
    }

    /** Returns number of columns */
    public getColSize(): number {
        return this.getNumberOfColumns();
    }

    /** Returns length of the row, i.e. number of columns */
    public getRowLength(): number {
        return this.getNumberOfColumns();
    }

    /** Returns length of the column, i.e. number of rows */
    public getColLength(): number {
        return this.getNumberOfRows();
    }

    /** Return this array as the one-dimensional array of its row-major storage. */
    public getArray1(): RangedArrayOfDoubles {
        return this;
    }

    public getLowerRow(): number {
        return this.lowerRow;
    }

    public getUpperRow(): number {
        return RangedArray2DOfDoubles.getUpperForSize(this.lowerRow, this.numberOfRows);
    }

    public getLowerCol(): number {
        return this.lowerCol;
    }

    public getUpperCol(): number {
        return RangedArray2DOfDoubles.getUpperForSize(this.lowerCol, this.numberOfColumns);
    }

    /** Updates lower row */
    public updateLowerRow(value: number): void {
        this.lowerRow = value;
    }

    /** Updates lower column */
    public updateLowerCol(value: number): void {
        this.lowerCol = value;
    }

    /** Updates upper row */
    public updateUpperRow(value: number): void {
        this.lowerRow = value - this.numberOfRows + 1;
    }

    /** Updates upper column */
    public updateUpperCol(value: number): void {
        this.lowerCol = value - this.numberOfColumns + 1;
    }

    /**
     * Replaces this array by a copy of other array.
     * Row and column bounds are copied from other.
     */
    public override assign(other: RangedArray2DOfDoubles): this {
        if (other === this) {
            return this;
        }
        super.assign(other);
        this.setDimensions(other.lowerRow, other.numberOfRows, other.lowerCol, other.numberOfColumns);
        return this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same dimensions as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    public override copyValues(other: RangedArray2DOfDoubles): this {
        if (other === this) {
            return this;
        }
        if (
            RangedArrayOfDoubles.CHECKED &&
            (this.numberOfRows !== other.numberOfRows || this.numberOfColumns !== other.numberOfColumns)
        ) {
            throw new IllegalArgumentException("RangedArray2D.copyValues");
        }
        super.copyValues(other);
        return this;
    }

    /**
     * Takes the storage and the bounds of other array, which becomes empty.
     */
    public override move(other: RangedArray2DOfDoubles): this {
        if (other === this) {
            return this;
        }
        super.move(other);
        this.setDimensions(other.lowerRow, other.numberOfRows, other.lowerCol, other.numberOfColumns);
        other.setDimensions(1, 0, 1, 0);
        return this;
    }

    public override getValue(index: number): number;
    public override getValue(row: number, col: number): number;
    public override getValue(row: number, col?: number): number {
        if (col === undefined) {
            return super.getValue(row);
        }
        return super.at(this.offsetOfCell(row, col, "RangedArray2D.getValue"));
    }

    public override setValue(index: number, value: number): void;
    public override setValue(row: number, col: number, value: number): void;
    public override setValue(row: number, second: number | number, value?: number): void {
        if (value === undefined) {
            super.setValue(row, second as number);
            return;
        }
        super.setAt(this.offsetOfCell(row, second as number, "RangedArray2D.setValue"), value);
    }

    /** 0-based access to the row-major storage. */
    public override at(index: number): number;
    /**
     * 0-based access independent of getLowerRow()/getLowerCol().
     * @param row 0-based row index in [0, getNumberOfRows()-1]
     * @param col 0-based column index in [0, getNumberOfColumns()-1]
     */
    public override at(row: number, col: number): number;
    public override at(row: number, col?: number): number {
        if (col === undefined) {
            return super.at(row);
        }
        this.checkCell(row, col, "RangedArray2D.at");
        return super.at(row * this.numberOfColumns + col);
    }

    /** 0-based change of the row-major storage. */
    public override setAt(index: number, value: number): void;
    /**
     * 0-based change independent of getLowerRow()/getLowerCol().
     * @param row 0-based row index in [0, getNumberOfRows()-1]
     * @param col 0-based column index in [0, getNumberOfColumns()-1]
     */
    public override setAt(row: number, col: number, value: number): void;
    public override setAt(row: number, second: number | number, value?: number): void {
        if (value === undefined) {
            super.setAt(row, second as number);
            return;
        }
        this.checkCell(row, second as number, "RangedArray2D.setAt");
        super.setAt(row * this.numberOfColumns + (second as number), value);
    }

    private checkCell(row: number, col: number, message: string): void {
        if (
            RangedArrayOfDoubles.CHECKED &&
            (row < 0 || col < 0 || row >= this.numberOfRows || col >= this.numberOfColumns)
        ) {
            throw new IndexOutOfBoundsException(message);
        }
    }

    /** Resizes the row-major storage. */
    public override resize(size: number, toCopyData: boolean): void;
    /**
     * Resizes to nbRows x nbCols, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    public override resize(nbRows: number, nbCols: number, toCopyData: boolean): void;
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
    public override resize(
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
        toCopyData: boolean,
    ): void;
    public override resize(
        first: number,
        second: number | boolean,
        third?: number | boolean,
        colUpper?: number,
        toCopyData?: boolean,
    ): void {
        if (typeof second === "boolean") {
            super.resize(first, second);
        } else if (typeof third === "boolean") {
            if (this.resizeToEmpty(first, second)) {
                return;
            }
            this.resize(
                this.lowerRow,
                RangedArray2DOfDoubles.getUpperForSize(this.lowerRow, first),
                this.lowerCol,
                RangedArray2DOfDoubles.getUpperForSize(this.lowerCol, second),
                third,
            );
        } else if (!toCopyData) {
            this.resizeNoData(first, second, third!, colUpper!);
        } else {
            this.resizeWithData(false, first, second, third!, colUpper!);
        }
    }

    /**
     * Resizes preserving 2D layout, keeping lower bounds unchanged.
     * No re-allocation is done if dimensions are unchanged.
     * @param nbRows new number of rows
     * @param nbCols new number of columns
     * @param toCopyData flag to copy existing data into new array
     */
    public resizeWithTrim(nbRows: number, nbCols: number, toCopyData: boolean): void;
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
    public resizeWithTrim(
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
        toCopyData: boolean,
    ): void;
    public resizeWithTrim(
        first: number,
        second: number,
        third: number | boolean,
        colUpper?: number,
        toCopyData?: boolean,
    ): void {
        if (typeof third === "boolean") {
            if (this.resizeToEmpty(first, second)) {
                return;
            }
            this.resizeWithTrim(
                this.lowerRow,
                RangedArray2DOfDoubles.getUpperForSize(this.lowerRow, first),
                this.lowerCol,
                RangedArray2DOfDoubles.getUpperForSize(this.lowerCol, second),
                third,
            );
        } else if (!toCopyData) {
            this.resizeNoData(first, second, third, colUpper!);
        } else {
            this.resizeWithData(true, first, second, third, colUpper!);
        }
    }

    /** Removes the elements if one of the dimensions is 0; otherwise it does nothing and returns false. */
    private resizeToEmpty(nbRows: number, nbCols: number): boolean {
        if (nbRows !== 0 && nbCols !== 0) {
            return false;
        }
        super.resize(0, false);
        this.numberOfRows = nbRows;
        this.numberOfColumns = nbCols;
        return true;
    }

    private resizeNoData(rowLower: number, rowUpper: number, colLower: number, colUpper: number): void {
        if (RangedArrayOfDoubles.CHECKED && (rowUpper < rowLower || colUpper < colLower)) {
            throw new IllegalArgumentException("RangedArray2D.resize");
        }
        super.resize(
            RangedArray2DOfDoubles.getBeginPosition(rowLower, rowUpper, colLower, colUpper),
            RangedArray2DOfDoubles.getLastPosition(rowLower, rowUpper, colLower, colUpper),
            false,
        );
        this.setBounds(rowLower, rowUpper, colLower, colUpper);
    }

    /**
     * @param preserve2D if true, copies the common sub-matrix preserving
     *   2D element positions (row, col); if false, copies elements in linear order.
     */
    private resizeWithData(
        preserve2D: boolean,
        rowLower: number,
        rowUpper: number,
        colLower: number,
        colUpper: number,
    ): void {
        if (RangedArrayOfDoubles.CHECKED && (rowUpper < rowLower || colUpper < colLower)) {
            throw new IllegalArgumentException("RangedArray2D.resize");
        }
        const newNbRows = RangedArray2DOfDoubles.getRangeSize(rowLower, rowUpper);
        const newNbCols = RangedArray2DOfDoubles.getRangeSize(colLower, colUpper);
        if (this.numberOfRows === newNbRows && this.numberOfColumns === newNbCols) {
            this.updateLowerBound(RangedArray2DOfDoubles.getBeginPosition(rowLower, rowUpper, colLower, colUpper));
            this.lowerRow = rowLower;
            this.lowerCol = colLower;
            return;
        }
        if (this.numberOfRows === 0 || this.numberOfColumns === 0) {
            this.resizeNoData(rowLower, rowUpper, colLower, colUpper);
            return;
        }
        const nbRowsToCopy = Math.min(this.numberOfRows, newNbRows);
        const nbColsToCopy = Math.min(this.numberOfColumns, newNbCols);
        const oldStride = preserve2D ? this.numberOfColumns : nbColsToCopy;

        const replacement = new RangedArray2DOfDoubles(rowLower, rowUpper, colLower, colUpper);
        for (let row = 0; row < nbRowsToCopy; ++row) {
            for (let col = 0; col < nbColsToCopy; ++col) {
                replacement.setAt(row, col, this.at(row * oldStride + col));
            }
        }
        this.move(replacement);
    }
}
