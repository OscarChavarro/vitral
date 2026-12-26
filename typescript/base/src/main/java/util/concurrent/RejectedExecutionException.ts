import { RuntimeException } from "../../lang/RuntimeException.js";
import { Throwable } from "../../lang/Throwable.js";

/** Java's `java.util.concurrent.RejectedExecutionException`: an executor did not accept a task. */
export class RejectedExecutionException extends RuntimeException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "RejectedExecutionException";
    }
}
