import { IllegalStateException } from "../../lang/IllegalStateException.js";

/**
Emulation of `java.nio.channels.AlreadyBoundException`: a channel that has
a local address is bound again.
*/
export class AlreadyBoundException extends IllegalStateException {
    public constructor() {
        super();
        this.name = "AlreadyBoundException";
    }
}
