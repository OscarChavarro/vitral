import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.IntConsumer`: does something with an integer.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class IntConsumer {
    public abstract accept(value: number): void;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of(operation: ((value: number) => void) | { accept(value: number): void }): IntConsumer {
        Objects.requireNonNull(operation);
        return new LambdaIntConsumer(typeof operation === "function" ? operation : (value) => operation.accept(value));
    }
}

class LambdaIntConsumer extends IntConsumer {
    public constructor(private readonly operation: (value: number) => void) {
        super();
    }

    public override accept(value: number): void {
        this.operation(value);
    }
}
