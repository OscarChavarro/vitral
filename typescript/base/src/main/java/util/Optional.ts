import { NullPointerException } from "../lang/NullPointerException.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { Objects } from "./Objects.js";

/**
Emulation of `java.util.Optional`: a value or nothing. It does not change.
`undefined` and `null` stand for the null of Java.
*/
export class Optional<T> {
    private readonly value: T | null | undefined;

    private constructor(value: T | null | undefined) {
        this.value = value;
    }

    public static empty<T>(): Optional<T> {
        return new Optional<T>(undefined);
    }

    /** @throws NullPointerException when the value is null */
    public static of<T>(value: T): Optional<T> {
        if (value === undefined || value === null) {
            throw new NullPointerException();
        }
        return new Optional<T>(value);
    }

    public static ofNullable<T>(value: T | null | undefined): Optional<T> {
        return new Optional<T>(value);
    }

    public isPresent(): boolean {
        return this.value !== undefined && this.value !== null;
    }

    public isEmpty(): boolean {
        return !this.isPresent();
    }

    /** @throws NoSuchElementException when there is no value */
    public get(): T {
        return this.orElseThrow();
    }

    /**
    @param exceptionSupplier gives what is thrown without a value; `NoSuchElementException` by default
    */
    public orElseThrow(exceptionSupplier?: () => Error): T {
        if (this.value === undefined || this.value === null) {
            throw exceptionSupplier === undefined
                ? new NoSuchElementException("No value present")
                : exceptionSupplier();
        }
        return this.value;
    }

    public orElse(other: T): T {
        return this.value ?? other;
    }

    /** @param supplier called only without a value */
    public orElseGet(supplier: () => T): T {
        return this.value ?? supplier();
    }

    public ifPresent(action: (value: T) => void): void {
        if (this.value !== undefined && this.value !== null) {
            action(this.value);
        }
    }

    /** @param emptyAction called without a value */
    public ifPresentOrElse(action: (value: T) => void, emptyAction: () => void): void {
        if (this.value !== undefined && this.value !== null) {
            action(this.value);
        } else {
            emptyAction();
        }
    }

    /** @return this optional when the predicate is true for its value, or an empty one */
    public filter(predicate: (value: T) => boolean): Optional<T> {
        return this.value === undefined || this.value === null || predicate(this.value) ? this : Optional.empty<T>();
    }

    /** @return the result of the function in an optional, empty without a value or when the result is null */
    public map<U>(mapper: (value: T) => U | null | undefined): Optional<U> {
        return this.value === undefined || this.value === null
            ? Optional.empty<U>()
            : Optional.ofNullable<U>(mapper(this.value));
    }

    public flatMap<U>(mapper: (value: T) => Optional<U>): Optional<U> {
        return this.value === undefined || this.value === null
            ? Optional.empty<U>()
            : Objects.requireNonNull(mapper(this.value));
    }

    /// BORROW: `other`: valid during the call
    public equals(other: unknown): boolean {
        return (
            other instanceof Optional &&
            this.isPresent() === other.isPresent() &&
            (this.isEmpty() || Objects.equals(this.value, other.value))
        );
    }

    public hashCode(): number {
        return Objects.hashCode(this.value);
    }
}
