import { ArrayIndexOutOfBoundsException } from "../lang/ArrayIndexOutOfBoundsException.js";
import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import type { Comparator } from "./Comparator.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";
import { TimSort } from "./TimSort.js";

/** Emulation of `java.util.Arrays`: the operations on a range of an array. */
export class Arrays {
    private constructor() {}

    /**
    Sorts the elements from `fromIndex` to `toIndex`, without the last one, as Java `Arrays.sort`: the equal ones keep
    their order.
    @param comparator the natural order (`Double.compareTo` for the numbers) when it is null
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when an index is out of the array
    */
    /// BORROW: `array`, `comparator`: valid during the call
    public static sort<T>(
        array: T[],
        fromIndex: number = 0,
        toIndex: number = array.length,
        comparator: Comparator<T> | null = null,
    ): void {
        Arrays.checkRange(array.length, fromIndex, toIndex);
        /// BORROW: parameter `comparator`, or a new object; valid in this function
        const orderRef = comparator ?? new _NaturalOrderComparator<T>();
        TimSort.sort(array, fromIndex, toIndex, (left, right) => orderRef.compare(left, right));
    }

    /**
    @throws IllegalArgumentException when `fromIndex > toIndex`
    @throws ArrayIndexOutOfBoundsException when an index is out of the array
    */
    /// BORROW: `array`: valid during the call
    public static fill<T>(array: T[], fromIndex: number, toIndex: number, value: T): void {
        Arrays.checkRange(array.length, fromIndex, toIndex);
        array.fill(value, fromIndex, toIndex);
    }

    private static checkRange(length: number, fromIndex: number, toIndex: number): void {
        if (fromIndex > toIndex) {
            throw new IllegalArgumentException(`fromIndex(${fromIndex}) > toIndex(${toIndex})`);
        }
        if (fromIndex < 0) {
            throw new ArrayIndexOutOfBoundsException(`Array index out of range: ${fromIndex}`);
        }
        if (toIndex > length) {
            throw new ArrayIndexOutOfBoundsException(`Array index out of range: ${toIndex}`);
        }
    }
}
