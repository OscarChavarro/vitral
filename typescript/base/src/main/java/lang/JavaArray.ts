import { ArrayIndexOutOfBoundsException } from "./ArrayIndexOutOfBoundsException.js";
import { NegativeArraySizeException } from "./NegativeArraySizeException.js";
import { NullPointerException } from "./NullPointerException.js";

/** Indexable storage of a Java array: a JavaScript array or a typed array. */
export interface JavaArrayLike<T> {
    readonly length: number;
    [index: number]: T;
}

/**
Java array access semantics for arrays stored in JavaScript arrays or typed
arrays, which ignore out of range writes and return `undefined` for out of
range reads: `a[i]` on a null array throws `NullPointerException`, and an
index outside `[0, a.length)` throws `ArrayIndexOutOfBoundsException` with
the HotSpot message.
*/
export class JavaArray {
    private constructor() {}

    /** Java `new T[length]`: the length, or `NegativeArraySizeException` when it is negative. */
    public static checkLength(length: number): number {
        if (length < 0) {
            throw new NegativeArraySizeException(String(length));
        }
        return length;
    }

    /** Java `a[index]` (read). */
    /// BORROW: `arrayRef`: valid during the call
    public static get<T>(arrayRef: JavaArrayLike<T> | null, index: number): T {
        /// BORROW: result of `JavaArray.check`; valid in this function
        const aRef = JavaArray.check(arrayRef, index);
        return aRef[index]!;
    }

    /** Java `a[index] = value`. */
    /// BORROW: `arrayRef`: valid during the call
    public static set<T>(arrayRef: JavaArrayLike<T> | null, index: number, value: T): void {
        /// BORROW: result of `JavaArray.check`; valid in this function
        const aRef = JavaArray.check(arrayRef, index);
        aRef[index] = value;
    }

    /** Throws as a Java access `array[index]` would; returns the array. */
    /// BORROW: `arrayRef`: valid during the call
    /// BORROW (return): parameter `arrayRef`
    public static check<T>(arrayRef: JavaArrayLike<T> | null, index: number): JavaArrayLike<T> {
        if (arrayRef === null) {
            throw new NullPointerException();
        }
        if (index < 0 || index >= arrayRef.length) {
            throw new ArrayIndexOutOfBoundsException("Index " + index + " out of bounds for length " + arrayRef.length);
        }
        return arrayRef;
    }
}
