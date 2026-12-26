import { IOException } from "../io/IOException.js";
import { Throwable } from "../lang/Throwable.js";

/**
Emulation of `java.net.SocketTimeoutException`: the time given with
`setSoTimeout` ended before a read or an `accept` did. The socket can still
be used.
*/
export class SocketTimeoutException extends IOException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "SocketTimeoutException";
    }
}
