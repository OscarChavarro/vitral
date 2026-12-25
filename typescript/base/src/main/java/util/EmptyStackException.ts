import { RuntimeException } from "../lang/RuntimeException.js";

/** Java's `java.util.EmptyStackException`: `Stack.pop` or `Stack.peek` of an empty stack. */
export class EmptyStackException extends RuntimeException {
    public constructor() {
        super();
        this.name = "EmptyStackException";
    }
}
