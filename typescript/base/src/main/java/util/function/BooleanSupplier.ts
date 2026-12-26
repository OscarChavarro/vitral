import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.BooleanSupplier`: gives a boolean.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class BooleanSupplier {
    public abstract getAsBoolean(): boolean;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of(operation: (() => boolean) | { getAsBoolean(): boolean }): BooleanSupplier {
        Objects.requireNonNull(operation);
        return new LambdaBooleanSupplier(typeof operation === "function" ? operation : () => operation.getAsBoolean());
    }
}

class LambdaBooleanSupplier extends BooleanSupplier {
    public constructor(private readonly operation: () => boolean) {
        super();
    }

    public override getAsBoolean(): boolean {
        return this.operation();
    }
}
