import { NullPointerException } from "../lang/NullPointerException.js";
import { UnsupportedOperationException } from "../lang/UnsupportedOperationException.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { type Iterator } from "./Iterator.js";

/**
Emulation of `java.util.ArrayDeque`: a circular array whose capacity, always a
power of two, doubles when it is full. As in Java, `null` elements are not
accepted. `undefined` stands for the Java null of the empty deque.
*/
export class ArrayDeque<E> implements Iterable<E> {
    private static readonly MIN_INITIAL_CAPACITY: number = 16;

    /// OWN: part of this object until `ArrayDeque.doubleCapacity`
    private elements: (E | undefined)[] = [];
    private head = 0;
    private tail = 0;
    private capacity = 0;

    /** @param numElementsOrValues initial capacity, or the elements to copy (from first to last) */
    public constructor(numElementsOrValues: number | Iterable<E> = ArrayDeque.MIN_INITIAL_CAPACITY - 1) {
        if (typeof numElementsOrValues === "number") {
            let initialCapacity = ArrayDeque.MIN_INITIAL_CAPACITY;
            while (initialCapacity < numElementsOrValues + 1) {
                initialCapacity *= 2;
            }
            this.allocate(initialCapacity);
            return;
        }
        this.allocate(ArrayDeque.MIN_INITIAL_CAPACITY);
        for (const value of numElementsOrValues) {
            this.addLast(value);
        }
    }

    private allocate(numElements: number): void {
        this.capacity = numElements;
        this.elements = new Array<E | undefined>(numElements).fill(undefined);
        this.head = 0;
        this.tail = 0;
    }

    private mask(): number {
        return this.capacity - 1;
    }

    private doubleCapacity(): void {
        const p = this.head;
        const n = this.capacity;
        const r = n - p;
        const newCapacity = n * 2;
        const a = new Array<E | undefined>(newCapacity).fill(undefined);
        for (let i = 0; i < r; i++) {
            a[i] = this.elements[p + i];
        }
        for (let i = 0; i < p; i++) {
            a[r + i] = this.elements[i];
        }
        this.elements = a;
        this.capacity = newCapacity;
        this.head = 0;
        this.tail = n;
    }

    public size(): number {
        return (this.tail - this.head) & this.mask();
    }

    public isEmpty(): boolean {
        return this.head === this.tail;
    }

    public clear(): void {
        this.elements.fill(undefined);
        this.head = 0;
        this.tail = 0;
    }

    /** @throws NullPointerException when the element is null */
    public addFirst(e: E): void {
        ArrayDeque.requireElement(e);
        this.head = (this.head - 1) & this.mask();
        this.elements[this.head] = e;
        if (this.head === this.tail) {
            this.doubleCapacity();
        }
    }

    /** @throws NullPointerException when the element is null */
    public addLast(e: E): void {
        ArrayDeque.requireElement(e);
        this.elements[this.tail] = e;
        this.tail = (this.tail + 1) & this.mask();
        if (this.tail === this.head) {
            this.doubleCapacity();
        }
    }

    /** As `addLast`. */
    public add(e: E): boolean {
        this.addLast(e);
        return true;
    }

    public push(e: E): void {
        this.addFirst(e);
    }

    /** @throws NoSuchElementException when the deque is empty */
    public removeFirst(): E {
        if (this.isEmpty()) {
            throw new NoSuchElementException();
        }
        return this.pollFirst() as E;
    }

    /** @throws NoSuchElementException when the deque is empty */
    public removeLast(): E {
        if (this.isEmpty()) {
            throw new NoSuchElementException();
        }
        return this.pollLast() as E;
    }

    /** @throws NoSuchElementException when the deque is empty */
    public pop(): E {
        return this.removeFirst();
    }

    public peekFirst(): E | undefined {
        return this.elements[this.head];
    }

    public peekLast(): E | undefined {
        return this.elements[(this.tail - 1) & this.mask()];
    }

    public pollFirst(): E | undefined {
        if (this.isEmpty()) {
            return undefined;
        }
        const result = this.elements[this.head];
        this.elements[this.head] = undefined;
        this.head = (this.head + 1) & this.mask();
        return result;
    }

    public pollLast(): E | undefined {
        if (this.isEmpty()) {
            return undefined;
        }
        const i = (this.tail - 1) & this.mask();
        const result = this.elements[i];
        this.elements[i] = undefined;
        this.tail = i;
        return result;
    }

    /** As Java `ArrayDeque.iterator`: from the first (head) to the last element. */
    public iterator(): Iterator<E> {
        let cursor = 0;
        return {
            hasNext: (): boolean => {
                return cursor < this.size();
            },
            next: (): E => {
                if (cursor >= this.size()) {
                    throw new NoSuchElementException();
                }
                return this.elements[(this.head + cursor++) & this.mask()] as E;
            },
            remove: (): void => {
                throw new UnsupportedOperationException("remove");
            },
        };
    }

    public *[Symbol.iterator](): IterableIterator<E> {
        const iterator = this.iterator();
        while (iterator.hasNext()) {
            yield iterator.next();
        }
    }

    private static requireElement(e: unknown): void {
        if (e === null || e === undefined) {
            throw new NullPointerException();
        }
    }
}
