import { ClosedChannelException } from "./ClosedChannelException.js";

/**
Emulation of `java.nio.channels.AsynchronousCloseException`: another thread
closes the channel while this one is blocked in an operation on it.
*/
export class AsynchronousCloseException extends ClosedChannelException {
    public constructor() {
        super();
        this.name = "AsynchronousCloseException";
    }
}
