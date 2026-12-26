import { IllegalStateException } from "../../lang/IllegalStateException.js";

/** Java's `java.util.concurrent.CancellationException`: the result of a cancelled task was asked for. */
export class CancellationException extends IllegalStateException {
    public constructor(message?: string) {
        super(message);
        this.name = "CancellationException";
    }
}
