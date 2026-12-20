import { IOException } from "../../io/IOException.js";

/**
Emulation of `java.nio.channels.ClosedChannelException`: an operation is
tried on a closed channel.
*/
export class ClosedChannelException extends IOException {
    public constructor() {
        super();
        this.name = "ClosedChannelException";
    }
}
