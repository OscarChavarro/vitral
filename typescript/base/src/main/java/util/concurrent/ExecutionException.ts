import { Exception } from "../../lang/Exception.js";
import { Throwable } from "../../lang/Throwable.js";

/**
Java's `java.util.concurrent.ExecutionException`: the task of a future threw an
exception, which is the cause of this one.
*/
export class ExecutionException extends Exception {
    /**
    `ExecutionException(String)`, `ExecutionException(String, Throwable)` and
    `ExecutionException(Throwable)`, whose message is the text of the cause.
    */
    public constructor(messageOrCause?: string | Throwable, cause?: Throwable) {
        if (messageOrCause instanceof Throwable) {
            super(messageOrCause.toString(), messageOrCause);
        } else {
            super(messageOrCause, cause);
        }
        this.name = "ExecutionException";
    }
}
