import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.BiConsumer`: does something with two values.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class BiConsumer<T, U> {
    public abstract accept(first: T, second: U): void;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of<T, U>(
        operation: ((first: T, second: U) => void) | { accept(first: T, second: U): void },
    ): BiConsumer<T, U> {
        Objects.requireNonNull(operation);
        return new LambdaBiConsumer<T, U>(
            typeof operation === "function" ? operation : (first, second) => operation.accept(first, second),
        );
    }

    /** @return a consumer that calls this one and then the other */
    /// BORROW: `afterRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public andThen(afterRef: BiConsumer<T, U>): BiConsumer<T, U> {
        Objects.requireNonNull(afterRef);
        return BiConsumer.of((first: T, second: U) => {
            this.accept(first, second);
            afterRef.accept(first, second);
        });
    }
}

class LambdaBiConsumer<T, U> extends BiConsumer<T, U> {
    public constructor(private readonly operation: (first: T, second: U) => void) {
        super();
    }

    public override accept(first: T, second: U): void {
        this.operation(first, second);
    }
}
