import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.Consumer`: does something with a value.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class Consumer<T> {
    public abstract accept(value: T): void;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public static of<T>(operation: ((value: T) => void) | { accept(value: T): void }): Consumer<T> {
        Objects.requireNonNull(operation);
        return new LambdaConsumer<T>(typeof operation === "function" ? operation : (value) => operation.accept(value));
    }

    /** @return a consumer that calls this one and then the other */
    /// BORROW: `afterRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public andThen(afterRef: Consumer<T>): Consumer<T> {
        Objects.requireNonNull(afterRef);
        return Consumer.of((value: T) => {
            this.accept(value);
            afterRef.accept(value);
        });
    }
}

class LambdaConsumer<T> extends Consumer<T> {
    public constructor(private readonly operation: (value: T) => void) {
        super();
    }

    public override accept(value: T): void {
        this.operation(value);
    }
}
