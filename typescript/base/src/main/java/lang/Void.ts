/**
Java's `java.lang.Void`: names the type of "no value", as in
`Callable<Void | null>`. It has no objects: the only value is `null`.
*/
export class Void {
    // Makes the type different from the empty one, to which any value belongs
    private readonly neverInstantiated!: never;

    private constructor() {}
}
