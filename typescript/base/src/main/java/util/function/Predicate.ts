import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.Predicate`: a condition over a value.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class Predicate<T> {
    public abstract test(value: T): boolean;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of<T>(operation: ((value: T) => boolean) | { test(value: T): boolean }): Predicate<T> {
        Objects.requireNonNull(operation);
        return new LambdaPredicate<T>(typeof operation === "function" ? operation : (value) => operation.test(value));
    }

    /** Short-circuiting: the other one is not evaluated when this one is false. */
    /// BORROW: `otherRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public and(otherRef: Predicate<T>): Predicate<T> {
        Objects.requireNonNull(otherRef);
        return Predicate.of((value: T) => this.test(value) && otherRef.test(value));
    }

    /** Short-circuiting: the other one is not evaluated when this one is true. */
    /// BORROW: `otherRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public or(otherRef: Predicate<T>): Predicate<T> {
        Objects.requireNonNull(otherRef);
        return Predicate.of((value: T) => this.test(value) || otherRef.test(value));
    }

    /// OWN (return): new object; the caller owns it
    public negate(): Predicate<T> {
        return Predicate.of((value: T) => !this.test(value));
    }

    /// BORROW: `targetRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static not<T>(targetRef: Predicate<T>): Predicate<T> {
        Objects.requireNonNull(targetRef);
        return targetRef.negate();
    }

    /** @return a predicate that compares with `Objects.equals` */
    /// BORROW: `targetRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static isEqual<T>(targetRef: unknown): Predicate<T> {
        return Predicate.of((value: T) => Objects.equals(targetRef, value));
    }
}

class LambdaPredicate<T> extends Predicate<T> {
    public constructor(private readonly operation: (value: T) => boolean) {
        super();
    }

    public override test(value: T): boolean {
        return this.operation(value);
    }
}
