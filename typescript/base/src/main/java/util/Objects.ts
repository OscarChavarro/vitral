import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { identityHashCode } from "../lang/_IdentityHashCode.js";
import { stringHashCode } from "../lang/_StringHashCode.js";
import { Double } from "../lang/Double.js";
import { Long } from "../lang/Long.js";
import { NullPointerException } from "../lang/NullPointerException.js";

/**
Subset of `java.util.Objects` needed by ported classes: the equality of the
collections, the hash code that goes with it, and the null and range checks whose behavior and messages are part of a
contract.
*/
export class Objects {
    private constructor() {}

    /**
    `Objects.equals(Object, Object)`: the same value or reference (`NaN`
    equals `NaN`, as boxed Java numbers do), or `a.equals(b)` for the objects
    that have `equals`.
    */
    public static equals(a: unknown, b: unknown): boolean {
        if (a === b || (typeof a === "number" && typeof b === "number" && Number.isNaN(a) && Number.isNaN(b))) {
            return true;
        }
        return (
            a !== null &&
            typeof a === "object" &&
            "equals" in a &&
            typeof (a as { equals?: unknown }).equals === "function" &&
            (a as { equals(other: unknown): boolean }).equals(b)
        );
    }

    /**
    `Objects.hashCode(Object)`: 0 for null, `o.hashCode()` for the objects
    that have it, and the identity hash code for the other ones, whose value
    is not that of a JVM.

    A number has the hash code of the Java type that it most likely has: an
    integer in the range of `int`, `Integer`; another integer in the range of
    `long`, `Long`; any other number, `Double`. So a Java `Double` with an
    integer value has another hash code here, and `-0` has the one of 0, to
    which it is equal. A `bigint` is a `Long`.
    */
    public static hashCode(o: unknown): number {
        switch (typeof o) {
            case "number":
                return Objects.numberHashCode(o);
            case "string":
                return stringHashCode(o);
            case "boolean":
                return o ? 1231 : 1237;
            case "bigint":
                return Long.hashCode(o);
            case "object":
                if (o === null) {
                    return 0;
                }
                return typeof (o as { hashCode?: unknown }).hashCode === "function"
                    ? (o as { hashCode(): number }).hashCode()
                    : identityHashCode(o);
            case "function":
                return identityHashCode(o);
            default:
                return 0;
        }
    }

    private static numberHashCode(value: number): number {
        const low = value | 0;
        if (low === value) {
            return low;
        }
        if (Number.isInteger(value) && value >= -(2 ** 63) && value < 2 ** 63) {
            return low ^ Math.floor(value / 2 ** 32);
        }
        return Double.hashCode(value);
    }

    /**
    `Objects.requireNonNull(T)` and `Objects.requireNonNull(T, String)`:
    returns the given reference, or throws `NullPointerException` with the
    given message when it is `null`.
    */
    public static requireNonNull<T>(obj: T | null | undefined, message?: string): T {
        if (obj === null || obj === undefined) {
            throw new NullPointerException(message);
        }
        return obj;
    }

    /**
    `Objects.checkIndex(int, int)`: checks that `index` is one of an array of
    `length` elements.
    @return `index`
    @throws IndexOutOfBoundsException when `index < 0` or `index >= length`
    */
    public static checkIndex(index: number, length: number): number {
        if (index < 0 || index >= length) {
            throw new IndexOutOfBoundsException(`Index ${index} out of bounds for length ${length}`);
        }
        return index;
    }

    /**
    `Objects.checkFromIndexSize(int, int, int)`: checks that the range from
    `fromIndex`, of `size` elements, is inside an array of `length` elements.
    @return `fromIndex`
    */
    public static checkFromIndexSize(fromIndex: number, size: number, length: number): number {
        if (fromIndex < 0 || size < 0 || fromIndex > length - size) {
            throw new IndexOutOfBoundsException(
                `Range [${fromIndex}, ${fromIndex} + ${size}) out of bounds for length ${length}`,
            );
        }
        return fromIndex;
    }
}
