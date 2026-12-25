import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { NullPointerException } from "../lang/NullPointerException.js";
import { UnsupportedOperationException } from "../lang/UnsupportedOperationException.js";
import { ConcurrentModificationException } from "./ConcurrentModificationException.js";
import { type Iterator } from "./Iterator.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { Objects } from "./Objects.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";

/**
Emulation of `java.util.PriorityQueue`: a binary heap with the natural order of
the elements (`compareTo`, or the numeric order). `undefined` stands for the
Java null of the empty queue.
*/
export class PriorityQueue<T> implements Iterable<T> {
    private static readonly DEFAULT_CAPACITY: number = 11;

    /// OWN: part of this object; released with it
    private readonly comparator: _NaturalOrderComparator<T> = new _NaturalOrderComparator<T>();
    private currentSize = 0;
    private modificationCount = 0;
    /** The heap is from data[1] to data[currentSize]. */
    /// OWN: part of this queue; released with it.
    private data: (T | undefined)[] = [undefined];

    public constructor(initialCapacity: number = PriorityQueue.DEFAULT_CAPACITY) {
        if (initialCapacity < 1) {
            throw new IllegalArgumentException();
        }
    }

    private lessThan(a: T, b: T): boolean {
        return this.comparator.compare(a, b) < 0;
    }

    private siftUp(index: number): void {
        if (index < 2) {
            return;
        }
        const parentIndex = globalThis.Math.trunc(index / 2);
        if (this.lessThan(this.data[index] as T, this.data[parentIndex] as T)) {
            const tempEntry = this.data[index];
            this.data[index] = this.data[parentIndex];
            this.data[parentIndex] = tempEntry;
            this.siftUp(parentIndex);
        }
    }

    private siftDown(index: number): void {
        let childIndex = index * 2;
        if (childIndex <= this.currentSize) {
            if (
                childIndex + 1 <= this.currentSize &&
                this.lessThan(this.data[childIndex + 1] as T, this.data[childIndex] as T)
            ) {
                childIndex++;
            }
            if (this.lessThan(this.data[childIndex] as T, this.data[index] as T)) {
                const tempEntry = this.data[index];
                this.data[index] = this.data[childIndex];
                this.data[childIndex] = tempEntry;
                this.siftDown(childIndex);
            }
        }
    }

    /** @throws NullPointerException when the element is null */
    public add(elem: T): boolean {
        return this.offer(elem);
    }

    /** @throws NullPointerException when the element is null */
    public offer(elem: T): boolean {
        if (elem === null || elem === undefined) {
            throw new NullPointerException();
        }
        this.modificationCount++;
        this.currentSize++;
        this.data[this.currentSize] = elem;
        this.siftUp(this.currentSize);
        return true;
    }

    public peek(): T | undefined {
        return this.currentSize < 1 ? undefined : this.data[1];
    }

    public poll(): T | undefined {
        if (this.currentSize < 1) {
            return undefined;
        }
        const top = this.data[1];
        this.removeAt(1);
        return top;
    }

    private removeAt(index: number): void {
        this.modificationCount++;
        const last = this.data.pop() as T;
        this.currentSize--;
        if (index > this.currentSize) {
            return;
        }
        this.data[index] = last;
        this.siftDown(index);
        if (this.data[index] === last) {
            this.siftUp(index);
        }
    }

    public size(): number {
        return this.currentSize;
    }

    public isEmpty(): boolean {
        return this.currentSize === 0;
    }

    public clear(): void {
        this.modificationCount++;
        this.currentSize = 0;
        this.data.length = 1;
    }

    /**
    As Java `PriorityQueue.iterator`: the elements in no particular order (the
    order of the heap). `next` throws `ConcurrentModificationException` when
    the queue was modified after the creation of the iterator.
    */
    public iterator(): Iterator<T> {
        const expectedModificationCount = this.modificationCount;
        let cursor = 0;
        return {
            hasNext: (): boolean => {
                return cursor < this.currentSize;
            },
            next: (): T => {
                if (this.modificationCount !== expectedModificationCount) {
                    throw new ConcurrentModificationException();
                }
                if (cursor >= this.currentSize) {
                    throw new NoSuchElementException();
                }
                return this.data[++cursor] as T;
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

    public removeIf(p: (elem: T) => boolean): boolean {
        let removed = false;
        let w = 1;
        for (let r = 1; r <= this.currentSize; r++) {
            if (p(this.data[r] as T)) {
                removed = true;
            } else {
                this.data[w++] = this.data[r];
            }
        }
        if (removed) {
            this.modificationCount++;
            this.currentSize = w - 1;
            this.data.length = w;
            for (let i = globalThis.Math.trunc(this.currentSize / 2); i >= 1; i--) {
                this.siftDown(i);
            }
        }
        return removed;
    }

    public forEach(action: (elem: T) => void): void {
        const expectedModificationCount = this.modificationCount;
        const size = this.currentSize;
        for (let i = 1; i <= size; i++) {
            action(this.data[i] as T);
        }
        if (this.modificationCount !== expectedModificationCount) {
            throw new ConcurrentModificationException();
        }
    }

    private indexOf(elem: T): number {
        for (let i = 1; i <= this.currentSize; i++) {
            if (Objects.equals(elem, this.data[i])) {
                return i;
            }
        }
        return -1;
    }

    public contains(elem: T): boolean {
        return this.indexOf(elem) >= 0;
    }

    public remove(elem: T): boolean {
        const index = this.indexOf(elem);
        if (index < 0) {
            return false;
        }
        this.removeAt(index);
        return true;
    }

    /** As Java `PriorityQueue.toArray`: in the order of `iterator()`. */
    public toArray(): T[] {
        return this.data.slice(1) as T[];
    }
}
