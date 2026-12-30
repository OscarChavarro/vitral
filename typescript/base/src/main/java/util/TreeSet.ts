import { UnsupportedOperationException } from "../lang/UnsupportedOperationException.js";
import { ConcurrentModificationException } from "./ConcurrentModificationException.js";
import { type Iterator } from "./Iterator.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { TreeMap } from "./TreeMap.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";
import { _RedBlackTree } from "./_RedBlackTree.js";
import type { _TreeMapEntry } from "./_TreeMapEntry.js";
import type { _TreeMapNode } from "./_TreeMapNode.js";

/**
Emulation of `java.util.TreeSet`: the keys of a `TreeMap`, sorted with their
natural order (`compareTo`, or the numeric and string orders), and
`iterator()` gives them in that order.
*/
export class TreeSet<T> implements Iterable<T> {
    /// OWN: part of this object; released with it
    private readonly map: TreeMap<T, boolean> = new TreeMap<T, boolean>();
    private modificationCount = 0;

    public constructor(values?: Iterable<T>) {
        if (values !== undefined) {
            for (const value of values) {
                this.add(value);
            }
        }
    }

    /// ARENA: `nodeRef`: entry of the map of a set
    private static elementOf<T>(nodeRef: _TreeMapNode): T {
        return (nodeRef as _TreeMapEntry<T, boolean>).getKey();
    }

    public clear(): void {
        this.map.clear();
        this.modificationCount++;
    }

    public size(): number {
        return this.map.size();
    }

    public isEmpty(): boolean {
        return this.map.isEmpty();
    }

    /** @throws NullPointerException when the element is null */
    public contains(element: T): boolean {
        return this.map.containsKey(element);
    }

    /**
    @return true if the element was not present before
    @throws NullPointerException when the element is null
    */
    public add(element: T): boolean {
        if (this.map.putIfAbsent(element, true) !== undefined) {
            return false;
        }
        this.modificationCount++;
        return true;
    }

    /** Adds an element that is greater than all the other ones, without comparing it (internal to `TreeMap`). */
    public _addLast(element: T): void {
        this.map._addLast(element, true);
        this.modificationCount++;
    }

    /**
    @return true if the element was present
    @throws NullPointerException when the element is null
    */
    public remove(element: T): boolean {
        if (this.map.remove(element) === undefined) {
            return false;
        }
        this.modificationCount++;
        return true;
    }

    /** @return true if both sets have the same elements (Java `Set.equals`) */
    public equals(other: TreeSet<T>): boolean {
        if (this.size() !== other.size()) {
            return false;
        }
        const comparator = new _NaturalOrderComparator<T>();
        const others = other.iterator();
        for (const element of this) {
            if (comparator.compare(element, others.next()) !== 0) {
                return false;
            }
        }
        return true;
    }

    /**
    As Java `TreeSet.iterator`: the elements in ascending order. `next` throws
    `ConcurrentModificationException` when elements were added or removed
    after the creation of the iterator.
    */
    public iterator(): Iterator<T> {
        const expectedModificationCount = this.modificationCount;
        /// ARENA: entry that `next` gives, known before it is asked for, as in Java, or null
        let followingRef = this.map._getTree().getFirst();
        return {
            hasNext: (): boolean => {
                return followingRef !== null;
            },
            next: (): T => {
                if (followingRef === null) {
                    throw new NoSuchElementException();
                }
                if (this.modificationCount !== expectedModificationCount) {
                    throw new ConcurrentModificationException();
                }
                const element = TreeSet.elementOf<T>(followingRef);
                followingRef = _RedBlackTree.getFollowing(followingRef);
                return element;
            },
            remove: (): void => {
                throw new UnsupportedOperationException("remove");
            },
        };
    }

    public *[Symbol.iterator](): IterableIterator<T> {
        const iterator = this.iterator();
        while (iterator.hasNext()) {
            yield iterator.next();
        }
    }

    /** @throws NoSuchElementException when the set is empty */
    public first(): T {
        /// ARENA: entry of the map; valid in this function
        const nodeRef = this.map._getTree().getFirst();
        if (nodeRef === null) {
            throw new NoSuchElementException();
        }
        return TreeSet.elementOf<T>(nodeRef);
    }

    /** @throws NoSuchElementException when the set is empty */
    public last(): T {
        /// ARENA: entry of the map; valid in this function
        const nodeRef = this.map._getTree().getLast();
        if (nodeRef === null) {
            throw new NoSuchElementException();
        }
        return TreeSet.elementOf<T>(nodeRef);
    }
}
