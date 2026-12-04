import { IOException } from "../io/IOException.js";
import { Throwable } from "../lang/Throwable.js";

/**
Emulation of `java.net.SocketException`: an error creating or using a socket,
for example one that is closed.
*/
export class SocketException extends IOException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "SocketException";
    }
}
