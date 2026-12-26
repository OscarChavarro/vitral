import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.ToDoubleFunction`: gives a number for a value.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class ToDoubleFunction<T> {
    public abstract applyAsDouble(value: T): number;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of<T>(operation: ((value: T) => number) | { applyAsDouble(value: T): number }): ToDoubleFunction<T> {
        Objects.requireNonNull(operation);
        return new LambdaToDoubleFunction<T>(
            typeof operation === "function" ? operation : (value) => operation.applyAsDouble(value),
        );
    }
}

class LambdaToDoubleFunction<T> extends ToDoubleFunction<T> {
    public constructor(private readonly operation: (value: T) => number) {
        super();
    }

    public override applyAsDouble(value: T): number {
        return this.operation(value);
    }
}
