import { HashMap } from "./HashMap.js";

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
