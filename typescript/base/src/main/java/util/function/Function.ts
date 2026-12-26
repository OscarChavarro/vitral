import { Objects } from "../Objects.js";

/**
Emulation of `java.util.function.Function`: gives a result for a value.

A TypeScript function does not have the methods of the Java interface, so `of`
makes one of these objects from it, as the compiler of Java does with a lambda.
*/
export abstract class Function<T, R> {
    public abstract apply(value: T): R;

    /**
    @param operation a function, or an object with the method
    @throws NullPointerException when it is null
    */
    /// BORROW: `operation`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    // Overloads: every function of JavaScript has an `apply` too, which would confuse the inference of `R`
    public static of<T, R>(operation: (value: T) => R): Function<T, R>;
    public static of<T, R>(operation: { apply(value: T): R }): Function<T, R>;
    public static of<T, R>(operation: ((value: T) => R) | { apply(value: T): R }): Function<T, R> {
        Objects.requireNonNull(operation);
        return new LambdaFunction<T, R>(
            typeof operation === "function" ? operation : (value) => operation.apply(value),
        );
    }

    /** @return a function that applies the other one and then this one */
    /// BORROW: `beforeRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public compose<V>(beforeRef: Function<V, T>): Function<V, R> {
        Objects.requireNonNull(beforeRef);
        return Function.of((value: V) => this.apply(beforeRef.apply(value)));
    }

    /** @return a function that applies this one and then the other */
    /// BORROW: `afterRef`: object of the caller; must live as long as the result
    /// OWN (return): new object; the caller owns it
    public andThen<V>(afterRef: Function<R, V>): Function<T, V> {
        Objects.requireNonNull(afterRef);
        return Function.of((value: T) => afterRef.apply(this.apply(value)));
    }

    /** @return a function that gives its argument */
    /// OWN (return): new object; the caller owns it
    public static identity<T>(): Function<T, T> {
        return Function.of((value: T) => value);
    }
}

class LambdaFunction<T, R> extends Function<T, R> {
    public constructor(private readonly operation: (value: T) => R) {
        super();
    }

    public override apply(value: T): R {
        return this.operation(value);
    }
}
