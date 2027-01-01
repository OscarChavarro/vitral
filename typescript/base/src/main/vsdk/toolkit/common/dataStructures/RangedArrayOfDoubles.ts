import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../java/lang/IndexOutOfBoundsException.js";
import { OutOfMemoryError } from "../../../../java/lang/OutOfMemoryError.js";
import { FundamentalEntity } from "../FundamentalEntity.js";

/**
 * The class RangedArrayOfDoubles represents unidimensional arrays of doubles of fixed size known at run time.
 * The range of the index is user defined.
 * An array can also be a view of a part of a Float64Array, or of another ranged array, that a caller has.
 * This functionality is useful to call methods expecting a ranged array.
 * It allows to carry the bounds inside the arrays.
 *
 * Examples:
 * ```
 * const tab = new Float64Array(100); // an example with a Float64Array
 * const ttab = new RangedArrayOfDoubles(tab, 0, 1, 100);
 *
 * const tttab = new RangedArrayOfDoubles(ttab.getData(), ttab.getPosition(10), 10, 20); // a slice of ttab
 * ```
 * Warning: Programs client of such a class must be independent of the range of the first element.
 * Then, a for loop must be written like this
 * ```
 * for (let i = a.getLower(); i <= a.getUpper(); i++)
 * ```
 *
 * Zero-based construction mode:
 * Use `new RangedArrayOfDoubles(size)` or `new RangedArrayOfDoubles(data, size)` to create
 * a zero-based array (getLower() is 0). In this mode at()/setAt() are the
 * preferred access path - they address elements directly without any offset subtraction.
 * Views do NOT own the memory.
 */
export class RangedArrayOfDoubles extends FundamentalEntity {
    /**
    With true, the indices and the sizes are checked, and a wrong one
    throws an exception. It is false because the check is a good part of the
    time of an access: this constant alone activates it.
    */
    public static readonly CHECKED: boolean = false;

    private lower = 1;
    private length = 0;
    /** The elements are the `length` ones that start at `dataOffset`. */
    private data: Float64Array = RangedArrayOfDoubles.allocate(0);
    private dataOffset = 0;
    /** Tells if the storage was created here; if not, it belongs to the caller. */
    private owner = false;

    public constructor();
    /**
     * Zero-based constructor: creates size elements with lower bound 0.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    public constructor(size: number);
    public constructor(lower: number, upper: number);
    /** Copy constructor: the new array has its own storage, also if the other one is a view. */
    public constructor(other: RangedArrayOfDoubles);
    /**
     * Zero-based view of existing storage of size elements.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public constructor(dataRef: Float64Array, size: number);
    /** View of the storage of the caller, which starts at the element `dataOffset`. */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public constructor(dataRef: Float64Array, dataOffset: number, lower: number, upper: number);
    public constructor(
        first?: number | Float64Array | RangedArrayOfDoubles,
        second?: number,
        third?: number,
        fourth?: number,
    ) {
        super();
        if (first === undefined) {
            return;
        }
        if (typeof first === "number") {
            this.lower = second === undefined ? 0 : first;
            this.length = second === undefined ? first : RangedArrayOfDoubles.getRangeSize(first, second);
            this.data = RangedArrayOfDoubles.allocate(this.length);
            this.owner = this.length !== 0;
        } else if (first instanceof RangedArrayOfDoubles) {
            this.lower = first.lower;
            this.length = first.length;
            this.data = first.data.slice(first.dataOffset, first.dataOffset + first.length);
            this.owner = this.length !== 0;
        } else if (third !== undefined && fourth !== undefined) {
            this.setStorage(first, second!, RangedArrayOfDoubles.getRangeSize(third, fourth), third, false);
        } else {
            this.setStorage(first, 0, second!, 0, false);
        }
    }

    /** @return an array whose elements are equal to the value */
    public static filled(lower: number, upper: number, value: number): RangedArrayOfDoubles {
        const array = new RangedArrayOfDoubles(lower, upper);
        array.init(value);
        return array;
    }

    /**
     * Storage that has the elements, starting at getPosition(getLower()). A change in it is a change in this array.
     */
    /// BORROW (return): storage of this array.
    public getData(): Float64Array {
        return this.data;
    }

    /** Position in getData() of the element of an index. */
    public getPosition(index: number): number {
        return this.dataOffset + this.offsetOf(index, "RangedArray.getPosition");
    }

    /** Return the number of elements in the array. */
    public size(): number {
        return this.length;
    }

    /** Return the number of elements in the array. */
    public getLength(): number {
        return this.length;
    }

    /** Return true when the array is empty. */
    public isEmpty(): boolean {
        return this.length === 0;
    }

    /** Return the inclusive lower bound. */
    public getLower(): number {
        return this.lower;
    }

    /** Return the inclusive upper bound. */
    public getUpper(): number {
        return this.lower + this.length - 1;
    }

    /** Return true when this array owns its storage. */
    public isDeletable(): boolean {
        return this.owner;
    }

    /** Compute the number of elements in an inclusive integer range. */
    public static getRangeSize(lower: number, upper: number): number {
        return upper - lower + 1;
    }

    /** Initialise the items with value */
    public init(value: number): void {
        this.data.fill(value, this.dataOffset, this.dataOffset + this.length);
    }

    /**
     * Replaces this array by a copy of other array.
     * Bounds and length are copied from other.
     * When this array is a view of external storage:
     *  - if other has the same length, values are copied in place into the
     *    external storage and ownership is unchanged;
     *  - if other has a different length, this array detaches from the
     *    external storage and creates a new one.
     * Use copyValues() to preserve this array's bounds.
     */
    public assign(other: RangedArrayOfDoubles): this {
        if (other === this) {
            return this;
        }
        if (other.length === this.length) {
            this.copyElements(other, this.data, this.dataOffset, this.length);
            this.lower = other.lower;
            return this;
        }
        const newData = other.data.slice(other.dataOffset, other.dataOffset + other.length);
        this.setStorage(newData, 0, other.length, other.lower, other.length !== 0);
        return this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same length as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    public copyValues(other: RangedArrayOfDoubles): this {
        if (other === this) {
            return this;
        }
        if (RangedArrayOfDoubles.CHECKED && this.length !== other.length) {
            throw new IllegalArgumentException("RangedArray.copyValues");
        }
        this.copyElements(other, this.data, this.dataOffset, Math.min(this.length, other.length));
        return this;
    }

    /**
     * Takes the storage and the bounds of other array, which becomes empty.
     */
    public move(other: RangedArrayOfDoubles): this {
        if (other === this) {
            return this;
        }
        this.setStorage(other.data, other.dataOffset, other.length, other.lower, other.owner);
        other.releaseStorage();
        return this;
    }

    /** @return first element */
    public getFirst(): number {
        return this.data[this.dataOffset]!;
    }

    public setFirst(value: number): void {
        this.data[this.dataOffset] = value;
    }

    /** @return last element */
    public getLast(): number {
        return this.data[this.dataOffset + this.length - 1]!;
    }

    public setLast(value: number): void {
        this.data[this.dataOffset + this.length - 1] = value;
    }

    public getValue(index: number): number {
        return this.data[this.dataOffset + this.offsetOf(index, "RangedArray.getValue")]!;
    }

    public setValue(index: number, value: number): void {
        this.data[this.dataOffset + this.offsetOf(index, "RangedArray.setValue")] = value;
    }

    /**
     * 0-based access independent of getLower()/getUpper().
     * @param index 0-based index in [0, size()-1]
     */
    public at(index: number): number {
        this.checkPosition(index, "RangedArray.at");
        return this.data[this.dataOffset + index]!;
    }

    /**
     * 0-based change independent of getLower()/getUpper().
     * @param index 0-based index in [0, size()-1]
     */
    public setAt(index: number, value: number): void {
        this.checkPosition(index, "RangedArray.at");
        this.data[this.dataOffset + index] = value;
    }

    /** Changes the lowest bound. Do not move data */
    public updateLowerBound(lower: number): void {
        this.lower = lower;
    }

    /** Changes the upper bound. Do not move data */
    public updateUpperBound(upper: number): void {
        this.lower = upper - this.length + 1;
    }

    /**
     * Resizes the array to specified bounds.
     * No new storage is created if the length of the array does not change; then
     * the existing values remain also if toCopyData is false.
     * @param lower new lower bound of array
     * @param upper new upper bound of array
     * @param toCopyData flag to copy existing data into new array
     */
    public resize(lower: number, upper: number, toCopyData: boolean): void;
    /**
     * Resizes the array to size elements, keeping the lower bound unchanged.
     * @param size new number of elements
     * @param toCopyData flag to copy existing data into new array
     */
    public resize(size: number, toCopyData: boolean): void;
    public resize(first: number, second: number | boolean, third?: boolean): void {
        if (typeof second === "number") {
            this.resizeTo(RangedArrayOfDoubles.getRangeSize(first, second), first, third!);
        } else {
            this.resizeTo(first, this.lower, second);
        }
    }

    private resizeTo(newSize: number, newLower: number, toCopyData: boolean): void {
        if (newSize === this.length) {
            this.lower = newLower;
            return;
        }
        const newData = RangedArrayOfDoubles.allocate(newSize);
        if (toCopyData) {
            this.copyElements(this, newData, 0, Math.min(newSize, this.length));
        }
        this.setStorage(newData, 0, newSize, newLower, newSize !== 0);
    }

    private static allocate(size: number): Float64Array {
        if (size < 0) {
            throw new OutOfMemoryError("RangedArray.allocate");
        }
        return new Float64Array(size);
    }

    /** Copies the first elements of an array. The source and the target can be parts of the same storage. */
    private copyElements(
        source: RangedArrayOfDoubles,
        target: Float64Array,
        targetOffset: number,
        count: number,
    ): void {
        target.set(source.data.subarray(source.dataOffset, source.dataOffset + count), targetOffset);
    }

    private setStorage(
        newData: Float64Array,
        newDataOffset: number,
        newSize: number,
        newLower: number,
        newOwner: boolean,
    ): void {
        this.data = newData;
        this.dataOffset = newDataOffset;
        this.length = newSize;
        this.lower = newLower;
        this.owner = newOwner;
    }

    private releaseStorage(): void {
        this.setStorage(RangedArrayOfDoubles.allocate(0), 0, 0, 1, false);
    }

    private offsetOf(index: number, message: string): number {
        const offset = index - this.lower;
        if (RangedArrayOfDoubles.CHECKED && (offset < 0 || offset >= this.length)) {
            throw new IndexOutOfBoundsException(message);
        }
        return offset;
    }

    private checkPosition(index: number, message: string): void {
        if (RangedArrayOfDoubles.CHECKED && (index < 0 || index >= this.length)) {
            throw new IndexOutOfBoundsException(message);
        }
    }
}
