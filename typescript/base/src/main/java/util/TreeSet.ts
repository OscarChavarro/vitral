import { UnsupportedOperationException } from "../lang/UnsupportedOperationException.js";
import { ConcurrentModificationException } from "./ConcurrentModificationException.js";
import { type Iterator } from "./Iterator.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { Objects } from "./Objects.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";

/**
Emulation of `java.util.TreeSet`: the elements are kept sorted with their
natural order (`compareTo`, or the numeric and string orders), and
`iterator()` gives them in that order.
*/
export class TreeSet<T> implements Iterable<T> {
    /// OWN: part of this object; released with it
    private readonly comparator: _NaturalOrderComparator<T> = new _NaturalOrderComparator<T>();
    private readonly elements: T[] = [];
    private modificationCount = 0;

    public constructor(values?: Iterable<T>) {
        if (values !== undefined) {
            for (const value of values) {
                this.add(value);
            }
        }
    }

    /**
    @return the index of the first element that is not less than `element`
    @throws NullPointerException when the element is null
    */
    private lowerBound(element: T): number {
        Objects.requireNonNull(element);
        let low = 0;
        let high = this.elements.length;
        while (low < high) {
            const middle = low + globalThis.Math.trunc((high - low) / 2);
            if (this.comparator.compare(this.elements[middle] as T, element) < 0) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        return low;
    }

    public clear(): void {
        this.elements.length = 0;
        this.modificationCount++;
    }

    public size(): number {
        return this.elements.length;
    }

    public isEmpty(): boolean {
        return this.elements.length === 0;
    }

    public contains(element: T): boolean {
        const index = this.lowerBound(element);
        return index < this.elements.length && this.comparator.compare(element, this.elements[index] as T) >= 0;
    }

    /** @return true if the element was not present before */
    public add(element: T): boolean {
        const index = this.lowerBound(element);
        if (index < this.elements.length && this.comparator.compare(element, this.elements[index] as T) >= 0) {
            return false;
        }
        this.elements.splice(index, 0, element);
        this.modificationCount++;
        return true;
    }

    /** @return true if the element was present */
    public remove(element: T): boolean {
        const index = this.lowerBound(element);
        if (index < this.elements.length && this.comparator.compare(element, this.elements[index] as T) >= 0) {
            this.elements.splice(index, 1);
            this.modificationCount++;
            return true;
        }
        return false;
    }

    /** @return true if both sets have the same elements (Java `Set.equals`) */
    public equals(other: TreeSet<T>): boolean {
        if (this.elements.length !== other.elements.length) {
            return false;
        }
        for (let i = 0; i < this.elements.length; i++) {
            if (this.comparator.compare(this.elements[i] as T, other.elements[i] as T) !== 0) {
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
        let cursor = 0;
        // Known before the next element is asked for, as in Java
        let following = this.elements.length > 0;
        return {
            hasNext: (): boolean => {
                return following;
            },
            next: (): T => {
                if (!following) {
                    throw new NoSuchElementException();
                }
                if (this.modificationCount !== expectedModificationCount) {
                    throw new ConcurrentModificationException();
                }
                const element = this.elements[cursor++] as T;
                following = cursor < this.elements.length;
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
        if (this.elements.length === 0) {
            throw new NoSuchElementException();
        }
        return this.elements[0] as T;
    }

    /** @throws NoSuchElementException when the set is empty */
    public last(): T {
        if (this.elements.length === 0) {
            throw new NoSuchElementException();
        }
        return this.elements[this.elements.length - 1] as T;
    }
}
