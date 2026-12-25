import { Objects } from "./Objects.js";
import { TreeSet } from "./TreeSet.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";
import { _TreeMapEntry } from "./_TreeMapEntry.js";

/**
Emulation of `java.util.TreeMap`: the entries are kept sorted by key, using
the natural order of the keys (`compareTo`, or the numeric and string orders);
`keySet()` and `values()` give them in that order. As in `HashMap`,
`undefined` stands for the Java null of an absent key.
*/
export class TreeMap<K, V> {
    /// OWN: part of this object; released with it
    private readonly comparator: _NaturalOrderComparator<K> = new _NaturalOrderComparator<K>();
    /// OWN: elements are part of this object until `clear` or `remove`
    private readonly entries: _TreeMapEntry<K, V>[] = [];

    public constructor(other?: TreeMap<K, V>) {
        if (other !== undefined) {
            this.copyFrom(other);
        }
    }

    private copyFrom(other: TreeMap<K, V>): void {
        /// BORROW: element of `other.entries`; valid in this function
        for (const entryRef of other.entries) {
            this.entries.push(new _TreeMapEntry<K, V>(entryRef.getKey(), entryRef.getValue()));
        }
    }

    /**
    @return the index of the first entry whose key is not less than `key`
    @throws NullPointerException when the key is null
    */
    private lowerBound(key: K): number {
        Objects.requireNonNull(key);
        let low = 0;
        let high = this.entries.length;
        while (low < high) {
            const middle = low + globalThis.Math.trunc((high - low) / 2);
            if (this.comparator.compare(this.entries[middle]!.getKey(), key) < 0) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        return low;
    }

    /** @return the index of the entry with the key, or -1 */
    private indexOf(key: K): number {
        const index = this.lowerBound(key);
        if (index < this.entries.length && this.comparator.compare(key, this.entries[index]!.getKey()) >= 0) {
            return index;
        }
        return -1;
    }

    public clear(): void {
        this.entries.length = 0;
    }

    public size(): number {
        return this.entries.length;
    }

    public isEmpty(): boolean {
        return this.entries.length === 0;
    }

    public containsKey(key: K): boolean {
        return this.indexOf(key) >= 0;
    }

    /** @return the value of the key, or undefined when the key is not present */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    public get(key: K): V | undefined {
        const index = this.indexOf(key);
        return index < 0 ? undefined : this.entries[index]!.getValue();
    }

    public getOrDefault(key: K, defaultValue: V): V {
        const index = this.indexOf(key);
        return index < 0 ? defaultValue : this.entries[index]!.getValue();
    }

    /** @return the previous value of the key, or undefined when it was not present */
    public put(key: K, value: V): V | undefined {
        const index = this.lowerBound(key);
        if (index < this.entries.length && this.comparator.compare(key, this.entries[index]!.getKey()) >= 0) {
            const previous = this.entries[index]!.getValue();
            this.entries[index]!.setValue(value);
            return previous;
        }
        this.entries.splice(index, 0, new _TreeMapEntry<K, V>(key, value));
        return undefined;
    }

    /**
    Inserts the key with the given value only when it is not present.
    @return the value that the key already had, or undefined when it was not present
    */
    public putIfAbsent(key: K, value: V): V | undefined {
        const index = this.lowerBound(key);
        if (index < this.entries.length && this.comparator.compare(key, this.entries[index]!.getKey()) >= 0) {
            const previous = this.entries[index]!.getValue();
            // As Java, a key with a null value takes the new one
            if (previous === null || previous === undefined) {
                this.entries[index]!.setValue(value);
            }
            return previous;
        }
        this.entries.splice(index, 0, new _TreeMapEntry<K, V>(key, value));
        return undefined;
    }

    /** @return the value that the key had, or undefined when it was not present */
    public remove(key: K): V | undefined {
        const index = this.indexOf(key);
        if (index < 0) {
            return undefined;
        }
        return this.entries.splice(index, 1)[0]!.getValue();
    }

    /**
    As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    of the keys (Java gives a view of the map).
    */
    public keySet(): TreeSet<K> {
        return new TreeSet<K>(this.entries.map((entry) => entry.getKey()));
    }

    /**
    As Java `TreeMap.values`: the values in the order of their keys.
    Deviation: a copy of the values (Java gives a view of the map).
    */
    public values(): V[] {
        return this.entries.map((entry) => entry.getValue());
    }
}
