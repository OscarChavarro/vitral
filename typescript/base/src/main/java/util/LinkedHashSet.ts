import type { HashMap } from "./HashMap.js";
import { HashSet } from "./HashSet.js";
import { LinkedHashMap } from "./LinkedHashMap.js";

/**
Emulation of `java.util.LinkedHashSet`: a `HashSet` whose iteration order is
that in which the elements were first added.
*/
export class LinkedHashSet<T> extends HashSet<T> {
    /// OWN (return): new object; the caller owns it
    protected override createMap(initialCapacity?: number): HashMap<T, boolean> {
        return new LinkedHashMap<T, boolean>(initialCapacity);
    }
}
