import type { _HashMapEntry } from "./_HashMapEntry.js";
import { HashMap } from "./HashMap.js";

/** Node of a `LinkedHashMap`, also linked in insertion order (`LinkedHashMap.Entry` of the JDK). */
interface _LinkedHashMapEntry<K, V> extends _HashMapEntry<K, V> {
    /// ARENA: node of the same map; released with the map
    beforeRef: _LinkedHashMapEntry<K, V> | null;
    /// ARENA: node of the same map; released with the map
    afterRef: _LinkedHashMapEntry<K, V> | null;
}

/**
Emulation of `java.util.LinkedHashMap`: a `HashMap` whose iteration order is
that in which the keys were first inserted.
*/
export class LinkedHashMap<K, V> extends HashMap<K, V> {
    /// ARENA: node of this map; released with it
    private headRef: _LinkedHashMapEntry<K, V> | null = null;
    /// ARENA: node of this map; released with it
    private tailRef: _LinkedHashMapEntry<K, V> | null = null;

    /**
    @param source initial capacity, or the map to copy
    @throws IllegalArgumentException when the initial capacity is negative
    */
    /// BORROW: `source`: valid during the call
    public constructor(source?: number | HashMap<K, V>) {
        super(typeof source === "number" ? source : undefined);
        // Here and not in `super`, which runs before the attributes of this class exist
        if (source instanceof HashMap) {
            this.putAll(source);
        }
    }

    public override clear(): void {
        super.clear();
        this.headRef = null;
        this.tailRef = null;
    }

    /// OWN: `next`: kept in attribute `next`
    /// OWN (return): new object; the caller owns it
    protected override newNode(
        hash: number,
        key: K,
        value: V,
        next: _HashMapEntry<K, V> | null,
    ): _LinkedHashMapEntry<K, V> {
        /// OWN: returned to the caller
        const node: _LinkedHashMapEntry<K, V> = {
            key,
            value,
            hash,
            next,
            tree: false,
            red: false,
            parentRef: null,
            leftRef: null,
            rightRef: null,
            previousRef: null,
            beforeRef: this.tailRef,
            afterRef: null,
        };
        if (this.tailRef === null) {
            this.headRef = node;
        } else {
            this.tailRef.afterRef = node;
        }
        this.tailRef = node;
        return node;
    }

    /// BORROW: `nodeRef`: valid during the call
    protected override afterNodeRemoval(nodeRef: _HashMapEntry<K, V>): void {
        /// BORROW: attributes of `nodeRef`; valid in this function
        const { beforeRef, afterRef } = nodeRef as _LinkedHashMapEntry<K, V>;
        if (beforeRef === null) {
            this.headRef = afterRef;
        } else {
            beforeRef.afterRef = afterRef;
        }
        if (afterRef === null) {
            this.tailRef = beforeRef;
        } else {
            afterRef.beforeRef = beforeRef;
        }
    }

    /// BORROW (return): node of this map
    protected override firstNode(): _HashMapEntry<K, V> | null {
        return this.headRef;
    }

    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): node of this map
    protected override nodeAfter(nodeRef: _HashMapEntry<K, V>): _HashMapEntry<K, V> | null {
        return (nodeRef as _LinkedHashMapEntry<K, V>).afterRef;
    }
}
