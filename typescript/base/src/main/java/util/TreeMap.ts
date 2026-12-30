import { Objects } from "./Objects.js";
import { TreeSet } from "./TreeSet.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";
import { _RedBlackTree } from "./_RedBlackTree.js";
import { _TreeMapEntry } from "./_TreeMapEntry.js";
import type { _TreeMapNode } from "./_TreeMapNode.js";

/**
Emulation of `java.util.TreeMap`: a red-black tree whose
entries are sorted by key, using
the natural order of the keys (`compareTo`, or the numeric and string orders);
`keySet()` and `values()` give them in that order. As in `HashMap`,
`undefined` stands for the Java null of an absent key.
*/
export class TreeMap<K, V> {
    /// OWN: part of this object; released with it
    private readonly comparator: _NaturalOrderComparator<K> = new _NaturalOrderComparator<K>();
    /// OWN: part of this object, with its entries
    private readonly tree: _RedBlackTree = new _RedBlackTree();

    public constructor(other?: TreeMap<K, V>) {
        if (other !== undefined) {
            this.copyFrom(other);
        }
    }

    private copyFrom(other: TreeMap<K, V>): void {
        /// ARENA: entry of the other map; valid in this function
        for (const entryRef of other.entriesInOrder()) {
            this._addLast(entryRef.getKey(), entryRef.getValue());
        }
    }

    private *entriesInOrder(): IterableIterator<_TreeMapEntry<K, V>> {
        /// ARENA: entry of this map; valid in this function
        let nodeRef = this.tree.getFirst();
        while (nodeRef !== null) {
            yield nodeRef as _TreeMapEntry<K, V>;
            nodeRef = _RedBlackTree.getFollowing(nodeRef);
        }
    }

    /** @return the tree (internal to `TreeSet`) */
    public _getTree(): _RedBlackTree {
        return this.tree;
    }

    /** Adds a key that is greater than all the other ones, without comparing it (internal to `TreeSet`). */
    public _addLast(key: K, value: V): void {
        this.tree.add(new _TreeMapEntry<K, V>(key, value), this.tree.getLast(), false);
    }

    /**
    @param addAbsent makes the value of the entry that is added when the key is not in the map; without it nothing is
    added
    @return the entry that the key had, or null
    @throws NullPointerException when the key is null
    */
    /// ARENA (return): entry of this map; valid until its key is removed
    private findEntry(key: K, addAbsent?: { readonly value: V }): _TreeMapEntry<K, V> | null {
        Objects.requireNonNull(key);
        /// ARENA: first entry whose key is not less than `key`, or null; valid in this function
        let candidateRef: _TreeMapEntry<K, V> | null = null;
        /// ARENA: entry above the place of the key, or null; valid in this function
        let parentRef: _TreeMapNode | null = null;
        /// ARENA: entry of the way down; valid in this function
        let currentRef = this.tree.getRoot();
        let isLeft = false;
        while (currentRef !== null) {
            /// ARENA: as `currentRef`
            const entryRef = currentRef as _TreeMapEntry<K, V>;
            isLeft = this.comparator.compare(entryRef.getKey(), key) >= 0;
            if (isLeft) {
                candidateRef = entryRef;
            }
            parentRef = currentRef;
            currentRef = currentRef.getChild(isLeft);
        }
        if (candidateRef !== null && this.comparator.compare(key, candidateRef.getKey()) >= 0) {
            return candidateRef;
        }
        if (addAbsent !== undefined) {
            this.tree.add(new _TreeMapEntry<K, V>(key, addAbsent.value), parentRef, isLeft);
        }
        return null;
    }

    public clear(): void {
        this.tree.clear();
    }

    public size(): number {
        return this.tree.getElementCount();
    }

    public isEmpty(): boolean {
        return this.tree.getElementCount() === 0;
    }

    public containsKey(key: K): boolean {
        return this.findEntry(key) !== null;
    }

    /** @return the value of the key, or undefined when the key is not present */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    public get(key: K): V | undefined {
        return this.findEntry(key)?.getValue();
    }

    public getOrDefault(key: K, defaultValue: V): V {
        /// ARENA: entry of this map; valid in this function
        const entryRef = this.findEntry(key);
        return entryRef === null ? defaultValue : entryRef.getValue();
    }

    /** @return the previous value of the key, or undefined when it was not present */
    public put(key: K, value: V): V | undefined {
        /// ARENA: entry of this map; valid in this function
        const presentRef = this.findEntry(key, { value });
        const previous = presentRef?.getValue();
        presentRef?.setValue(value);
        return previous;
    }

    /**
    Inserts the key with the given value only when it is not present.
    @return the value that the key already had, or undefined when it was not present
    */
    public putIfAbsent(key: K, value: V): V | undefined {
        /// ARENA: entry of this map; valid in this function
        const presentRef = this.findEntry(key, { value });
        const previous = presentRef?.getValue();
        // As Java, a key with a null value takes the new one
        if (previous === null || previous === undefined) {
            presentRef?.setValue(value);
        }
        return previous;
    }

    /** @return the value that the key had, or undefined when it was not present */
    public remove(key: K): V | undefined {
        /// ARENA: entry of this map; valid in this function
        const entryRef = this.findEntry(key);
        if (entryRef === null) {
            return undefined;
        }
        this.tree.remove(entryRef);
        return entryRef.getValue();
    }

    /**
    As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    of the keys (Java gives a view of the map).
    */
    public keySet(): TreeSet<K> {
        const keys = new TreeSet<K>();
        for (const entryRef of this.entriesInOrder()) {
            keys._addLast(entryRef.getKey());
        }
        return keys;
    }

    /**
    As Java `TreeMap.values`: the values in the order of their keys.
    Deviation: a copy of the values (Java gives a view of the map).
    */
    public values(): V[] {
        return Array.from(this.entriesInOrder(), (entryRef) => entryRef.getValue());
    }
}
