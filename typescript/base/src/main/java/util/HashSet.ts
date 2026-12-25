import { HashMap } from "./HashMap.js";
import { Objects } from "./Objects.js";

/**
Emulation of `java.util.HashSet`: the keys of a `HashMap`, with its equality
and its iteration order.
*/
export class HashSet<T> implements Iterable<T> {
    /// OWN: part of this object; released with it
    private readonly map: HashMap<T, boolean>;

    /**
    @param source initial capacity, or the elements to copy
    @throws IllegalArgumentException when the initial capacity is negative
    */
    /// BORROW: `source`: valid during the call
    public constructor(source?: number | Iterable<T>) {
        if (source === undefined || typeof source === "number") {
            this.map = this.createMap(source);
            return;
        }
        const values = Array.from(source);
        this.map = this.createMap(Math.max(Math.trunc(Math.fround(values.length / 0.75)) + 1, 16));
        for (const value of values) {
            this.add(value);
        }
    }

    /** The map of the elements. It is called by the constructor, so it can not use attributes. */
    /// OWN (return): new object; the caller owns it
    protected createMap(initialCapacity?: number): HashMap<T, boolean> {
        return new HashMap<T, boolean>(initialCapacity);
    }

    /** @return true if the element was not present before */
    public add(value: T): boolean {
        return this.map.put(value, true) === undefined;
    }

    /** @return true if the element was present */
    public remove(value: T): boolean {
        return this.map.remove(value) !== undefined;
    }

    public contains(value: T): boolean {
        return this.map.containsKey(value);
    }

    /** @return true if this set changed */
    /// BORROW: `values`: valid during the call
    public addAll(values: Iterable<T>): boolean {
        let isChanged = false;
        for (const value of values) {
            isChanged = this.add(value) || isChanged;
        }
        return isChanged;
    }

    /** @return true when all the given elements are in this set */
    /// BORROW: `values`: valid during the call
    public containsAll(values: Iterable<T>): boolean {
        for (const value of values) {
            if (!this.contains(value)) {
                return false;
            }
        }
        return true;
    }

    /** Java `Set.equals`: the same elements, in any order. */
    /// BORROW: `other`: valid during the call
    public equals(other: unknown): boolean {
        return (
            other === this ||
            (other instanceof HashSet && other.size() === this.size() && this.containsAll(other as HashSet<T>))
        );
    }

    /** Java `Set.hashCode`: the sum of the ones of the elements. */
    public hashCode(): number {
        let hash = 0;
        for (const value of this) {
            hash = (hash + Objects.hashCode(value)) | 0;
        }
        return hash;
    }

    public clear(): void {
        this.map.clear();
    }

    public size(): number {
        return this.map.size();
    }

    public isEmpty(): boolean {
        return this.map.isEmpty();
    }

    /** @throws ConcurrentModificationException (its `next`) when elements were added or removed after its creation */
    public [Symbol.iterator](): IterableIterator<T> {
        const entries = this.map[Symbol.iterator]();
        const iterator: IterableIterator<T> = {
            next: (): IteratorResult<T> => {
                const result = entries.next();
                return result.done ? result : { done: false, value: result.value.key };
            },
            [Symbol.iterator]: () => iterator,
        };
        return iterator;
    }
}
