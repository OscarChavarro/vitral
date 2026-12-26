import { Throwable } from "../lang/Throwable.js";
import { SocketException } from "./SocketException.js";

/**
Emulation of `java.net.ConnectException`: a connection with the address and
port was not possible, for example because no server is there.
*/
export class ConnectException extends SocketException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "ConnectException";
    }
}
