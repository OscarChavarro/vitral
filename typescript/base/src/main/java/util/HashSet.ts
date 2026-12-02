import { Objects } from "./Objects.js";

/** Insertion-preserving set with Java equality dispatch for common primitive values. */
export class HashSet<T> implements Iterable<T> {
    protected readonly values: T[] = [];
    public constructor(source?: Iterable<T>) {
        if (source !== undefined) for (const value of source) this.add(value);
    }
    public add(value: T): boolean {
        if (this.contains(value)) return false;
        this.values.push(value);
        return true;
    }
    public remove(value: T): boolean {
        const index = this.values.findIndex((current) => Objects.equals(current, value));
        if (index < 0) return false;
        this.values.splice(index, 1);
        return true;
    }
    public contains(value: T): boolean {
        return this.values.some((current) => Objects.equals(current, value));
    }
    public clear(): void {
        this.values.length = 0;
    }
    public size(): number {
        return this.values.length;
    }
    public isEmpty(): boolean {
        return this.values.length === 0;
    }
    public *[Symbol.iterator](): IterableIterator<T> {
        yield* this.values.slice();
    }
}
