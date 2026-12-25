import { Double } from "../lang/Double.js";
import { Long } from "../lang/Long.js";
import { NullPointerException } from "../lang/NullPointerException.js";
import type { Comparator } from "./Comparator.js";

/**
Emulation of `java.util.Comparator.naturalOrder()` (internal to the
collections, used by `sort(null)`): numbers as `Double.compareTo`, `bigint`
as `Long.compareTo`, strings as `String.compareTo`, and other objects by their
`compareTo` method.
*/
export class _NaturalOrderComparator<T> implements Comparator<T> {
    public compare(left: T, right: T): number {
        if (typeof left === "number" && typeof right === "number") {
            return Double.compare(left, right);
        }
        if (typeof left === "string" && typeof right === "string") {
            const n = Math.min(left.length, right.length);
            for (let i = 0; i < n; i++) {
                const d = left.charCodeAt(i) - right.charCodeAt(i);
                if (d !== 0) {
                    return d;
                }
            }
            return left.length - right.length;
        }
        if (typeof left === "bigint" && typeof right === "bigint") {
            return Long.compare(left, right);
        }
        if (left === null || left === undefined || right === null || right === undefined) {
            throw new NullPointerException();
        }
        return (left as unknown as { compareTo(other: T): number }).compareTo(right);
    }
}
