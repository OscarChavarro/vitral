import { Throwable } from "../lang/Throwable.js";
import { SocketException } from "./SocketException.js";

/**
Emulation of `java.net.BindException`: a socket can not use the requested
local port, for example because another socket has it.
*/
export class BindException extends SocketException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "BindException";
    }
}
