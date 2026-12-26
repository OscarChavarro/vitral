import { Throwable } from "./Throwable.js";

/**
`java.lang.Error`: a serious problem that a program is not expected to catch.
As in Java, it is not an `Exception`.
*/
export class Error extends Throwable {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "Error";
    }
}
