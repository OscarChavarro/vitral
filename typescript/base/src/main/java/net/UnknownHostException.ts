import { IOException } from "../io/IOException.js";
import { Throwable } from "../lang/Throwable.js";

/**
Emulation of `java.net.UnknownHostException`: the address of a host could not
be determined.
*/
export class UnknownHostException extends IOException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "UnknownHostException";
    }
}
