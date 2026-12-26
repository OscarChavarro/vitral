import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.Supplier`: gives a value.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class Supplier<T> {
    public abstract get(): T;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of<T>(operation: (() => T) | { get(): T }): Supplier<T> {
        Objects.requireNonNull(operation);
        return new LambdaSupplier<T>(typeof operation === "function" ? operation : () => operation.get());
    }
}

class LambdaSupplier<T> extends Supplier<T> {
    public constructor(private readonly operation: () => T) {
        super();
    }

    public override get(): T {
        return this.operation();
    }
}
