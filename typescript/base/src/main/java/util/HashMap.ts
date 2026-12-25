import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import type { _HashMapEntry } from "./_HashMapEntry.js";
import { _HashMapTreeBin } from "./_HashMapTreeBin.js";
import { ConcurrentModificationException } from "./ConcurrentModificationException.js";
import type { MapEntry } from "./Map.js";
import { Objects } from "./Objects.js";

export type { MapEntry } from "./Map.js";

/**
Emulation of the `java.util.HashMap` of JDK 17, with the same table (and so the
same iteration order): a capacity that is a power of two, 16 by default, and
doubles when the size passes three quarters of it; bins that grow at their end,
and that are red-black trees (`_HashMapTreeBin`) when they have many nodes.

The hash of a key is that of `Objects.hashCode` and its equality that of
`Objects.equals`. `undefined` stands for the Java null of an absent key.
Deviation: `keySet`, `values` and `entrySet` give arrays, not views of the map;
the entries are those of the map, so a value assigned to them is seen in it.
*/
export class HashMap<K, V> implements Iterable<MapEntry<K, V>> {
    private static readonly DEFAULT_INITIAL_CAPACITY = 16;
    private static readonly MAXIMUM_CAPACITY = 1 << 30;
    private static readonly LOAD_FACTOR = 0.75;
    private static readonly TREEIFY_THRESHOLD = 8;
    private static readonly MIN_TREEIFY_CAPACITY = 64;

    /// OWN: first node of each bin; released with this map, or by `clear` and `remove`
    private table: (_HashMapEntry<K, V> | null)[] | null = null;
    private entryCount = 0;
    /** Size at which the table grows; before the table exists, its initial capacity (0 is the default one). */
    private threshold = 0;
    private modificationCount = 0;

    /**
    @param source initial capacity, or the map to copy
    @throws IllegalArgumentException when the initial capacity is negative
    */
    /// BORROW: `source`: valid during the call
    public constructor(source?: number | HashMap<K, V>) {
        if (typeof source === "number") {
            if (source < 0) {
                throw new IllegalArgumentException("Illegal initial capacity: " + source);
            }
            this.threshold = HashMap.tableSizeFor(source);
        } else if (source !== undefined) {
            this.putAll(source);
        }
    }

    public size(): number {
        return this.entryCount;
    }

    public isEmpty(): boolean {
        return this.entryCount === 0;
    }

    public containsKey(key: K): boolean {
        return this.findNode(key) !== null;
    }

    public containsValue(value: V): boolean {
        /// BORROW: results of `firstNode` and `nodeAfter`; valid in this function
        for (let nodeRef = this.firstNode(); nodeRef !== null; nodeRef = this.nodeAfter(nodeRef)) {
            if (Objects.equals(value, nodeRef.value)) {
                return true;
            }
        }
        return false;
    }

    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed or the map is
    /// cleared or assigned
    public get(key: K): V | undefined {
        return this.findNode(key)?.value;
    }

    public getOrDefault(key: K, defaultValue: V): V {
        /// BORROW: result of `findNode`; valid in this function
        const nodeRef = this.findNode(key);
        return nodeRef === null ? defaultValue : nodeRef.value;
    }

    /** Java Map.put: returns the prior value, or undefined for Java null/absent. */
    public put(key: K, value: V): V | undefined {
        const hash = HashMap.spreadHash(key);
        /// BORROW: attribute `table`; valid in this function
        const tableRef = this.table ?? this.resize();
        const index = (tableRef.length - 1) & hash;
        /// BORROW: element of `tableRef`; valid in this function
        const firstRef = tableRef[index] ?? null;
        /// BORROW: node of the bin; valid in this function
        let existingRef: _HashMapEntry<K, V> | null = null;
        if (firstRef === null) {
            tableRef[index] = this.newNode(hash, key, value, null);
        } else if (firstRef.tree) {
            existingRef = _HashMapTreeBin.put(tableRef, firstRef, hash, key, (nextRef) =>
                this.newNode(hash, key, value, nextRef),
            );
        } else {
            /// BORROW: `firstRef`, attribute `next`; valid in this function
            let nodeRef = firstRef;
            for (let count = 1; ; count++) {
                if (HashMap.hasKey(nodeRef, hash, key)) {
                    existingRef = nodeRef;
                    break;
                }
                if (nodeRef.next === null) {
                    nodeRef.next = this.newNode(hash, key, value, null);
                    if (count >= HashMap.TREEIFY_THRESHOLD) {
                        this.treeifyBin(tableRef, index);
                    }
                    break;
                }
                nodeRef = nodeRef.next;
            }
        }
        if (existingRef !== null) {
            const previous = existingRef.value;
            existingRef.value = value;
            return previous;
        }
        this.modificationCount++;
        if (++this.entryCount > this.threshold) {
            this.resize();
        }
        return undefined;
    }

    /**
    Java `Map.putIfAbsent`: puts the value when the key is absent or has a null.
    @return the value that the key has and keeps, or undefined when the given one was put
    */
    public putIfAbsent(key: K, value: V): V | undefined {
        const previous = this.get(key);
        if (previous === undefined || previous === null) {
            this.put(key, value);
            return undefined;
        }
        return previous;
    }

    /**
    Java `HashMap.computeIfAbsent`: when the key is absent or has a null, puts the value that the function gives, if it
    is not a null.
    @return the value of the key, the one that it had or the new one, or undefined when the function gives a null
    @throws ConcurrentModificationException when the function changed the keys of this map
    */
    public computeIfAbsent(key: K, mappingFunction: (key: K) => V | null | undefined): V | undefined {
        const previous = this.get(key);
        if (previous !== undefined && previous !== null) {
            return previous;
        }
        const expectedModificationCount = this.modificationCount;
        const value = mappingFunction(key);
        if (this.modificationCount !== expectedModificationCount) {
            throw new ConcurrentModificationException();
        }
        if (value === undefined || value === null) {
            return undefined;
        }
        this.put(key, value);
        return value;
    }

    /** Java `Map.equals`: the same keys, with equal values, in any order. */
    /// BORROW: `other`: valid during the call
    public equals(other: unknown): boolean {
        if (other === this) {
            return true;
        }
        if (!(other instanceof HashMap) || other.entryCount !== this.entryCount) {
            return false;
        }
        /// BORROW: results of `firstNode` and `nodeAfter`; valid in this function
        for (let nodeRef = this.firstNode(); nodeRef !== null; nodeRef = this.nodeAfter(nodeRef)) {
            /// BORROW: node of the other map; valid in this function
            const otherRef = (other as HashMap<K, V>).findNode(nodeRef.key);
            if (otherRef === null || !Objects.equals(nodeRef.value, otherRef.value)) {
                return false;
            }
        }
        return true;
    }

    /** Java `Map.hashCode`: the sum of the ones of the entries. */
    public hashCode(): number {
        let hash = 0;
        /// BORROW: results of `firstNode` and `nodeAfter`; valid in this function
        for (let nodeRef = this.firstNode(); nodeRef !== null; nodeRef = this.nodeAfter(nodeRef)) {
            hash = (hash + (Objects.hashCode(nodeRef.key) ^ Objects.hashCode(nodeRef.value))) | 0;
        }
        return hash;
    }

    /// BORROW: `entriesRef`: valid during the call
    public putAll(entriesRef: HashMap<K, V>): void {
        const count = entriesRef.entryCount;
        if (count === 0) {
            return;
        }
        if (this.table === null) {
            // The float arithmetic of Java: 12 entries reserve 32 bins
            const capacity = Math.trunc(Math.fround(Math.fround(count / HashMap.LOAD_FACTOR) + 1));
            if (capacity > this.threshold) {
                this.threshold = HashMap.tableSizeFor(capacity);
            }
        } else {
            while (count > this.threshold && this.table.length < HashMap.MAXIMUM_CAPACITY) {
                this.resize();
            }
        }
        /// BORROW: element of `entriesRef`; valid in this function
        for (const entryRef of entriesRef) {
            this.put(entryRef.key, entryRef.value);
        }
    }

    /** Java Map.remove: returns the prior value, or undefined for Java null/absent. */
    public remove(key: K): V | undefined {
        if (this.table === null) {
            return undefined;
        }
        const hash = HashMap.spreadHash(key);
        const index = (this.table.length - 1) & hash;
        /// BORROW: element of `table`, attribute `next`; valid in this function
        let nodeRef = this.table[index] ?? null;
        /// BORROW: `nodeRef`; valid in this function
        let previousRef: _HashMapEntry<K, V> | null = null;
        if (nodeRef !== null && nodeRef.tree) {
            nodeRef = _HashMapTreeBin.get(nodeRef, hash, key);
            if (nodeRef !== null) {
                _HashMapTreeBin.remove(this.table, nodeRef);
            }
        } else {
            while (nodeRef !== null && !HashMap.hasKey(nodeRef, hash, key)) {
                previousRef = nodeRef;
                nodeRef = nodeRef.next;
            }
            if (nodeRef !== null && previousRef !== null) {
                previousRef.next = nodeRef.next;
            } else if (nodeRef !== null) {
                this.table[index] = nodeRef.next;
            }
        }
        if (nodeRef === null) {
            return undefined;
        }
        this.modificationCount++;
        this.entryCount--;
        this.afterNodeRemoval(nodeRef);
        return nodeRef.value;
    }

    /** As in Java, the capacity does not change. */
    public clear(): void {
        this.modificationCount++;
        if (this.entryCount > 0) {
            this.entryCount = 0;
            this.table!.fill(null);
        }
    }

    public keySet(): K[] {
        return this.collect((nodeRef) => nodeRef.key);
    }

    public values(): V[] {
        return this.collect((nodeRef) => nodeRef.value);
    }

    public entrySet(): MapEntry<K, V>[] {
        return this.collect((nodeRef) => nodeRef);
    }

    /**
    Iterates the entries, as the iterator of the Java `entrySet()`.
    @throws ConcurrentModificationException (its `next`) when keys were added or removed after its creation
    */
    public [Symbol.iterator](): IterableIterator<MapEntry<K, V>> {
        const expectedModificationCount = this.modificationCount;
        /// BORROW: results of `firstNode` and `nodeAfter`; valid while this map is not modified
        let followingRef = this.firstNode();
        const iterator: IterableIterator<MapEntry<K, V>> = {
            next: (): IteratorResult<MapEntry<K, V>> => {
                if (followingRef === null) {
                    return { done: true, value: undefined };
                }
                if (this.modificationCount !== expectedModificationCount) {
                    throw new ConcurrentModificationException();
                }
                /// BORROW: `followingRef`; valid in this function
                const nodeRef = followingRef;
                followingRef = this.nodeAfter(nodeRef);
                return { done: false, value: nodeRef };
            },
            [Symbol.iterator]: () => iterator,
        };
        return iterator;
    }

    //= Operations that LinkedHashMap extends ===========================

    /// OWN: `next`: kept in attribute `next`
    /// OWN (return): new object; the caller owns it
    protected newNode(hash: number, key: K, value: V, next: _HashMapEntry<K, V> | null): _HashMapEntry<K, V> {
        return {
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
        };
    }

    /// BORROW: `_nodeRef`: valid during the call
    protected afterNodeRemoval(_nodeRef: _HashMapEntry<K, V>): void {}

    /** @return the first node of the iteration order, or null */
    /// BORROW (return): node of this map
    protected firstNode(): _HashMapEntry<K, V> | null {
        return this.entryCount === 0 ? null : this.firstNodeFrom(0);
    }

    /** @return the node that follows the given one in the iteration order, or null */
    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): node of this map
    protected nodeAfter(nodeRef: _HashMapEntry<K, V>): _HashMapEntry<K, V> | null {
        return nodeRef.next ?? this.firstNodeFrom(((this.table!.length - 1) & nodeRef.hash) + 1);
    }

    //=================================================================

    /** `HashMap.hash(Object)`: the high bits of the hash code take part in the choice of the bin. */
    private static spreadHash(key: unknown): number {
        const hash = Objects.hashCode(key);
        return hash ^ (hash >>> 16);
    }

    /// BORROW: `nodeRef`: valid during the call
    private static hasKey<K, V>(nodeRef: _HashMapEntry<K, V>, hash: number, key: K): boolean {
        return nodeRef.hash === hash && (nodeRef.key === key || Objects.equals(key, nodeRef.key));
    }

    /** @return the smallest power of two that is not less than the capacity */
    private static tableSizeFor(capacity: number): number {
        if (capacity <= 1) {
            return 1;
        }
        return capacity >= HashMap.MAXIMUM_CAPACITY
            ? HashMap.MAXIMUM_CAPACITY
            : 1 << (32 - Math.clz32(Math.trunc(capacity) - 1));
    }

    /// BORROW (return): first node of a bin of `table`
    private firstNodeFrom(index: number): _HashMapEntry<K, V> | null {
        /// BORROW: attribute `table`; valid in this function
        const tableRef = this.table!;
        for (let i = index; i < tableRef.length; i++) {
            /// BORROW: element of `tableRef`; valid in this function
            const firstRef = tableRef[i] ?? null;
            if (firstRef !== null) {
                return firstRef;
            }
        }
        return null;
    }

    private collect<T>(select: (nodeRef: _HashMapEntry<K, V>) => T): T[] {
        const selected: T[] = [];
        /// BORROW: results of `firstNode` and `nodeAfter`; valid in this function
        for (let nodeRef = this.firstNode(); nodeRef !== null; nodeRef = this.nodeAfter(nodeRef)) {
            selected.push(select(nodeRef));
        }
        return selected;
    }

    /// BORROW (return): node of this map
    private findNode(key: K): _HashMapEntry<K, V> | null {
        if (this.table === null) {
            return null;
        }
        const hash = HashMap.spreadHash(key);
        /// BORROW: element of `table`, attribute `next`; valid in this function
        let nodeRef = this.table[(this.table.length - 1) & hash] ?? null;
        if (nodeRef !== null && nodeRef.tree) {
            return _HashMapTreeBin.get(nodeRef, hash, key);
        }
        while (nodeRef !== null && !HashMap.hasKey(nodeRef, hash, key)) {
            nodeRef = nodeRef.next;
        }
        return nodeRef;
    }

    /** Makes a tree of a bin, or doubles the capacity when the table is still small. */
    /// BORROW: `tableRef`: attribute `table`; valid during the call
    private treeifyBin(tableRef: (_HashMapEntry<K, V> | null)[], index: number): void {
        if (tableRef.length < HashMap.MIN_TREEIFY_CAPACITY) {
            this.resize();
        } else {
            _HashMapTreeBin.fromList(tableRef, tableRef[index]!);
        }
    }

    /** Creates the table, or doubles its capacity. */
    /// BORROW (return): attribute `table`
    private resize(): (_HashMapEntry<K, V> | null)[] {
        /// BORROW: old value of attribute `table`; valid in this function
        const oldTableRef = this.table;
        const oldCapacity = oldTableRef === null ? 0 : oldTableRef.length;
        if (oldTableRef !== null && oldCapacity >= HashMap.MAXIMUM_CAPACITY) {
            this.threshold = Infinity;
            return oldTableRef;
        }
        const capacity = oldCapacity > 0 ? oldCapacity * 2 : this.threshold || HashMap.DEFAULT_INITIAL_CAPACITY;
        this.threshold = Math.trunc(capacity * HashMap.LOAD_FACTOR);
        const table = new Array<_HashMapEntry<K, V> | null>(capacity).fill(null);
        this.table = table;
        for (let i = 0; i < oldCapacity; i++) {
            /// BORROW: element of `oldTableRef`; valid in this function
            const firstRef = oldTableRef![i] ?? null;
            if (firstRef === null) {
                continue;
            }
            if (firstRef.next === null) {
                table[firstRef.hash & (capacity - 1)] = firstRef;
            } else if (firstRef.tree) {
                _HashMapTreeBin.split(table, firstRef, i, oldCapacity);
            } else {
                HashMap.splitList(table, firstRef, i, oldCapacity);
            }
        }
        return table;
    }

    /** Distributes the nodes of a list bin between its two new bins, keeping their order. */
    /// BORROW: `tableRef`, `firstRef`: valid during the call
    private static splitList<K, V>(
        tableRef: (_HashMapEntry<K, V> | null)[],
        firstRef: _HashMapEntry<K, V>,
        index: number,
        oldCapacity: number,
    ): void {
        /// BORROW: last node of the low bin; valid in this function
        let lowTailRef: _HashMapEntry<K, V> | null = null;
        /// BORROW: last node of the high bin; valid in this function
        let highTailRef: _HashMapEntry<K, V> | null = null;
        /// BORROW: parameter `firstRef`, attribute `next`; valid in this function
        for (let nodeRef: _HashMapEntry<K, V> | null = firstRef; nodeRef !== null; nodeRef = nodeRef.next) {
            if ((nodeRef.hash & oldCapacity) === 0) {
                if (lowTailRef === null) {
                    tableRef[index] = nodeRef;
                } else {
                    lowTailRef.next = nodeRef;
                }
                lowTailRef = nodeRef;
            } else {
                if (highTailRef === null) {
                    tableRef[index + oldCapacity] = nodeRef;
                } else {
                    highTailRef.next = nodeRef;
                }
                highTailRef = nodeRef;
            }
        }
        if (lowTailRef !== null) {
            lowTailRef.next = null;
        }
        if (highTailRef !== null) {
            highTailRef.next = null;
        }
    }
}
