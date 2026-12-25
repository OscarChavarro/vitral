import type { MapEntry } from "./Map.js";

/**
A node of the table of a `HashMap`, as `HashMap.Node` and `HashMap.TreeNode`
of the JDK together: a node of a list bin only uses `next`; `tree` tells that
its bin is a red-black tree, which uses the other links too.
*/
export interface _HashMapEntry<K, V> extends MapEntry<K, V> {
    /** Spread hash of the key when it was inserted; a key modified later is not found, as in Java. */
    readonly hash: number;
    /// OWN: next node of the same bin
    next: _HashMapEntry<K, V> | null;
    tree: boolean;
    red: boolean;
    /// ARENA: nodes of the same bin; released with the map
    parentRef: _HashMapEntry<K, V> | null;
    /// ARENA: nodes of the same bin; released with the map
    leftRef: _HashMapEntry<K, V> | null;
    /// ARENA: nodes of the same bin; released with the map
    rightRef: _HashMapEntry<K, V> | null;
    /// ARENA: nodes of the same bin; released with the map
    previousRef: _HashMapEntry<K, V> | null;
}
